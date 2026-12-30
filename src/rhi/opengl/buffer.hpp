#pragma once

#include "./common.hpp"

namespace k3d::rhi {

class GLBufferManager {
public:
  struct BufferResource {
    GLuint id = 0;
    u32 gen = 1;
    u64 size = 0;
    BitFlags<BufferUsageFlags> usage;
  };

public:
  GLBufferManager(const GLCapabilities& caps);
  ~GLBufferManager();

  K3D_NO_COPY(GLBufferManager);
  K3D_NO_MOVE(GLBufferManager);

public:
  DeviceExpect<BufferHandle> create_buffer(const BufferDesc& desc);
  DeviceExpect<void> update_buffer(BufferHandle buff, u64 offset, const void* data,
                                   size_t data_size);
  void destroy_buffer(BufferHandle buff) noexcept;
  BufferResource* find_buffer(BufferHandle handle) noexcept;

private:
  Ref<const GLCapabilities> _caps;
  Vec<BufferResource> _buffers;
};

} // namespace k3d::rhi
