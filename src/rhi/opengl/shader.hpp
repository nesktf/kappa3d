#pragma once

#include "./common.hpp"
#include "../../internal.hpp"

namespace k3d::rhi {

class GLBufferManager;
class GLTextureManager;

class GLShaderManager {
public:
  struct ShaderResource {
    bool active = true;
    u32 gen = 1;
    ShaderStage stage = ShaderStage::Vertex;
    std::string entrypoint;
    Vec<u8> bytecode;
    bool spirv = false;
  };

  struct GfxPipelineResource {
    GLuint program = 0;
    u32 gen = 1;
    GLuint vao = 0;
    u32 vertex_stride = 0;
    PrimitiveTopology topology = PrimitiveTopology::TriangleList;
    CullMode cull_mode = CullMode::None;
    BlendMode blend = BlendMode::None;
    Option<DepthOpts> depth_test;
    Vec<TextureFormat> color_formats;
    Vec<BindGroupLayoutHandle> bind_group_layouts;
  };

  struct ComputePipelineResource {
    GLuint program = 0;
    u32 gen = 1;
    Vec<BindGroupLayoutHandle> bind_group_layouts;
  };

  struct MappedAttribute {
    GLuint location = 0;
    GLint size = 0;
    GLenum type = 0;
    GLboolean normalized = GL_FALSE;
    GLuint offset = 0;
    u32 bytes = 0;
  };

  struct BindGroupBinding {
    u32 binding = 0;
    BindGroupKind kind = BindGroupKind::UniformBuffer;
    BindVariant handle;
    u64 offset = 0;
    u64 range = 0;
  };

  struct BindGroupResource {
    bool active = true;
    u32 gen = 1;
    Vec<BindGroupBinding> entries;
  };

  struct BindGroupLayoutResource {
    bool active = true;
    u32 gen = 1;
    Vec<BindGroupLayout> entries;
  };

public:
  GLShaderManager(NullRef<ILogger> logger_, const GLCapabilities& caps, GLBufferManager& buffers,
                  GLTextureManager& textures);
  ~GLShaderManager();

  K3D_NO_COPY(GLShaderManager);
  K3D_NO_MOVE(GLShaderManager);

public:
  DeviceExpect<ShaderHandle> create_shader(const ShaderDesc& desc);
  void destroy_shader(ShaderHandle shader) noexcept;
  ShaderResource* find_shader(ShaderHandle shader) noexcept;

  DeviceExpect<GfxPipelineHandle> create_gfx(const GfxPipelineDesc& desc);
  void destroy_gfx(GfxPipelineHandle gfx) noexcept;
  GfxPipelineResource* find_gfx(GfxPipelineHandle gfx) noexcept;

  DeviceExpect<ComputePipelineHandle> create_comp(const ComputePipelineDesc& desc);
  void destroy_comp(ComputePipelineHandle comp) noexcept;
  ComputePipelineResource* find_comp(ComputePipelineHandle gfx) noexcept;

  DeviceExpect<BindGroupLayoutHandle> create_bind_group_layout(const BindGroupLayoutDesc& desc);
  void destroy_bind_group_layout(BindGroupLayoutHandle layout) noexcept;
  BindGroupLayoutResource* find_layout(BindGroupLayoutHandle layout) noexcept;

  DeviceExpect<BindGroupHandle> create_bind_group(const BindGroupDesc& desc);
  void destroy_bind_group(BindGroupHandle bind) noexcept;
  BindGroupResource* find_bind_group(BindGroupHandle bind) noexcept;

private:
  NullRef<ILogger> logger;
  Ref<const GLCapabilities> _caps;
  Ref<GLBufferManager> _buffers;
  Ref<GLTextureManager> _textures;
  Vec<ShaderResource> _shaders;
  Vec<GfxPipelineResource> _gfx_pips;
  Vec<ComputePipelineResource> _comp_pips;
  Vec<BindGroupResource> _bind_groups;
  Vec<BindGroupLayoutResource> _bind_group_layouts;
  Vec<MappedAttribute> _attrib_cache;
  std::unordered_set<u32> _location_cache;
  std::unordered_set<u32> _bindings_set_cache;
};

} // namespace k3d::rhi
