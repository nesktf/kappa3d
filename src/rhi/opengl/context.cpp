#include "./context.hpp"

#include <kappa3d/platform/display.hpp>
#include <kappa3d/util/logger.hpp>

#include <algorithm>
#include <cmath>

#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif
#ifndef GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
#endif

namespace k3d::rhi {

namespace {

constexpr auto BACK_BUFFER_HANDLE = static_cast<RenderTargetHandle>(0xFFFFFFFFFFFFFFFFull);

GLenum parse_topology(PrimitiveTopology topology) {
  switch (topology) {
    case PrimitiveTopology::TriangleList:
      return GL_TRIANGLES;
    case PrimitiveTopology::TriangleStrip:
      return GL_TRIANGLE_STRIP;
    case PrimitiveTopology::LineList:
      return GL_LINES;
    case PrimitiveTopology::PointList:
      return GL_POINTS;
  }
  K3D_UNREACHABLE();
}

GLenum parse_compare_op(CompareOp op) {
  switch (op) {
    case CompareOp::Never:
      return GL_NEVER;
    case CompareOp::Less:
      return GL_LESS;
    case CompareOp::Equal:
      return GL_EQUAL;
    case CompareOp::LessEqual:
      return GL_LEQUAL;
    case CompareOp::Greater:
      return GL_GREATER;
    case CompareOp::GreaterEqual:
      return GL_GEQUAL;
    case CompareOp::Always:
      return GL_ALWAYS;
  }
  K3D_UNREACHABLE();
}

GLenum parse_index_type(IndexFormat format) {
  return format == IndexFormat::U16 ? GL_UNSIGNED_SHORT : GL_UNSIGNED_INT;
}

void APIENTRY debug_message_callback(GLenum source, GLenum type, GLuint id, GLenum severity,
                                     GLsizei length, const GLchar* message,
                                     const void* user_param) {
  K3D_UNUSED(source);
  K3D_UNUSED(type);
  K3D_UNUSED(length);

  auto* logger = static_cast<ILogger*>(const_cast<void*>(user_param));
  if (!message) {
    message = "";
  }
  switch (severity) {
    case GL_DEBUG_SEVERITY_HIGH: {
      k3d_error("OpenGL debug message {}: {}", id, message);
    } break;
    case GL_DEBUG_SEVERITY_MEDIUM: {
      k3d_warn("OpenGL debug message {}: {}", id, message);
    } break;
    case GL_DEBUG_SEVERITY_LOW: {
      k3d_info("OpenGL debug message {}: {}", id, message);
    } break;
    default: {
      k3d_debug("OpenGL debug message {}: {}", id, message);
    } break;
  }
}

} // namespace

OpenGLContext::OpenGLContext(create_t, NullRef<ILogger> logger_, GLCapabilities&& caps,
                             RenderTargetResource&& back_buffer, u32 width, u32 height) :
    logger(logger_), _gl_caps(std::move(caps)), _textures(_gl_caps), _buffers(_gl_caps),
    _bindings(logger_, _gl_caps), _shaders(logger_, _gl_caps, _buffers, _textures, _bindings),
    _render_targets(_gl_caps, _textures), _back_buffer(std::move(back_buffer)), _width(width),
    _height(height), _current_viewport(), _current_scissor(), _active_target(),
    _current_gfx_pipeline(), _current_compute_pipeline(), _push_constants_warned(false),
    _in_frame(false), _in_render_pass(false) {}

OpenGLContext::~OpenGLContext() {
  glFinish();
  if (_gl_caps.debug_callback_installed) {
    glDebugMessageCallback(nullptr, nullptr);
  }
}

DeviceExpect<Unq<OpenGLContext>> OpenGLContext::create(const DeviceDesc& desc) {
  if (desc.width == 0 || desc.height == 0) {
    return unexpected(DeviceError::InvalidArgs);
  }

  auto logger = desc.logger;
  const auto get_proc = reinterpret_cast<GLADloadproc>(Display::proc_address_func());
  k3d_assert(get_proc);
  if (!gladLoadGLLoader(get_proc)) {
    k3d_error("OpenGL backend: failed to load OpenGL functions");
    return unexpected(DeviceError::Unsupported);
  }
  if (!GLAD_GL_VERSION_4_3) {
    k3d_error("OpenGL backend: OpenGL 4.3 is required");
    return unexpected(DeviceError::Unsupported);
  }

  GLint major, minor;
  glGetIntegerv(GL_MAJOR_VERSION, &major);
  glGetIntegerv(GL_MINOR_VERSION, &minor);

  GLCapabilities caps{};
  GLint extension_count = 0;
  glGetIntegerv(GL_NUM_EXTENSIONS, &extension_count);
  for (GLint i = 0; i < extension_count; ++i) {
    const auto* extension =
      reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS, static_cast<GLuint>(i)));
    if (extension) {
      caps.extensions.emplace(extension);
    }
  }
  const auto has_extension = [&](const char* name) {
    return caps.extensions.find(name) != caps.extensions.end();
  };

  caps.has_anisotropy = has_extension("GL_ARB_texture_filter_anisotropic") ||
                        has_extension("GL_EXT_texture_filter_anisotropic");
  if (caps.has_anisotropy) {
    glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &caps.max_anisotropy);
    caps.max_anisotropy = std::max(caps.max_anisotropy, 1.f);
  }

  const bool core_46 = major > 4 || (major == 4 && minor >= 6);
  if (core_46) {
    caps.spirv_loader = reinterpret_cast<PFN_glSpecializeShader>(get_proc("glSpecializeShader"));
  }
  if (!caps.spirv_loader && has_extension("GL_ARB_gl_spirv")) {
    caps.spirv_loader =
      reinterpret_cast<PFN_glSpecializeShader>(get_proc("glSpecializeShaderARB"));
  }

  glGetIntegerv(GL_MAX_TEXTURE_SIZE, &caps.max_texture_size);
  glGetIntegerv(GL_MAX_VERTEX_ATTRIBS, &caps.max_vertex_attribs);
  glGetIntegerv(GL_MAX_VERTEX_ATTRIB_BINDINGS, &caps.max_vertex_bindings);
  glGetIntegerv(GL_MAX_UNIFORM_BUFFER_BINDINGS, &caps.max_uniform_buffer_bindings);
  glGetIntegerv(GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS, &caps.max_storage_buffer_bindings);
  glGetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS, &caps.max_texture_units);
  glGetIntegerv(GL_MAX_IMAGE_UNITS, &caps.max_image_units);
  glGetIntegerv(GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT, &caps.uniform_buffer_alignment);
  glGetIntegerv(GL_SHADER_STORAGE_BUFFER_OFFSET_ALIGNMENT, &caps.storage_buffer_alignment);
  glGetIntegerv(GL_MAX_COLOR_ATTACHMENTS, &caps.max_color_attachments);
  caps.uniform_buffer_alignment = std::max(caps.uniform_buffer_alignment, 1);
  caps.storage_buffer_alignment = std::max(caps.storage_buffer_alignment, 1);

  glFrontFace(GL_CCW);
  glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
  glDisable(GL_DITHER);
  glDisable(GL_CULL_FACE);
  glDisable(GL_BLEND);
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_FRAMEBUFFER_SRGB);
  glEnable(GL_PROGRAM_POINT_SIZE);

  if (desc.enable_validation_layers) {
    glEnable(GL_DEBUG_OUTPUT);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    glDebugMessageCallback(debug_message_callback, logger.get());
    caps.debug_callback_installed = true;
  }

  auto back_buffer = GLRenderTargetManager::create_back_buffer(desc.width, desc.height);

  auto ctx = std::make_unique<OpenGLContext>(create_t(), logger, std::move(caps),
                                             std::move(back_buffer), desc.width, desc.height);
  return {in_place, std::move(ctx)};
}

DeviceCaps OpenGLContext::caps() const noexcept {
  return {
    .uniform_buffer_alignment = static_cast<u64>(_gl_caps.uniform_buffer_alignment),
    .max_color_attachments = static_cast<u32>(_gl_caps.max_color_attachments),
    .max_bind_groups = GLBindingManager::MAX_BIND_GROUPS,
    .preferred_swapchain_format = TextureFormat::RGBA8,
    .supports_compute = true,
    .supports_push_constants = false,
    .supports_indirect_draw = true,
    .supports_storage_buffers = true,
    .clip_space_y_down = false,
  };
}

RendererBackend OpenGLContext::backend_type() const noexcept {
  return RendererBackend::OpenGL4;
}

DeviceExpect<BufferHandle> OpenGLContext::create_buffer(const BufferDesc& desc) {
  return _buffers.create_buffer(desc);
}

DeviceExpect<void> OpenGLContext::update_buffer(BufferHandle buff, u64 offset, const void* data,
                                                size_t data_size) {
  return _buffers.update_buffer(buff, offset, data, data_size);
}

void OpenGLContext::destroy_buffer(BufferHandle buff) noexcept {
  _buffers.destroy_buffer(buff);
}

DeviceExpect<TextureHandle> OpenGLContext::create_texture(const TextureDesc& desc) {
  return _textures.create_texture(desc);
}

DeviceExpect<void> OpenGLContext::update_texture(TextureHandle tex, const TextureRegion& region,
                                                 const void* data, u32 row_pitch) {
  return _textures.update_texture(tex, region, data, row_pitch);
}

void OpenGLContext::destroy_texture(TextureHandle tex) noexcept {
  _textures.destroy_texture(tex);
}

DeviceExpect<SamplerHandle> OpenGLContext::create_sampler(const SamplerDesc& desc) {
  return _textures.create_sampler(desc);
}

void OpenGLContext::destroy_sampler(SamplerHandle sampler) noexcept {
  _textures.destroy_sampler(sampler);
}

DeviceExpect<BindGroupHandle> OpenGLContext::create_bind_group(const BindGroupDesc& desc) {
  return _bindings.create_bind_group(desc);
}

void OpenGLContext::destroy_bind_group(BindGroupHandle bind) {
  _bindings.destroy_bind_group(bind);
}

DeviceExpect<BindGroupLayoutHandle>
OpenGLContext::create_bind_group_layout(const BindGroupLayoutDesc& desc) {
  return _bindings.create_bind_group_layout(desc);
}

void OpenGLContext::destroy_bind_group_layout(BindGroupLayoutHandle layout) noexcept {
  _bindings.destroy_bind_group_layout(layout);
}

DeviceExpect<ShaderHandle> OpenGLContext::create_shader(const ShaderDesc& desc) {
  return _shaders.create_shader(desc);
}

void OpenGLContext::destroy_shader(ShaderHandle shader) noexcept {
  _shaders.destroy_shader(shader);
}

DeviceExpect<GfxPipelineHandle> OpenGLContext::create_gfx_pipeline(const GfxPipelineDesc& desc) {
  return _shaders.create_gfx(desc);
}

void OpenGLContext::destroy_gfx_pipeline(GfxPipelineHandle gfx) noexcept {
  _shaders.destroy_gfx(gfx);
}

DeviceExpect<ComputePipelineHandle>
OpenGLContext::create_compute_pipeline(const ComputePipelineDesc& desc) {
  return _shaders.create_comp(desc);
}

void OpenGLContext::destroy_compute_pipeline(ComputePipelineHandle comp) noexcept {
  _shaders.destroy_comp(comp);
}

DeviceExpect<RenderTargetHandle> OpenGLContext::create_target(const RenderTargetDesc& desc) {
  return _render_targets.create_target(desc);
}

void OpenGLContext::destroy_target(RenderTargetHandle target) noexcept {
  k3d_assert(target != RENDER_TARGET_HANDLE_NONE);
  if (target == BACK_BUFFER_HANDLE) {
    return;
  }
  _render_targets.destroy_target(target);
  if (_active_target == target) {
    _active_target.reset();
  }
}

auto OpenGLContext::_find_render_target(RenderTargetHandle target) -> RenderTargetResource* {
  k3d_assert(target != RENDER_TARGET_HANDLE_NONE);
  if (target == BACK_BUFFER_HANDLE) {
    return &_back_buffer;
  }
  return _render_targets.find_target(*_active_target);
}

IRenderDevice& OpenGLContext::set_pipeline(GfxPipelineHandle gfx) {
  const auto* pipeline = _shaders.find_gfx(gfx);
  if (!pipeline) {
    k3d_error("OpenGL backend: set_pipeline called with an invalid graphics pipeline handle");
    return *this;
  }
  glUseProgram(pipeline->program);
  glBindVertexArray(pipeline->vao);
  _current_gfx_pipeline = gfx;
  if (!_in_render_pass) {
    return *this;
  }

  const auto target = _find_render_target(_active_target.value_or(BACK_BUFFER_HANDLE));
  k3d_assert(target);

  if (pipeline->color_formats.size() != target->color_formats.size()) {
    k3d_error("OpenGL backend: pipeline has {} color attachment(s), render pass has {}",
              pipeline->color_formats.size(), target->color_formats.size());
  } else {
    for (size_t i = 0; i < pipeline->color_formats.size(); ++i) {
      if (pipeline->color_formats[i] != target->color_formats[i]) {
        k3d_error("OpenGL backend: pipeline color format {} does not match render target at "
                  "attachment {}",
                  static_cast<u32>(pipeline->color_formats[i]), i);
      }
    }
  }

  if (pipeline->depth_test) {
    if (!target->depth_format) {
      k3d_error("OpenGL backend: pipeline expects depth testing but the render target has no "
                "depth attachment");
    } else if (*target->depth_format != pipeline->depth_test->depth_format) {
      k3d_warn("OpenGL backend: pipeline depth format {} does not match render target depth "
               "format {}",
               static_cast<u32>(pipeline->depth_test->depth_format),
               static_cast<u32>(*target->depth_format));
    }
  }

  if (pipeline->depth_test) {
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(parse_compare_op(pipeline->depth_test->depth_compare));
    glDepthMask(pipeline->depth_test->depth_write ? GL_TRUE : GL_FALSE);
  } else {
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
  }

  switch (pipeline->cull_mode) {
    case CullMode::None: {
      glDisable(GL_CULL_FACE);
    } break;
    case CullMode::Back: {
      glEnable(GL_CULL_FACE);
      glCullFace(GL_BACK);
    } break;
    case CullMode::Front: {
      glEnable(GL_CULL_FACE);
      glCullFace(GL_FRONT);
    } break;
  }

  switch (pipeline->blend) {
    case BlendMode::None: {
      glDisable(GL_BLEND);
    } break;
    case BlendMode::AlphaBlend: {
      glEnable(GL_BLEND);
      glBlendEquation(GL_FUNC_ADD);
      glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    } break;
    case BlendMode::Additive: {
      glEnable(GL_BLEND);
      glBlendEquation(GL_FUNC_ADD);
      glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ONE, GL_ONE);
    } break;
    case BlendMode::Premultiplied: {
      glEnable(GL_BLEND);
      glBlendEquation(GL_FUNC_ADD);
      glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    } break;
  }
  return *this;
}

IRenderDevice& OpenGLContext::set_compute_pipeline(ComputePipelineHandle comp) {
  const auto* pipeline = _shaders.find_comp(comp);
  if (!pipeline) {
    k3d_error("OpenGL backend: set_compute_pipeline called with an invalid compute pipeline");
    return *this;
  }
  glUseProgram(pipeline->program);
  _current_compute_pipeline = comp;
  return *this;
}

namespace {

void apply_viewport(const Viewport& viewport) {
  glViewport(static_cast<GLint>(std::lround(viewport.x)),
             static_cast<GLint>(std::lround(viewport.y)),
             static_cast<GLsizei>(std::lround(std::max(viewport.w, 0.f))),
             static_cast<GLsizei>(std::lround(std::max(viewport.h, 0.f))));
  glDepthRange(static_cast<GLdouble>(viewport.min_depth),
               static_cast<GLdouble>(viewport.max_depth));
}

void apply_scissor(const Scissor& scissor) {
  glScissor(static_cast<GLint>(std::lround(scissor.x)), static_cast<GLint>(std::lround(scissor.y)),
            static_cast<GLsizei>(std::lround(std::max(scissor.w, 0.f))),
            static_cast<GLsizei>(std::lround(std::max(scissor.h, 0.f))));
  glEnable(GL_SCISSOR_TEST);
}

} // namespace

IRenderDevice& OpenGLContext::set_viewport(const Viewport& viewport) {
  _current_viewport = viewport;
  apply_viewport(*_current_viewport);
  return *this;
}

IRenderDevice& OpenGLContext::set_scissor(const Scissor& scissor) {
  _current_scissor = scissor;
  apply_scissor(*_current_scissor);
  return *this;
}

namespace {} // namespace

IRenderDevice& OpenGLContext::set_bind_group(u32 slot, BindGroupHandle group) {
  _bindings.set_bind_group(slot, group);
  return *this;
}

IRenderDevice& OpenGLContext::set_vertex_buffer(u32 slot, BufferHandle buff, u64 offset) {
  _bindings.bind_vertex_buffer(slot, buff, offset);
  return *this;
}

IRenderDevice& OpenGLContext::set_index_buffer(OptionBufferHandle buff, IndexFormat format,
                                               u64 offset) {
  _bindings.bind_index_buffer(buff, format, offset);
  return *this;
}

IRenderDevice& OpenGLContext::set_push_constants(const void* data, size_t size) {
  K3D_UNUSED(data);
  K3D_UNUSED(size);
  if (!_push_constants_warned) {
    k3d_warn("OpenGL backend: push constants are not supported by OpenGL 4.3");
    _push_constants_warned = true;
  }
  return *this;
}

DeviceExpect<void> OpenGLContext::resize_swapchain(u32 w, u32 h) {
  if (w == 0 || h == 0) {
    return unexpected(DeviceError::InvalidArgs);
  }
  _width = w;
  _height = h;
  _back_buffer.width = w;
  _back_buffer.height = h;
  if (!_current_viewport) {
    _current_viewport.emplace(0.f, 0.f, static_cast<f32>(w), static_cast<f32>(h), 0.f, 1.f);
  }
  if (!_current_scissor) {
    _current_scissor.emplace(0.f, 0.f, static_cast<f32>(w), static_cast<f32>(h));
  }
  return {};
}

DeviceExpect<void> OpenGLContext::begin_frame() {
  if (_in_frame) {
    return unexpected(DeviceError::InvalidArgs);
  }
  _in_frame = true;
  return {};
}

DeviceExpect<void> OpenGLContext::end_frame() {
  if (!_in_frame) {
    return unexpected(DeviceError::InvalidArgs);
  }
  if (_in_render_pass) {
    k3d_error("OpenGL backend: end_frame called while a render pass is still active");
    return unexpected(DeviceError::InvalidArgs);
  }
  _in_frame = false;
  return {};
}

void OpenGLContext::wait_idle() {
  glFinish();
}

RenderTargetHandle OpenGLContext::current_back_buffer() {
  return BACK_BUFFER_HANDLE;
}

DeviceExpect<void> OpenGLContext::begin_render_pass(const RenderPassDesc& desc) {
  if (_in_render_pass) {
    return unexpected(DeviceError::InvalidArgs);
  }

  const auto target = _find_render_target(desc.target);
  if (!target) {
    return unexpected(DeviceError::InvalidArgs);
  }

  glBindFramebuffer(GL_FRAMEBUFFER, target->id);
  _active_target = desc.target;
  _in_render_pass = true;

  apply_viewport(_current_viewport.value_or(Viewport{0.f, 0.f, static_cast<f32>(target->width),
                                                     static_cast<f32>(target->height), 0.f, 1.f}));
  apply_scissor(_current_scissor.value_or(
    Scissor{0.f, 0.f, static_cast<f32>(target->width), static_cast<f32>(target->height)}));

  const auto srgb = [&]() -> bool {
    for (const auto format : target->color_formats) {
      if (format == TextureFormat::RGBA8_sRGB) {
        return true;
      }
    }
    return false;
  }();

  if (srgb) {
    glEnable(GL_FRAMEBUFFER_SRGB);
  } else {
    glDisable(GL_FRAMEBUFFER_SRGB);
  }

  bool has_depth = false;
  bool has_stencil = false;
  if (target->depth_format) {
    const auto depth_info = GLTexFormatInfo::parse(*target->depth_format);
    has_depth = depth_info.has_value();
    has_stencil = depth_info && depth_info->stencil;
  }

  const bool has_color = !target->color_formats.empty();
  GLbitfield clear_bits = 0;
  if (desc.clear_color && has_color) {
    glClearColor(desc.clear_color->r, desc.clear_color->g, desc.clear_color->b,
                 desc.clear_color->a);
    clear_bits |= GL_COLOR_BUFFER_BIT;
  }
  if (desc.depth && has_depth) {
    glClearDepth(static_cast<GLdouble>(*desc.depth));
    clear_bits |= GL_DEPTH_BUFFER_BIT;
  }
  if (desc.stencil && has_stencil) {
    glClearStencil(static_cast<GLint>(*desc.stencil));
    clear_bits |= GL_STENCIL_BUFFER_BIT;
  }

  if (clear_bits != 0) {
    GLboolean color_mask[4] = {GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE};
    GLboolean depth_mask = GL_TRUE;
    glGetBooleanv(GL_COLOR_WRITEMASK, color_mask);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &depth_mask);
    GLint stencil_front = 0;
    GLint stencil_back = 0;
    glGetIntegerv(GL_STENCIL_WRITEMASK, &stencil_front);
    glGetIntegerv(GL_STENCIL_BACK_WRITEMASK, &stencil_back);
    const GLboolean scissor_enabled = glIsEnabled(GL_SCISSOR_TEST);

    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glStencilMask(0xFF);
    glDisable(GL_SCISSOR_TEST);
    glClear(clear_bits);
    glColorMask(color_mask[0], color_mask[1], color_mask[2], color_mask[3]);
    glDepthMask(depth_mask);
    glStencilMaskSeparate(GL_FRONT, static_cast<GLuint>(stencil_front));
    glStencilMaskSeparate(GL_BACK, static_cast<GLuint>(stencil_back));
    if (scissor_enabled) {
      glEnable(GL_SCISSOR_TEST);
    } else {
      glDisable(GL_SCISSOR_TEST);
    }
  }

  return {};
}

void OpenGLContext::end_render_pass() {
  if (!_in_render_pass) {
    return;
  }
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  _in_render_pass = false;
  _active_target.reset();
  glDisable(GL_FRAMEBUFFER_SRGB);
}

void OpenGLContext::draw(u32 vertex_count, u32 instance_count, u32 first_vertex,
                         u32 first_instance) {
  if (!_in_render_pass) {
    k3d_error("OpenGL backend: draw called outside of a render pass");
    return;
  }
  if (!_current_gfx_pipeline) {
    k3d_error("OpenGL backend: draw called without a graphics pipeline");
    return;
  }
  if (vertex_count == 0 || instance_count == 0) {
    return;
  }
  const auto* pipeline = _shaders.find_gfx(*_current_gfx_pipeline);
  if (!pipeline) {
    k3d_error("OpenGL backend: draw called with a destroyed graphics pipeline");
    return;
  }
  _bind_draw_buffers(*pipeline);
  glDrawArraysInstancedBaseInstance(
    parse_topology(pipeline->topology), static_cast<GLint>(first_vertex),
    static_cast<GLsizei>(vertex_count), static_cast<GLsizei>(instance_count), first_instance);
}

void OpenGLContext::draw_indexed(u32 index_count, u32 instance_count, u32 first_index,
                                 u32 base_vertex, u32 first_instance) {
  if (!_in_render_pass) {
    k3d_error("OpenGL backend: draw_indexed called outside of a render pass");
    return;
  }
  if (!_current_gfx_pipeline) {
    k3d_error("OpenGL backend: draw_indexed called without a graphics pipeline");
    return;
  }
  const auto& index_buffer = _bindings.index_buffer();
  if (!index_buffer) {
    k3d_error("OpenGL backend: draw_indexed called without an index buffer");
    return;
  }
  if (index_count == 0 || instance_count == 0) {
    return;
  }
  const auto idx_buff = _buffers.find_buffer(index_buffer->buffer);
  if (!idx_buff) {
    k3d_error("OpenGL backend: index buffer was destroyed");
    return;
  }
  const auto pipeline = _shaders.find_gfx(*_current_gfx_pipeline);
  if (!pipeline) {
    k3d_error("OpenGL backend: draw_indexed called with a destroyed graphics pipeline");
    return;
  }
  _bind_draw_buffers(*pipeline);
  const u64 index_size = index_buffer->format == IndexFormat::U16 ? 2 : 4;
  const u64 byte_offset = index_buffer->offset + static_cast<u64>(first_index) * index_size;
  glDrawElementsInstancedBaseVertexBaseInstance(
    parse_topology(pipeline->topology), static_cast<GLsizei>(index_count),
    parse_index_type(index_buffer->format),
    reinterpret_cast<const void*>(static_cast<uintptr_t>(byte_offset)),
    static_cast<GLsizei>(instance_count), static_cast<GLint>(base_vertex), first_instance);
}

void OpenGLContext::draw_indirect(BufferHandle arg_buff, u64 offset, u32 draw_count, u32 stride) {
  if (!_in_render_pass) {
    k3d_error("OpenGL backend: draw_indirect called outside of a render pass");
    return;
  }
  if (!_current_gfx_pipeline) {
    k3d_error("OpenGL backend: draw_indirect called without a graphics pipeline");
    return;
  }
  if (draw_count == 0) {
    return;
  }
  const auto* args = _buffers.find_buffer(arg_buff);
  if (!args) {
    k3d_error("OpenGL backend: draw_indirect buffer was destroyed");
    return;
  }

  const auto& index_buffer = _bindings.index_buffer();
  const u64 command_size = index_buffer ? 20 : 16;
  const u64 actual_stride = stride == 0 ? command_size : stride;
  if (actual_stride < command_size) {
    k3d_error("OpenGL backend: draw_indirect stride is smaller than the command size");
    return;
  }
  if (offset > args->size || draw_count > (args->size - offset) / actual_stride ||
      static_cast<u64>(draw_count - 1) * actual_stride + command_size > args->size - offset) {
    k3d_error("OpenGL backend: draw_indirect arguments are out of bounds");
    return;
  }
  if (index_buffer && !_buffers.find_buffer(index_buffer->buffer)) {
    k3d_error("OpenGL backend: index buffer was destroyed");
    return;
  }

  const auto* pipeline = _shaders.find_gfx(*_current_gfx_pipeline);
  if (!pipeline) {
    k3d_error("OpenGL backend: draw_indirect called with a destroyed graphics pipeline");
    return;
  }
  _bind_draw_buffers(*pipeline);

  GLint previous = 0;
  glGetIntegerv(GL_DRAW_INDIRECT_BUFFER_BINDING, &previous);
  glBindBuffer(GL_DRAW_INDIRECT_BUFFER, args->id);
  const void* commands = reinterpret_cast<const void*>(static_cast<uintptr_t>(offset));
  if (index_buffer) {
    glMultiDrawElementsIndirect(
      parse_topology(pipeline->topology), parse_index_type(index_buffer->format), commands,
      static_cast<GLsizei>(draw_count), static_cast<GLsizei>(actual_stride));
  } else {
    glMultiDrawArraysIndirect(parse_topology(pipeline->topology), commands,
                              static_cast<GLsizei>(draw_count),
                              static_cast<GLsizei>(actual_stride));
  }
  glBindBuffer(GL_DRAW_INDIRECT_BUFFER, static_cast<GLuint>(previous));
}

void OpenGLContext::dispatch_compute(u32 x, u32 y, u32 z) {
  if (!_current_compute_pipeline) {
    k3d_error("OpenGL backend: dispatch_compute called without a compute pipeline");
    return;
  }
  if (x == 0 || y == 0 || z == 0) {
    return;
  }
  auto* pipeline = _shaders.find_comp(*_current_compute_pipeline);
  if (!pipeline) {
    k3d_error("OpenGL backend: dispatch_compute called with a destroyed compute pipeline");
    return;
  }
  glUseProgram(pipeline->program);
  // we have no explicit barrier command yet, so we'll synchronize conservatively for now
  glMemoryBarrier(GL_ALL_BARRIER_BITS);
  glDispatchCompute(x, y, z);
  glMemoryBarrier(GL_ALL_BARRIER_BITS);
}

} // namespace k3d::rhi
