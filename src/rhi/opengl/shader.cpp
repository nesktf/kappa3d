#include "./shader.hpp"

#include "./buffer.hpp"
#include "./texture.hpp"

#include <kappa3d/util/logger.hpp>

#include <algorithm>
#include <cstring>
#include <limits>

#ifndef GL_SHADER_BINARY_FORMAT_SPIR_V
#define GL_SHADER_BINARY_FORMAT_SPIR_V 0x9551
#endif
#ifndef GL_SHADER_BINARY_FORMAT_SPIR_V_ARB
#define GL_SHADER_BINARY_FORMAT_SPIR_V_ARB 0x9551
#endif

namespace k3d::rhi {

GLShaderManager::GLShaderManager(NullRef<ILogger> logger_, const GLCapabilities& caps,
                                 GLBufferManager& buffers, GLTextureManager& textures) :
    logger(logger_), _caps(caps), _buffers(buffers), _textures(textures), _shaders(), _gfx_pips(),
    _comp_pips(), _bind_groups(), _bind_group_layouts(), _attrib_cache(), _location_cache(),
    _bindings_set_cache() {}

GLShaderManager::~GLShaderManager() {
  for (auto& pipeline : _gfx_pips) {
    if (pipeline.program != 0) {
      glDeleteProgram(pipeline.program);
      pipeline.program = 0;
    }
    if (pipeline.vao != 0) {
      glDeleteVertexArrays(1, &pipeline.vao);
      pipeline.vao = 0;
    }
  }
  for (auto& pipeline : _comp_pips) {
    if (pipeline.program != 0) {
      glDeleteProgram(pipeline.program);
      pipeline.program = 0;
    }
  }
}

namespace {

bool is_spirv(std::span<const u8> bytecode) {
  if (bytecode.size() < 4) {
    return false;
  }
  u32 magic = 0;
  std::memcpy(&magic, bytecode.data(), sizeof(magic));
  return magic == 0x07230203u || magic == 0x03022307u; // LE and BE SPIR-V magic values
}

} // namespace

DeviceExpect<ShaderHandle> GLShaderManager::create_shader(const ShaderDesc& desc) {
  if (desc.bytecode.empty() ||
      desc.bytecode.size() > static_cast<size_t>(std::numeric_limits<i32>::max())) {
    return unexpected(DeviceError::InvalidArgs);
  }

  const bool spirv = is_spirv(desc.bytecode);
  if (spirv) {
    if (!_caps->spirv_loader || desc.bytecode.size() % 4 != 0) {
      return unexpected(DeviceError::Unsupported);
    }
  }

  const auto init_shader = [&](ShaderResource& resource) {
    resource.active = true;
    resource.stage = desc.stage;
    resource.spirv = spirv;
    resource.bytecode.assign(desc.bytecode.begin(), desc.bytecode.end());
    resource.entrypoint =
      desc.entrypoint.empty() ? std::string("main") : std::string(desc.entrypoint);
  };

  const auto it = std::find_if(_shaders.begin(), _shaders.end(),
                               [](const auto& shader) { return !shader.active; });
  if (it == _shaders.end()) {
    const u32 idx = static_cast<u32>(_shaders.size());
    auto& shader = _shaders.emplace_back();
    init_shader(shader);
    return pack_handle<ShaderHandle>(idx, shader.gen);
  } else {
    const u32 idx = static_cast<u32>(std::distance(_shaders.begin(), it));
    init_shader(*it);
    return pack_handle<ShaderHandle>(idx, ++it->gen);
  }
}

void GLShaderManager::destroy_shader(ShaderHandle shader) noexcept {
  if (auto shad = find_shader(shader)) {
    k3d_assert(shad->active);
    shad->active = false;
  }
}

auto GLShaderManager::find_shader(ShaderHandle shader) noexcept -> ShaderResource* {
  const auto [idx, gen] = unpack_handle(shader);
  if (idx >= _shaders.size()) {
    return nullptr;
  }
  auto& shad = _shaders[idx];
  if (shad.gen != gen) {
    return nullptr;
  }
  if (!shad.active) {
    return nullptr;
  }
  return &shad;
}

namespace {

GLenum parse_shader_stage(ShaderStage stage) {
  switch (stage) {
    case ShaderStage::Vertex:
      return GL_VERTEX_SHADER;
    case ShaderStage::Fragment:
      return GL_FRAGMENT_SHADER;
    case ShaderStage::Geometry:
      return GL_GEOMETRY_SHADER;
    case ShaderStage::TessEval:
      return GL_TESS_EVALUATION_SHADER;
    case ShaderStage::TessCtrl:
      return GL_TESS_CONTROL_SHADER;
    case ShaderStage::Compute:
      return GL_COMPUTE_SHADER;
  }
  K3D_UNREACHABLE();
}

struct GLVertexFormat {
  GLint size;
  GLenum type;
  bool normalized;
};

GLVertexFormat parse_vertex_format(VertexFormat format) {
  GLVertexFormat out{};
  switch (format) {
    case VertexFormat::F32: {
      out.size = 1;
      out.type = GL_FLOAT;
      out.normalized = false;
    } break;
    case VertexFormat::F32x2: {
      out.size = 2;
      out.type = GL_FLOAT;
      out.normalized = false;
    } break;
    case VertexFormat::F32x3: {
      out.size = 3;
      out.type = GL_FLOAT;
      out.normalized = false;
    } break;
    case VertexFormat::F32x4: {
      out.size = 4;
      out.type = GL_FLOAT;
      out.normalized = false;
    } break;
    case VertexFormat::U8x4_Normalized: {
      out.size = 4;
      out.type = GL_UNSIGNED_BYTE;
      out.normalized = true;
    } break;
  }
  return out;
}

const char* shader_stage_name(ShaderStage stage) {
  switch (stage) {
    case ShaderStage::Vertex:
      return "vertex";
    case ShaderStage::Fragment:
      return "fragment";
    case ShaderStage::Geometry:
      return "geometry";
    case ShaderStage::TessEval:
      return "tessellation evaluation";
    case ShaderStage::TessCtrl:
      return "tessellation control";
    case ShaderStage::Compute:
      return "compute";
  }
  K3D_UNREACHABLE();
}

using ShaderResource = GLShaderManager::ShaderResource;

GLuint create_shader_object(NullRef<ILogger> logger, const ShaderResource& shader,
                            PFN_glSpecializeShader specialize_shader) {
  const auto stage = parse_shader_stage(shader.stage);
  GLuint object = glCreateShader(stage);
  if (object == 0) {
    k3d_error("OpenGL backend: failed to create {} shader object",
              shader_stage_name(shader.stage));
    return 0;
  }

  if (shader.spirv) {
    if (!specialize_shader) {
      k3d_error("OpenGL backend: SPIR-V shaders are not supported by this driver");
      glDeleteShader(object);
      return 0;
    }
    glShaderBinary(1, &object, GL_SHADER_BINARY_FORMAT_SPIR_V_ARB, shader.bytecode.data(),
                   static_cast<GLsizei>(shader.bytecode.size()));
    specialize_shader(object, shader.entrypoint.c_str(), 0, nullptr, nullptr);
  } else {
    const auto* source = reinterpret_cast<const GLchar*>(shader.bytecode.data());
    const auto length = static_cast<GLint>(shader.bytecode.size());
    glShaderSource(object, 1, &source, &length);
    glCompileShader(object);
  }

  GLint status = GL_FALSE;
  glGetShaderiv(object, GL_COMPILE_STATUS, &status);
  if (status != GL_TRUE) {
    GLint log_length = 0;
    glGetShaderiv(object, GL_INFO_LOG_LENGTH, &log_length);
    std::string log;
    if (log_length > 0) {
      log.resize(static_cast<size_t>(log_length));
      GLsizei written = 0;
      glGetShaderInfoLog(object, log_length, &written, log.data());
      log.resize(static_cast<size_t>(written));
    }
    k3d_error("OpenGL backend: failed to compile {} shader:\n{}", shader_stage_name(shader.stage),
              log);
    glDeleteShader(object);
    return 0;
  }
  return object;
}

std::string link_program(GLuint program) {
  glLinkProgram(program);
  GLint linked = GL_FALSE;
  glGetProgramiv(program, GL_LINK_STATUS, &linked);
  std::string log;
  if (linked != GL_TRUE) {
    GLint log_length = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &log_length);
    if (log_length > 0) {
      log.resize(static_cast<size_t>(log_length));
      GLsizei written = 0;
      glGetProgramInfoLog(program, log_length, &written, log.data());
      log.resize(static_cast<size_t>(written));
    }
  }
  return log;
}

DeviceExpect<GLuint> create_gfx_program(NullRef<ILogger> logger,
                                        const InlineVec<const ShaderResource*, 5>& shader_cache,
                                        PFN_glSpecializeShader specialize_shader) {
  GLuint program = glCreateProgram();
  if (program == 0) {
    return unexpected(DeviceError::OutOfMemory);
  }

  InlineVec<GLuint, 5> shader_objects;
  DeferFn on_err = [&]() {
    for (const auto& obj : shader_objects) {
      glDeleteShader(obj);
    }
    glDeleteProgram(program);
  };

  for (const auto* shader : shader_cache) {
    const auto object = create_shader_object(logger, *shader, specialize_shader);
    if (object == 0) {
      return unexpected(DeviceError::InvalidArgs);
    }
    shader_objects.push_back(object);
    glAttachShader(program, object);
  }

  const auto log = link_program(program);
  if (!log.empty()) {
    k3d_error("OpenGL backend: failed to link graphics pipeline:\n{}", log);
    return unexpected(DeviceError::InvalidArgs);
  }

  for (const auto& obj : shader_objects) {
    glDetachShader(program, obj);
    glDeleteShader(obj);
  }
  on_err.disengage();

  return program;
}

} // namespace

DeviceExpect<GfxPipelineHandle> GLShaderManager::create_gfx(const GfxPipelineDesc& desc) {
  const auto find_shader_type = [&](ShaderHandle handle,
                                    ShaderStage stage) -> const ShaderResource* {
    const auto* shader = find_shader(handle);
    if (shader && shader->stage == stage) {
      return shader;
    }
    return nullptr;
  };

  const auto* vertex_shader = find_shader_type(desc.shaders.vertex, ShaderStage::Vertex);
  const auto* fragment_shader = find_shader_type(desc.shaders.fragment, ShaderStage::Fragment);
  if (!vertex_shader || !fragment_shader) {
    return unexpected(DeviceError::InvalidArgs);
  }

  InlineVec<const ShaderResource*, 5> pipeline_shaders;
  pipeline_shaders.push_back(vertex_shader);
  pipeline_shaders.push_back(fragment_shader);

  if (desc.shaders.geometry) {
    const auto* geometry = find_shader_type(*desc.shaders.geometry, ShaderStage::Geometry);
    if (!geometry) {
      return unexpected(DeviceError::InvalidArgs);
    }
    pipeline_shaders.push_back(geometry);
  }
  if (desc.shaders.tess_eval) {
    if (!desc.shaders.tess_ctrl) {
      return unexpected(DeviceError::InvalidArgs);
    }
    const auto* tess_eval = find_shader_type(*desc.shaders.tess_eval, ShaderStage::TessEval);
    const auto* tess_ctrl = find_shader_type(*desc.shaders.tess_ctrl, ShaderStage::TessCtrl);
    if (!tess_eval || !tess_ctrl) {
      return unexpected(DeviceError::InvalidArgs);
    }
    pipeline_shaders.push_back(tess_ctrl);
    pipeline_shaders.push_back(tess_eval);
  }

  _attrib_cache.clear();
  _location_cache.clear();
  for (const auto& [location, format, offset] : desc.vertex_layout.attributes) {
    if (location >= static_cast<u32>(_caps->max_vertex_attribs)) {
      return unexpected(DeviceError::InvalidArgs);
    }
    if (!_location_cache.insert(location).second) {
      return unexpected(DeviceError::InvalidArgs);
    }
    const auto [component_count, type, normalized] = parse_vertex_format(format);
    const u32 component_size = format == VertexFormat::U8x4_Normalized ? 1 : 4;
    MappedAttribute mapped;
    mapped.location = location;
    mapped.size = component_count;
    mapped.type = type;
    mapped.normalized = normalized ? GL_TRUE : GL_FALSE;
    mapped.offset = offset;
    mapped.bytes = static_cast<u32>(component_count) * component_size;
    if (desc.vertex_layout.stride != 0 && (offset > desc.vertex_layout.stride ||
                                           mapped.bytes > desc.vertex_layout.stride - offset)) {
      return unexpected(DeviceError::InvalidArgs);
    }
    _attrib_cache.push_back(mapped);
  }

  for (const auto format : desc.color_formats) {
    const auto info = GLTexFormatInfo::parse(format);
    if (!info || info->depth || info->stencil || info->compressed) {
      return unexpected(DeviceError::InvalidArgs);
    }
  }
  if (desc.depth_test) {
    const auto info = GLTexFormatInfo::parse(desc.depth_test->depth_format);
    if (!info || !info->depth) {
      return unexpected(DeviceError::InvalidArgs);
    }
  }
  for (const auto layout : desc.bind_group_layouts) {
    if (!find_layout(layout)) {
      return unexpected(DeviceError::InvalidArgs);
    }
  }

  const auto program = create_gfx_program(logger, pipeline_shaders, _caps->spirv_loader);
  if (!program) {
    return unexpected(program.error());
  }

  GLuint vao = 0;
  glGenVertexArrays(1, &vao);
  if (vao == 0) {
    glDeleteProgram(*program);
    return unexpected(DeviceError::OutOfMemory);
  }
  glBindVertexArray(vao);
  for (const auto& attribute : _attrib_cache) {
    glEnableVertexAttribArray(attribute.location);
    glVertexAttribFormat(attribute.location, attribute.size, attribute.type, attribute.normalized,
                         attribute.offset);
    glVertexAttribBinding(attribute.location, 0);
  }
  glBindVertexArray(0);

  const auto init_pipeline = [&](GfxPipelineResource& pipeline) {
    pipeline.program = *program;
    pipeline.vao = vao;
    pipeline.vertex_stride = desc.vertex_layout.stride;
    pipeline.topology = desc.topology;
    pipeline.cull_mode = desc.cull_mode;
    pipeline.blend = desc.blend;
    pipeline.depth_test = desc.depth_test;
    pipeline.color_formats.assign(desc.color_formats.begin(), desc.color_formats.end());
    pipeline.bind_group_layouts.assign(desc.bind_group_layouts.begin(),
                                       desc.bind_group_layouts.end());
  };

  const auto it = std::find_if(_gfx_pips.begin(), _gfx_pips.end(),
                               [](const auto& gfx) { return gfx.program == 0; });
  if (it == _gfx_pips.end()) {
    const u32 idx = static_cast<u32>(_gfx_pips.size());
    auto& pipeline = _gfx_pips.emplace_back();
    init_pipeline(pipeline);
    return pack_handle<GfxPipelineHandle>(idx, pipeline.gen);
  } else {
    const u32 idx = static_cast<u32>(std::distance(_gfx_pips.begin(), it));
    init_pipeline(*it);
    return pack_handle<GfxPipelineHandle>(idx, ++it->gen);
  }
}

void GLShaderManager::destroy_gfx(GfxPipelineHandle gfx) noexcept {
  if (auto pip = find_gfx(gfx)) {
    k3d_assert(pip->program != 0);
    k3d_assert(pip->vao != 0);
    glDeleteProgram(pip->program);
    glDeleteVertexArrays(1, &pip->vao);
    pip->program = 0;
    pip->vao = 0;
  }
}

auto GLShaderManager::find_gfx(GfxPipelineHandle gfx) noexcept -> GfxPipelineResource* {
  const auto [idx, gen] = unpack_handle(gfx);
  if (idx >= _gfx_pips.size()) {
    return nullptr;
  }
  auto& gfx_pip = _gfx_pips[idx];
  if (gfx_pip.gen != gen) {
    return nullptr;
  }
  if (gfx_pip.program == 0 || gfx_pip.vao == 0) {
    return nullptr;
  }
  return &gfx_pip;
}

DeviceExpect<ComputePipelineHandle> GLShaderManager::create_comp(const ComputePipelineDesc& desc) {
  const auto* shader = find_shader(desc.compute_shader);
  if (!shader || shader->stage != ShaderStage::Compute) {
    return unexpected(DeviceError::InvalidArgs);
  }
  for (const auto layout : desc.bind_group_layouts) {
    if (!find_layout(layout)) {
      return unexpected(DeviceError::InvalidArgs);
    }
  }

  GLuint program = glCreateProgram();
  if (program == 0) {
    return unexpected(DeviceError::OutOfMemory);
  }
  const auto object = create_shader_object(logger, *shader, _caps->spirv_loader);
  if (object == 0) {
    glDeleteProgram(program);
    return unexpected(DeviceError::InvalidArgs);
  }

  glAttachShader(program, object);
  const auto log = link_program(program);
  if (!log.empty()) {
    k3d_error("OpenGL backend: failed to link compute pipeline:\n{}", log);
    glDeleteShader(object);
    glDeleteProgram(program);
    return unexpected(DeviceError::InvalidArgs);
  }
  glDetachShader(program, object);
  glDeleteShader(object);

  const auto init_pipeline = [&](ComputePipelineResource& pipeline) {
    pipeline.program = program;
    pipeline.bind_group_layouts.assign(desc.bind_group_layouts.begin(),
                                       desc.bind_group_layouts.end());
  };

  const auto it = std::find_if(_comp_pips.begin(), _comp_pips.end(),
                               [](const auto& gfx) { return gfx.program == 0; });
  if (it == _comp_pips.end()) {
    const u32 idx = static_cast<u32>(_comp_pips.size());
    auto& pipeline = _comp_pips.emplace_back();
    init_pipeline(pipeline);
    return pack_handle<ComputePipelineHandle>(idx, pipeline.gen);
  } else {
    const u32 idx = static_cast<u32>(std::distance(_comp_pips.begin(), it));
    init_pipeline(*it);
    return pack_handle<ComputePipelineHandle>(idx, ++it->gen);
  }
}

void GLShaderManager::destroy_comp(ComputePipelineHandle comp) noexcept {
  if (auto pip = find_comp(comp)) {
    k3d_assert(pip->program != 0);
    glDeleteProgram(pip->program);
    pip->program = 0;
  }
}

auto GLShaderManager::find_comp(ComputePipelineHandle gfx) noexcept -> ComputePipelineResource* {
  const auto [idx, gen] = unpack_handle(gfx);
  if (idx >= _comp_pips.size()) {
    return nullptr;
  }
  auto& comp_pip = _comp_pips[idx];
  if (comp_pip.gen != gen) {
    return nullptr;
  }
  if (comp_pip.program == 0) {
    return nullptr;
  }
  return &comp_pip;
}

DeviceExpect<BindGroupLayoutHandle>
GLShaderManager::create_bind_group_layout(const BindGroupLayoutDesc& desc) {
  Vec<BindGroupLayout> entries(desc.entries.begin(), desc.entries.end());
  _bindings_set_cache.clear();
  for (const auto& entry : entries) {
    if (!_bindings_set_cache.insert(entry.binding).second) {
      return unexpected(DeviceError::InvalidArgs);
    }
    switch (entry.kind) {
      case BindGroupKind::UniformBuffer: {
        if (entry.binding >= static_cast<u32>(_caps->max_uniform_buffer_bindings)) {
          return unexpected(DeviceError::InvalidArgs);
        }
      } break;
      case BindGroupKind::StorageBuffer: {
        if (entry.binding >= static_cast<u32>(_caps->max_storage_buffer_bindings)) {
          return unexpected(DeviceError::InvalidArgs);
        }
      } break;
      case BindGroupKind::SampledTexture:
        [[fallthrough]];
      case BindGroupKind::Sampler: {
        if (entry.binding >= static_cast<u32>(_caps->max_texture_units)) {
          return unexpected(DeviceError::InvalidArgs);
        }
      } break;
      case BindGroupKind::StorageTexture: {
        if (entry.binding >= static_cast<u32>(_caps->max_image_units)) {
          return unexpected(DeviceError::InvalidArgs);
        }
      } break;
    }
  }

  const auto init_layout = [&](BindGroupLayoutResource& layout) {
    layout.entries = std::move(entries);
    layout.active = true;
  };

  const auto it = std::find_if(_bind_group_layouts.begin(), _bind_group_layouts.end(),
                               [](const auto& layout) { return !layout.active; });
  if (it == _bind_group_layouts.end()) {
    const u32 idx = static_cast<u32>(_bind_group_layouts.size());
    auto& layout = _bind_group_layouts.emplace_back();
    init_layout(layout);
    return pack_handle<BindGroupLayoutHandle>(idx, layout.gen);
  } else {
    const u32 idx = static_cast<u32>(std::distance(_bind_group_layouts.begin(), it));
    init_layout(*it);
    ++it->gen;
    return pack_handle<BindGroupLayoutHandle>(idx, it->gen);
  }
}

void GLShaderManager::destroy_bind_group_layout(BindGroupLayoutHandle layout) noexcept {
  if (auto* resource = find_layout(layout)) {
    k3d_assert(!resource->active);
    resource->active = false;
    resource->entries.clear();
  }
}

auto GLShaderManager::find_layout(BindGroupLayoutHandle layout) noexcept
  -> BindGroupLayoutResource* {
  k3d_assert(layout != BIND_GROUP_LAYOUT_HANDLE_NONE);
  const auto [idx, gen] = unpack_handle(layout);
  if (idx >= _bind_group_layouts.size()) {
    return nullptr;
  }
  auto& resource = _bind_group_layouts[idx];
  if (!resource.active || resource.gen != gen) {
    return nullptr;
  }
  return &resource;
}

namespace {

auto create_group_binding(const BindGroup& entry, const BindGroupLayout& layout_entry,
                          GLBufferManager& buffers, GLTextureManager& textures)
  -> DeviceExpect<GLShaderManager::BindGroupBinding> {

  u64 range = entry.range;
  Option<BindVariant> handle;
  switch (layout_entry.kind) {
    case BindGroupKind::UniformBuffer:
      [[fallthrough]];
    case BindGroupKind::StorageBuffer: {
      const auto* buffer_handle = std::get_if<BufferHandle>(&entry.handle);
      if (!buffer_handle) {
        break;
      }
      const auto* buffer = buffers.find_buffer(*buffer_handle);
      if (!buffer) {
        break;
      }
      const u64 buff_range =
        entry.range == 0 ? buffer->size - std::min(entry.offset, buffer->size) : entry.range;
      if (entry.offset > buffer->size || buff_range == 0 ||
          buff_range > buffer->size - entry.offset) {
        break;
      }
      range = buff_range;
      handle = *buffer_handle;
    } break;
    case BindGroupKind::SampledTexture: {
      const auto* texture_handle = std::get_if<TextureHandle>(&entry.handle);
      if (!texture_handle) {
        break;
      }
      const auto* texture = textures.find_texture(*texture_handle);
      if (!texture) {
        break;
      }
      handle = *texture_handle;
    } break;
    case BindGroupKind::StorageTexture: {
      const auto* texture_handle = std::get_if<TextureHandle>(&entry.handle);
      if (!texture_handle) {
        break;
      }
      const auto* texture = textures.find_texture(*texture_handle);
      if (!texture) {
        break;
      }
      const auto format_info = GLTexFormatInfo::parse(texture->format);
      k3d_assert(format_info); // was already parsed on creation
      if (texture->sample_count > 1 || format_info->compressed) {
        break;
      }
      handle = *texture_handle;
    } break;
    case BindGroupKind::Sampler: {
      const auto* sampler_handle = std::get_if<SamplerHandle>(&entry.handle);
      if (!sampler_handle || !textures.find_sampler(*sampler_handle)) {
        break;
      }
      handle = *sampler_handle;
    } break;
  }

  if (!handle) {
    return unexpected(DeviceError::InvalidArgs);
  }
  return {in_place, entry.binding, layout_entry.kind, *handle, entry.offset, range};
}

} // namespace

DeviceExpect<BindGroupHandle> GLShaderManager::create_bind_group(const BindGroupDesc& desc) {
  const auto* layout = find_layout(desc.layout);
  if (!layout) {
    return unexpected(DeviceError::InvalidArgs);
  }

  _bindings_set_cache.clear();
  Vec<BindGroupBinding> entries;
  entries.reserve(desc.entries.size());
  for (const auto& entry : desc.entries) {
    if (!_bindings_set_cache.insert(entry.binding).second) {
      return unexpected(DeviceError::InvalidArgs);
    }

    const auto layout_entry = [&]() -> const BindGroupLayout* {
      for (const auto& candidate : layout->entries) {
        if (candidate.binding == entry.binding) {
          return &candidate;
        }
      }
      return nullptr;
    }();
    if (!layout_entry) {
      return unexpected(DeviceError::InvalidArgs);
    }

    const auto binding = create_group_binding(entry, *layout_entry, _buffers, _textures);
    if (!binding) {
      return unexpected(binding.error());
    }
    entries.push_back(*binding);
  }

  std::sort(entries.begin(), entries.end(),
            [](const auto& lhs, const auto& rhs) { return lhs.binding < rhs.binding; });

  const auto init_group = [&](BindGroupResource& group) {
    group.entries = std::move(entries);
    group.active = true;
  };

  const auto it = std::find_if(_bind_groups.begin(), _bind_groups.end(),
                               [](const auto& group) { return !group.active; });
  if (it == _bind_groups.end()) {
    const u32 idx = static_cast<u32>(_bind_groups.size());
    auto& group = _bind_groups.emplace_back();
    init_group(group);
    return pack_handle<BindGroupHandle>(idx, group.gen);
  } else {
    const u32 idx = static_cast<u32>(std::distance(_bind_groups.begin(), it));
    init_group(*it);
    ++it->gen;
    return pack_handle<BindGroupHandle>(idx, it->gen);
  }
}

void GLShaderManager::destroy_bind_group(BindGroupHandle bind) noexcept {
  if (auto* resource = find_bind_group(bind)) {
    k3d_assert(!resource->active);
    resource->active = false;
    resource->entries.clear();
  }
}

auto GLShaderManager::find_bind_group(BindGroupHandle bind) noexcept -> BindGroupResource* {
  k3d_assert(bind != BIND_GROUP_HANDLE_NONE);
  const auto [idx, gen] = unpack_handle(bind);
  if (idx >= _bind_groups.size()) {
    return nullptr;
  }
  auto& resource = _bind_groups[idx];
  if (!resource.active || resource.gen != gen) {
    return nullptr;
  }
  return &resource;
}

} // namespace k3d::rhi
