#include "./buffer.hpp"

#include <algorithm>

namespace k3d::rhi {

GLBufferManager::GLBufferManager(const GLCapabilities& caps) : _caps(caps), _buffers() {}

GLBufferManager::~GLBufferManager() {
  for (auto& buffer : _buffers) {
    if (buffer.id != 0) {
      glDeleteBuffers(1, &buffer.id);
      buffer.id = 0;
    }
  }
}

DeviceExpect<BufferHandle> GLBufferManager::create_buffer(const BufferDesc& desc) {
  if (desc.size == 0) {
    return unexpected(DeviceError::InvalidArgs);
  }

  GLuint id = 0;
  glGenBuffers(1, &id);
  if (id == 0) {
    return unexpected(DeviceError::OutOfMemory);
  }

  GLint previous = 0;
  glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previous);
  glBindBuffer(GL_ARRAY_BUFFER, id);
  glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(desc.size), desc.initial_data,
               GL_DYNAMIC_DRAW);
  glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(previous));

  const auto init_buffer = [&](BufferResource& resource) {
    resource.id = id;
    resource.size = desc.size;
    resource.usage = desc.usage;
  };

  const auto it = std::find_if(_buffers.begin(), _buffers.end(),
                               [](const auto& buffer) { return buffer.id == 0; });
  if (it == _buffers.end()) {
    const u32 idx = static_cast<u32>(_buffers.size());
    auto& buffer = _buffers.emplace_back();
    init_buffer(buffer);
    return pack_handle<BufferHandle>(idx, buffer.gen);
  } else {
    const u32 idx = static_cast<u32>(std::distance(_buffers.begin(), it));
    init_buffer(*it);
    ++it->gen;
    return pack_handle<BufferHandle>(idx, it->gen);
  }
}

DeviceExpect<void> GLBufferManager::update_buffer(BufferHandle buff, u64 offset, const void* data,
                                                  size_t data_size) {
  auto* buffer = find_buffer(buff);
  if (!buffer) {
    return unexpected(DeviceError::InvalidArgs);
  }
  if (data_size == 0) {
    return {};
  }
  if (!data || offset > buffer->size || data_size > buffer->size - offset) {
    return unexpected(DeviceError::InvalidArgs);
  }

  GLint previous = 0;
  glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previous);
  glBindBuffer(GL_ARRAY_BUFFER, buffer->id);
  glBufferSubData(GL_ARRAY_BUFFER, static_cast<GLintptr>(offset),
                  static_cast<GLsizeiptr>(data_size), data);
  glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(previous));
  return {};
}

void GLBufferManager::destroy_buffer(BufferHandle buff) noexcept {
  if (auto* buffer = find_buffer(buff)) {
    k3d_assert(buffer->id != 0);
    glDeleteBuffers(1, &buffer->id);
    buffer->id = 0;
  }
}

auto GLBufferManager::find_buffer(BufferHandle handle) noexcept -> BufferResource* {
  k3d_assert(handle != BUFFER_HANDLE_NONE);
  const auto [idx, gen] = unpack_handle(handle);
  if (idx >= _buffers.size()) {
    return nullptr;
  }
  auto& buffer = _buffers[idx];
  if (buffer.gen != gen || buffer.id == 0) {
    return nullptr;
  }
  return &buffer;
}

} // namespace k3d::rhi
