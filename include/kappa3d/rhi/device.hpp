#pragma once

#include <kappa3d/util/expected.hpp>
#include <kappa3d/util/optional.hpp>

namespace k3d::rhi {

K3D_ENUM_HANDLE(TextureHandle, TEXTURE_HANDLE_NONE, u64, 0);
using NullTextureHandle = NullInt<TextureHandle, TEXTURE_HANDLE_NONE>;

K3D_ENUM_HANDLE(BufferHandle, BUFFER_HANDLE_NONE, u64, 0);
using NullBufferHandle = NullInt<BufferHandle, BUFFER_HANDLE_NONE>;

class IRenderDevice;

enum class DeviceError {
  OutOfMemory,
};

template<typename T>
using DeviceExpect = Expected<T, DeviceError>;

template<typename T>
struct HandleTraits;

template<typename T>
class UnqHandle {
public:
  UnqHandle(T handle, IRenderDevice& device) noexcept : _handle(handle), _device(&device) {}

public:
private:
  T _handle;
  IRenderDevice* _device;
};

enum class Texture : u32 {};

struct TextureDesc {};

template<>
struct HandleTraits<Texture> {
  using desc_type = TextureDesc;
};

using UnqTexture = UnqHandle<Texture>;

class IRenderDevice {
public:
  virtual ~IRenderDevice() = default;

public:
  virtual DeviceExpect<Texture> create_texture(const TextureDesc& desc) = 0;
  virtual DeviceExpect<void> update_texture(Texture tex) = 0;
};

DeviceExpect<UnqTexture> create_texture(IRenderDevice& device, const TextureDesc& desc);

} // namespace k3d::rhi
