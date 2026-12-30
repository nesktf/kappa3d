#pragma once

#include "./common.hpp"

#include <variant>

namespace k3d::rhi {

using PFN_glSpecializeShader = void(APIENTRY*)(GLuint shader, const GLchar* entry_point,
                                               GLuint specialization_count,
                                               const GLuint* constant_indices,
                                               const GLuint* constant_valñues);

class GLShaderManager {
public:
  struct ShaderResource {
    bool active = true;
    u32 gen = 0;
    ShaderStage stage = ShaderStage::Vertex;
    std::string entrypoint;
    Vec<u8> bytecode;
    bool spirv = false;
  };

  struct GfxPipelineResource {
    GLuint program = 0;
    u32 gen = 0;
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
    u32 gen = 0;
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
    std::variant<BufferHandle, TextureHandle, SamplerHandle> handle;
    u64 offset = 0;
    u64 range = 0;
  };

  struct BindGroupResource {
    bool active = true;
    u32 gen = 0;
    Vec<BindGroupBinding> entries;
  };

  struct BindGroupLayoutResource {
    bool active = true;
    u32 gen = 0;
    Vec<BindGroupLayout> entries;
  };

public:
  GLShaderManager(const GLCapabilities& caps, PFN_glSpecializeShader specialize_shader);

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

  BindGroupLayoutResource* find_layout(BindGroupLayoutHandle layout) noexcept;

private:
  Ref<const GLCapabilities> _caps;
  PFN_glSpecializeShader _specialize_shader;
  Vec<ShaderResource> _shaders;
  Vec<GfxPipelineResource> _gfx_pips;
  Vec<ComputePipelineResource> _comp_pips;
  Vec<BindGroupResource> _bind_groups;
  Vec<BindGroupLayoutResource> _bind_group_layouts;
  Vec<MappedAttribute> _attrib_cache;
  std::unordered_set<u32> _location_cache;
};

} // namespace k3d::rhi
