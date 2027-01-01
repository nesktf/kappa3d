#pragma once

#include "./bindings.hpp"
#include "./buffer.hpp"
#include "./render_target.hpp"
#include "./shader.hpp"
#include "./texture.hpp"

namespace k3d::rhi {

class OpenGLContext final : public IRenderDevice {
private:
  struct create_t {};

public:
  using GfxPipelineResource = GLShaderManager::GfxPipelineResource;
  using ComputePipelineResource = GLShaderManager::ComputePipelineResource;
  using RenderTargetResource = GLRenderTargetManager::RenderTargetResource;

public:
  static DeviceExpect<Unq<OpenGLContext>> create(const DeviceDesc& desc);

public:
  OpenGLContext(create_t, NullRef<ILogger> logger_, GLCapabilities&& caps,
                RenderTargetResource&& back_buffer, u32 width, u32 height);
  ~OpenGLContext() override;

  K3D_NO_COPY(OpenGLContext);
  K3D_NO_MOVE(OpenGLContext);

public:
  DeviceCaps caps() const noexcept override;
  RendererBackend backend_type() const noexcept override;

public:
  DeviceExpect<Buffer> create_buffer(const BufferDesc& desc) override;
  DeviceExpect<void> update_buffer(Buffer buff, u64 offset, const void* data,
                                   size_t data_size) override;
  void destroy_buffer(Buffer buff) noexcept override;

public:
  DeviceExpect<Texture> create_texture(const TextureDesc& desc) override;
  DeviceExpect<void> update_texture(Texture tex, const TextureRegion& region, const void* data,
                                    u32 row_pitch) override;
  void destroy_texture(Texture tex) noexcept override;

public:
  DeviceExpect<Sampler> create_sampler(const SamplerDesc& desc) override;
  void destroy_sampler(Sampler sampler) noexcept override;

public:
  DeviceExpect<BindGroup> create_bind_group(const BindGroupDesc& desc) override;
  void destroy_bind_group(BindGroup bind) override;
  DeviceExpect<BindGroupLayout> create_bind_group_layout(const BindGroupLayoutDesc& desc) override;
  void destroy_bind_group_layout(BindGroupLayout layout) noexcept override;

public:
  DeviceExpect<Shader> create_shader(const ShaderDesc& desc) override;
  void destroy_shader(Shader shader) noexcept override;
  DeviceExpect<GfxPipeline> create_gfx_pipeline(const GfxPipelineDesc& desc) override;
  void destroy_gfx_pipeline(GfxPipeline gfx) noexcept override;
  DeviceExpect<ComputePipeline> create_compute_pipeline(const ComputePipelineDesc& desc) override;
  void destroy_compute_pipeline(ComputePipeline comp) noexcept override;

public:
  DeviceExpect<RenderTarget> create_target(const RenderTargetDesc& desc) override;
  void destroy_target(RenderTarget target) noexcept override;

public:
  IRenderDevice& set_pipeline(GfxPipeline gfx) override;
  IRenderDevice& set_compute_pipeline(ComputePipeline comp) override;
  IRenderDevice& set_bind_group(u32 slot, BindGroup group) override;
  IRenderDevice& set_vertex_buffer(u32 slot, Buffer buff, u64 offset) override;
  IRenderDevice& set_index_buffer(Option<Buffer> buff, IndexFormat format, u64 offset) override;
  IRenderDevice& set_viewport(const Viewport& viewport) override;
  IRenderDevice& set_scissor(const Scissor& scissor) override;
  IRenderDevice& set_push_constants(const void* data, size_t size) override;

public:
  DeviceExpect<void> resize_swapchain(u32 w, u32 h) override;
  DeviceExpect<void> begin_frame() override;
  DeviceExpect<void> end_frame() override;
  void wait_idle() override;
  RenderTarget current_back_buffer() override;
  DeviceExpect<void> begin_render_pass(const RenderPassDesc& desc) override;
  void end_render_pass() override;
  void draw(u32 vertex_count, u32 instance_count, u32 first_vertex, u32 first_instance) override;
  void draw_indexed(u32 index_count, u32 instance_count, u32 first_index, u32 base_vertex,
                    u32 first_instance) override;
  void draw_indirect(Buffer arg_buff, u64 offset, u32 draw_count, u32 stride) override;
  void dispatch_compute(u32 x, u32 y, u32 z) override;

private:
  RenderTargetResource* _find_render_target(RenderTarget target);

private:
  NullRef<ILogger> logger;
  GLCapabilities _gl_caps;
  GLTextureManager _textures;
  GLBufferManager _buffers;
  GLBindingManager _bindings;
  GLShaderManager _shaders;
  GLRenderTargetManager _render_targets;
  RenderTargetResource _back_buffer;
  u32 _width;
  u32 _height;
  Option<Viewport> _current_viewport;
  Option<Scissor> _current_scissor;
  Option<RenderTarget> _active_target;
  Option<GfxPipeline> _current_gfx_pipeline;
  Option<ComputePipeline> _current_compute_pipeline;
  bool _push_constants_warned;
  bool _in_frame;
  bool _in_render_pass;
};

} // namespace k3d::rhi
