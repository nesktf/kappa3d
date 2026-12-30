#pragma once

#include "./common.hpp"

namespace k3d::rhi {

class GLTextureManager {
public:
  struct TextureResource {
    GLuint id = 0;
    u32 gen = 1;
    TextureType type = TextureType::Texture2D;
    TextureFormat format = TextureFormat::RGBA8;
    GLenum target = 0;
    u32 width = 0;
    u32 height = 0;
    u32 depth_or_layers = 1;
    u32 mip_levels = 1;
    u32 sample_count = 1;
    BitFlags<TextureUsageFlags> usage;
  };

  struct SamplerResource {
    GLuint id = 0;
    u32 gen = 0;
  };

public:
  GLTextureManager(const GLCapabilities& caps);
  ~GLTextureManager();

  K3D_NO_COPY(GLTextureManager);
  K3D_NO_MOVE(GLTextureManager);

public:
  DeviceExpect<TextureHandle> create_texture(const TextureDesc& desc);
  void destroy_texture(TextureHandle handle) noexcept;
  DeviceExpect<void> update_texture(TextureHandle handle, const TextureRegion& region,
                                    const void* data, u32 row_pitch);
  TextureResource* find_texture(TextureHandle handle);

  DeviceExpect<SamplerHandle> create_sampler(const SamplerDesc& desc);
  void destroy_sampler(SamplerHandle sampler) noexcept;
  SamplerResource* find_sampler(SamplerHandle handle);

private:
  Ref<const GLCapabilities> _caps;
  Vec<TextureResource> _textures;
  Vec<SamplerResource> _samplers;
  Vec<u8> _scratch_buff;
};

} // namespace k3d::rhi
