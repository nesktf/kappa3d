#pragma once

#include "./common.hpp"

namespace k3d::rhi {

class GLTextureManager;

class GLRenderTargetManager {
public:
  struct RenderTargetResource {
    GLuint id = 0;
    u32 gen = 1;
    Vec<TextureFormat> color_formats;
    Option<TextureFormat> depth_format;
    u32 width = 0;
    u32 height = 0;
  };

public:
  static RenderTargetResource create_back_buffer(u32 width, u32 height);

public:
  GLRenderTargetManager(const GLCapabilities& caps, GLTextureManager& textures);
  ~GLRenderTargetManager();

  K3D_NO_COPY(GLRenderTargetManager);
  K3D_NO_MOVE(GLRenderTargetManager);

public:
  DeviceExpect<RenderTargetHandle> create_target(const RenderTargetDesc& desc);
  void destroy_target(RenderTargetHandle target) noexcept;
  RenderTargetResource* find_target(RenderTargetHandle handle) noexcept;

private:
  Ref<const GLCapabilities> _caps;
  Vec<RenderTargetResource> _targets;
  Ref<GLTextureManager> _textures;
  Vec<GLenum> _draw_buffer_cache;
};

} // namespace k3d::rhi
