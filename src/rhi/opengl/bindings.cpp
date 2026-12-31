#include "./bindings.hpp"

#include "../../internal.hpp"
#include "./buffer.hpp"
#include "./texture.hpp"

#include <algorithm>

namespace k3d::rhi {

GLBindingManager::GLBindingManager(NullRef<ILogger> logger_, const GLCapabilities& caps,
                                   GLBufferManager& buffers, GLTextureManager& textures) :
    logger(logger_), _caps(caps), _buffers(buffers), _textures(textures) {}

DeviceExpect<BindGroupLayoutHandle>
GLBindingManager::create_bind_group_layout(const BindGroupLayoutDesc& desc) {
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

void GLBindingManager::destroy_bind_group_layout(BindGroupLayoutHandle layout) noexcept {
  if (auto* resource = find_layout(layout)) {
    k3d_assert(resource->active);
    resource->active = false;
    resource->entries.clear();
  }
}

auto GLBindingManager::find_layout(BindGroupLayoutHandle layout) noexcept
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
  -> DeviceExpect<GLBindingManager::BindGroupBinding> {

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

DeviceExpect<BindGroupHandle> GLBindingManager::create_bind_group(const BindGroupDesc& desc) {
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

void GLBindingManager::destroy_bind_group(BindGroupHandle bind) noexcept {
  if (auto* resource = find_bind_group(bind)) {
    k3d_assert(resource->active);
    resource->active = false;
    resource->entries.clear();
  }
}

auto GLBindingManager::find_bind_group(BindGroupHandle bind) noexcept -> BindGroupResource* {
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

void GLBindingManager::set_bind_group(u32 slot, BindGroupHandle group) {
  if (slot >= MAX_BIND_GROUPS) {
    k3d_error("OpenGL backend: bind group slot {} exceeds the device limit", slot);
    return;
  }
  const auto resource = find_bind_group(group);
  if (!resource) {
    k3d_error("OpenGL backend: set_bind_group called with an invalid bind group handle");
    return;
  }
  GLint previous_active = GL_ACTIVE_TEXTURE;
  glGetIntegerv(GL_ACTIVE_TEXTURE, &previous_active);

  if (slot >= _applied_groups.size()) {
    _applied_groups.resize(slot + 1);
  }
  for (const auto& binding : _applied_groups[slot]) {
    switch (binding.kind) {
      case BindGroupKind::UniformBuffer: {
        if (binding.binding < static_cast<u32>(_caps->max_uniform_buffer_bindings)) {
          glBindBufferBase(GL_UNIFORM_BUFFER, binding.binding, 0);
        }
      } break;
      case BindGroupKind::StorageBuffer: {
        if (binding.binding < static_cast<u32>(_caps->max_storage_buffer_bindings)) {
          glBindBufferBase(GL_SHADER_STORAGE_BUFFER, binding.binding, 0);
        }
      } break;
      case BindGroupKind::SampledTexture: {
        if (binding.binding < static_cast<u32>(_caps->max_texture_units)) {
          glActiveTexture(GL_TEXTURE0 + binding.binding);
          if (binding.texture_target != 0) {
            glBindTexture(binding.texture_target, 0);
          }
          glBindSampler(binding.binding, 0);
        }
      } break;
      case BindGroupKind::Sampler: {
        if (binding.binding < static_cast<u32>(_caps->max_texture_units)) {
          glBindSampler(binding.binding, 0);
        }
      } break;
      case BindGroupKind::StorageTexture: {
        if (binding.binding < static_cast<u32>(_caps->max_image_units)) {
          glBindImageTexture(binding.binding, 0, 0, GL_FALSE, 0, GL_READ_WRITE, GL_RGBA8);
        }
      } break;
    }
  }

  auto& applied = _applied_groups[slot];
  applied.clear();
  _sampled_tex_cache.clear();
  _sampler_bind_cache.clear();

  for (const auto& binding : resource->entries) {
    switch (binding.kind) {
      case BindGroupKind::UniformBuffer:
        [[fallthrough]];
      case BindGroupKind::StorageBuffer: {
        const auto buffer_handle = std::get_if<BufferHandle>(&binding.handle);
        k3d_assert(buffer_handle);
        const auto buffer = _buffers->find_buffer(*buffer_handle);
        if (!buffer) {
          k3d_error("OpenGL backend: bind group references invalid buffer");
          break;
        }
        const auto limit = binding.kind == BindGroupKind::UniformBuffer
                           ? _caps->max_uniform_buffer_bindings
                           : _caps->max_storage_buffer_bindings;
        if (binding.binding >= static_cast<u32>(limit)) {
          k3d_error("OpenGL backend: buffer binding {} exceeds the GL limit", binding.binding);
          break;
        }
        const u64 range = binding.range == 0
                          ? buffer->size - std::min(binding.offset, buffer->size)
                          : binding.range;
        if (binding.offset > buffer->size || range == 0 || range > buffer->size - binding.offset) {
          k3d_error("OpenGL backend: buffer binding {} range is out of bounds", binding.binding);
          break;
        }
        const auto alignment = binding.kind == BindGroupKind::UniformBuffer
                               ? _caps->uniform_buffer_alignment
                               : _caps->storage_buffer_alignment;
        if (binding.offset % static_cast<u64>(alignment) != 0) {
          k3d_error("OpenGL backend: buffer binding {} offset is not aligned to {} bytes",
                    binding.binding, alignment);
          break;
        }
        glBindBufferRange(binding.kind == BindGroupKind::UniformBuffer ? GL_UNIFORM_BUFFER
                                                                       : GL_SHADER_STORAGE_BUFFER,
                          binding.binding, buffer->id, static_cast<GLintptr>(binding.offset),
                          static_cast<GLsizeiptr>(range));

        AppliedBinding entry{};
        entry.binding = binding.binding;
        entry.kind = binding.kind;
        applied.push_back(entry);
      } break;
      case BindGroupKind::SampledTexture: {
        const auto texture_handle = std::get_if<TextureHandle>(&binding.handle);
        k3d_assert(texture_handle);
        const auto texture = _textures->find_texture(*texture_handle);
        if (!texture) {
          k3d_error("OpenGL backend: bind group references invalid texture");
          break;
        }
        if (binding.binding >= static_cast<u32>(_caps->max_texture_units)) {
          k3d_error("OpenGL backend: texture binding {} exceeds the GL limit", binding.binding);
          break;
        }
        glActiveTexture(GL_TEXTURE0 + binding.binding);
        glBindTexture(texture->target, texture->id);

        AppliedBinding entry{};
        entry.binding = binding.binding;
        entry.kind = BindGroupKind::SampledTexture;
        entry.texture_target = texture->target;
        _sampled_tex_cache.emplace_back(binding);
        applied.push_back(entry);
      } break;
      case BindGroupKind::Sampler: {
        _sampler_bind_cache.push_back(binding);
      } break;
      case BindGroupKind::StorageTexture: {
        const auto texture_handle = std::get_if<TextureHandle>(&binding.handle);
        k3d_assert(texture_handle);
        const auto texture = _textures->find_texture(*texture_handle);
        if (!texture) {
          k3d_error("OpenGL backend: bind group references invalid storage texture");
          break;
        }
        const auto format_info = GLTexFormatInfo::parse(texture->format);
        if (texture->sample_count > 1 || !format_info || format_info->compressed) {
          k3d_error("OpenGL backend: texture cannot be used as a storage image");
          break;
        }
        if (binding.binding >= static_cast<u32>(_caps->max_image_units)) {
          k3d_error("OpenGL backend: image binding {} exceeds the GL limit", binding.binding);
          break;
        }
        const GLboolean layered = texture->type == TextureType::Texture2D ? GL_FALSE : GL_TRUE;
        glBindImageTexture(binding.binding, texture->id, 0, layered, 0, GL_READ_WRITE,
                           format_info->internal_format);

        AppliedBinding entry{};
        entry.binding = binding.binding;
        entry.kind = BindGroupKind::StorageTexture;
        applied.push_back(entry);
        break;
      }
    }
  }

  for (size_t i = 0; i < _sampled_tex_cache.size(); ++i) {
    const u32 unit = _sampled_tex_cache[i]->binding;
    if (i < _sampler_bind_cache.size()) {
      const auto sampler_handle = std::get_if<SamplerHandle>(&_sampler_bind_cache[i]->handle);
      k3d_assert(sampler_handle);
      const auto sampler = _textures->find_sampler(*sampler_handle);
      if (sampler) {
        glBindSampler(unit, sampler->id);
      } else {
        k3d_error("OpenGL backend: bind group references invalid sampler");
        glBindSampler(unit, 0);
      }
      AppliedBinding entry{};
      entry.binding = unit;
      entry.kind = BindGroupKind::Sampler;
      applied.push_back(entry);
    } else {
      glBindSampler(unit, 0);
    }
  }
  for (size_t i = _sampled_tex_cache.size(); i < _sampler_bind_cache.size(); ++i) {
    const u32 unit = _sampler_bind_cache[i]->binding;
    k3d_assert(unit < static_cast<u32>(_caps->max_texture_units));
    const auto* sampler_handle = std::get_if<SamplerHandle>(&_sampler_bind_cache[i]->handle);
    k3d_assert(sampler_handle);
    const auto* sampler = _textures->find_sampler(*sampler_handle);
    if (!sampler) {
      continue;
    }
    glBindSampler(unit, sampler->id);
    AppliedBinding entry{};
    entry.binding = unit;
    entry.kind = BindGroupKind::Sampler;
    applied.push_back(entry);
  }

  glActiveTexture(static_cast<GLenum>(previous_active));
}

void GLBindingManager::bind_vertex_buffer(u32 slot, BufferHandle buff, u64 offset) {
  k3d_assert(buff != BUFFER_HANDLE_NONE);
  const auto* buffer = _buffers->find_buffer(buff);
  if (!buffer) {
    k3d_error("OpenGL backend: set_vertex_buffer called with an invalid buffer handle");
    return;
  }
  if (slot >= static_cast<u32>(_caps->max_vertex_bindings)) {
    k3d_error("OpenGL backend: vertex buffer slot {} exceeds the GL limit", slot);
    return;
  }
  if (offset > buffer->size) {
    k3d_error("OpenGL backend: vertex buffer offset is out of bounds");
    return;
  }
  if (slot >= _vertex_buffers.size()) {
    _vertex_buffers.resize(slot + 1);
  }
  _vertex_buffers[slot] = VertexBufferBinding{buff, offset};
}

void GLBindingManager::bind_index_buffer(OptionBufferHandle buff, IndexFormat format, u64 offset) {
  if (!buff) {
    _index_buffer.reset();
    return;
  }
  const auto* buffer = _buffers->find_buffer(*buff);
  if (!buffer) {
    k3d_error("OpenGL backend: set_index_buffer called with an invalid buffer handle");
    return;
  }
  if (offset > buffer->size) {
    k3d_error("OpenGL backend: index buffer offset is out of bounds");
    return;
  }
  _index_buffer.emplace(*buff, format, offset);
}

void GLBindingManager::bind_draw_buffers(const GfxPipelineResource& pipeline) {
  glUseProgram(pipeline.program);
  glBindVertexArray(pipeline.vao);

  for (u32 slot = 0; slot < _vertex_buffers.size(); ++slot) {
    const auto& binding = _vertex_buffers[slot];
    if (!binding.buffer) {
      continue;
    }
    if (slot >= static_cast<u32>(_caps->max_vertex_bindings)) {
      continue;
    }
    const auto* buffer = _buffers->find_buffer(*binding.buffer);
    if (!buffer) {
      k3d_error("OpenGL backend: vertex buffer was destroyed");
      continue;
    }
    if (binding.offset > buffer->size) {
      k3d_error("OpenGL backend: vertex buffer offset is out of bounds");
      continue;
    }
    glBindVertexBuffer(slot, buffer->id, static_cast<GLintptr>(binding.offset),
                       static_cast<GLsizei>(pipeline.vertex_stride));
  }

  if (_index_buffer) {
    k3d_assert(_index_buffer->buffer != BUFFER_HANDLE_NONE);
    const auto* buffer = _buffers->find_buffer(_index_buffer->buffer);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffer ? buffer->id : 0);
  } else {
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
  }
}

} // namespace k3d::rhi
