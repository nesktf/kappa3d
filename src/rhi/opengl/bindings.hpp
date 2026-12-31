#pragma once

#include "./common.hpp"
#include "./shader.hpp"

namespace k3d::rhi {

class GLBufferManager;
class GLTextureManager;

class GLBindingManager {
public:
  static constexpr u32 MAX_BIND_GROUPS = 4;

  struct VertexBufferBinding {
    OptionBufferHandle buffer;
    u64 offset;
  };

  struct IndexBufferBinding {
    BufferHandle buffer;
    IndexFormat format;
    u64 offset;
  };

  struct AppliedBinding {
    u32 binding;
    BindGroupKind kind;
    GLenum texture_target{};
  };

  struct BindGroupLayoutResource {
    bool active = true;
    u32 gen = 1;
    Vec<BindGroupLayout> entries;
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

  using GfxPipelineResource = GLShaderManager::GfxPipelineResource;

public:
  GLBindingManager(NullRef<ILogger> logger_, const GLCapabilities& caps, GLBufferManager& buffers,
                   GLTextureManager& textures);

public:
  DeviceExpect<BindGroupLayoutHandle> create_bind_group_layout(const BindGroupLayoutDesc& desc);
  void destroy_bind_group_layout(BindGroupLayoutHandle layout) noexcept;
  BindGroupLayoutResource* find_layout(BindGroupLayoutHandle layout) noexcept;

  DeviceExpect<BindGroupHandle> create_bind_group(const BindGroupDesc& desc);
  void destroy_bind_group(BindGroupHandle bind) noexcept;
  BindGroupResource* find_bind_group(BindGroupHandle bind) noexcept;

  void set_bind_group(u32 slot, BindGroupHandle group);
  void bind_vertex_buffer(u32 slot, BufferHandle buff, u64 offset);
  void bind_index_buffer(OptionBufferHandle buff, IndexFormat format, u64 offset);
  void bind_draw_buffers(const GfxPipelineResource& pipeline);

  const Option<IndexBufferBinding>& index_buffer() const noexcept { return _index_buffer; }

private:
  NullRef<ILogger> logger;
  Ref<const GLCapabilities> _caps;
  Ref<GLBufferManager> _buffers;
  Ref<GLTextureManager> _textures;
  Vec<BindGroupResource> _bind_groups;
  Vec<BindGroupLayoutResource> _bind_group_layouts;
  Vec<VertexBufferBinding> _vertex_buffers;
  Option<IndexBufferBinding> _index_buffer;
  Vec<Vec<AppliedBinding>> _applied_groups;
  std::unordered_set<u32> _bindings_set_cache;
  Vec<Ref<const BindGroupBinding>> _sampled_tex_cache;
  Vec<Ref<const BindGroupBinding>> _sampler_bind_cache;
};

} // namespace k3d::rhi
