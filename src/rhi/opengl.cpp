#include "./opengl.hpp"

namespace k3d::rhi {

OpenGLDevice::OpenGLDevice() {}

OpenGLDevice::~OpenGLDevice() {}

DeviceCaps OpenGLDevice::caps() const noexcept {
  return {};
}

RendererBackend OpenGLDevice::backend_type() const noexcept {
  return RendererBackend::OpenGL4;
}

DeviceExpect<BufferHandle> OpenGLDevice::create_buffer(const BufferDesc& desc) {
  K3D_UNUSED(desc);
  return {};
}

DeviceExpect<void> OpenGLDevice::update_buffer(BufferHandle buff, u64 offset, const void* data,
                                               size_t data_size) {
  K3D_UNUSED(buff);
  K3D_UNUSED(offset);
  K3D_UNUSED(data);
  K3D_UNUSED(data_size);
  return {};
}

void OpenGLDevice::destroy_buffer(BufferHandle buff) noexcept {
  K3D_UNUSED(buff);
}

DeviceExpect<TextureHandle> OpenGLDevice::create_texture(const TextureDesc& desc) {
  K3D_UNUSED(desc);
  return {};
}

DeviceExpect<void> OpenGLDevice::update_texture(TextureHandle tex, const TextureRegion& region,
                                                const void* data, u32 row_pitch) {
  K3D_UNUSED(tex);
  K3D_UNUSED(region);
  K3D_UNUSED(data);
  K3D_UNUSED(row_pitch);
  return {};
}

void OpenGLDevice::destroy_texture(TextureHandle tex) noexcept {
  K3D_UNUSED(tex);
}

DeviceExpect<SamplerHandle> OpenGLDevice::create_sampler(const SamplerDesc& desc) {
  K3D_UNUSED(desc);
  return {};
}

void OpenGLDevice::destroy_sampler(SamplerHandle sampler) noexcept {
  K3D_UNUSED(sampler);
}

DeviceExpect<BindGroupHandle> OpenGLDevice::create_bind_group(const BindGroupDesc& desc) {
  K3D_UNUSED(desc);
  return {};
}

void OpenGLDevice::destroy_bind_group(BindGroupHandle bind) {
  K3D_UNUSED(bind);
}

DeviceExpect<BindGroupLayoutHandle>
OpenGLDevice::create_bind_group_layout(const BindGroupLayoutDesc& desc) {
  K3D_UNUSED(desc);
  return {};
}

void OpenGLDevice::destroy_bind_group_layout(BindGroupLayoutHandle layout) noexcept {
  K3D_UNUSED(layout);
}

DeviceExpect<ShaderHandle> OpenGLDevice::create_shader(const ShaderDesc& desc) {
  K3D_UNUSED(desc);
  return {};
}

void OpenGLDevice::destroy_shader(ShaderHandle shader) noexcept {
  K3D_UNUSED(shader);
}

DeviceExpect<GfxPipelineHandle> OpenGLDevice::create_gfx_pipeline(const GfxPipelineDesc& desc) {
  K3D_UNUSED(desc);
  return {};
}

void OpenGLDevice::destroy_gfx_pipeline(GfxPipelineHandle gfx) noexcept {
  K3D_UNUSED(gfx);
}

DeviceExpect<ComputePipelineHandle>
OpenGLDevice::create_compute_pipeline(const ComputePipelineDesc& desc) {
  K3D_UNUSED(desc);
  return {};
}

void OpenGLDevice::destroy_compute_pipeline(ComputePipelineHandle comp) noexcept {
  K3D_UNUSED(comp);
}

DeviceExpect<RenderTargetHandle> OpenGLDevice::create_target(const RenderTargetDesc& desc) {
  K3D_UNUSED(desc);
  return {};
}

void OpenGLDevice::destroy_target(RenderTargetHandle target) noexcept {
  K3D_UNUSED(target);
}

IRenderDevice& OpenGLDevice::set_pipeline(GfxPipelineHandle gfx) {
  K3D_UNUSED(gfx);
  return *this;
}

IRenderDevice& OpenGLDevice::set_bind_group(u32 slot, BindGroupHandle group) {
  K3D_UNUSED(slot);
  K3D_UNUSED(group);
  return *this;
}

IRenderDevice& OpenGLDevice::set_vertex_buffer(u32 slot, BufferHandle buff, u64 offset) {
  K3D_UNUSED(slot);
  K3D_UNUSED(buff);
  K3D_UNUSED(offset);
  return *this;
}

IRenderDevice& OpenGLDevice::set_index_buffer(BufferHandle buff, IndexFormat format, u64 offset) {
  K3D_UNUSED(buff);
  K3D_UNUSED(format);
  K3D_UNUSED(offset);
  return *this;
}

IRenderDevice& OpenGLDevice::set_viewport(const Viewport& viewport) {
  K3D_UNUSED(viewport);
  return *this;
}

IRenderDevice& OpenGLDevice::set_scissor(const Scissor& scissor) {
  K3D_UNUSED(scissor);
  return *this;
}

IRenderDevice& OpenGLDevice::set_push_constants(const void* data, size_t size) {
  K3D_UNUSED(data);
  K3D_UNUSED(size);
  return *this;
}

DeviceExpect<void> OpenGLDevice::resize_swapchain(u32 w, u32 h) {
  K3D_UNUSED(w);
  K3D_UNUSED(h);
  return {};
}

DeviceExpect<void> OpenGLDevice::begin_frame() {
  return {};
}

DeviceExpect<void> OpenGLDevice::end_frame() {
  return {};
}

void OpenGLDevice::wait_idle() {}

RenderTargetHandle OpenGLDevice::current_back_buffer() {
  return {};
}

DeviceExpect<void> OpenGLDevice::begin_render_pass(const RenderPassDesc& desc) {
  K3D_UNUSED(desc);
  return {};
}

void OpenGLDevice::end_render_pass() {}

void OpenGLDevice::draw(u32 vertex_count, u32 instance_count, u32 first_vertex,
                        u32 first_instance) {
  K3D_UNUSED(vertex_count);
  K3D_UNUSED(instance_count);
  K3D_UNUSED(first_vertex);
  K3D_UNUSED(first_instance);
}

void OpenGLDevice::draw_indexed(u32 index_count, u32 instance_count, u32 first_index,
                                u32 base_vertex, u32 first_instance) {
  K3D_UNUSED(index_count);
  K3D_UNUSED(instance_count);
  K3D_UNUSED(first_index);
  K3D_UNUSED(base_vertex);
  K3D_UNUSED(first_instance);
}

void OpenGLDevice::draw_indirect(BufferHandle args_buff, u64 offset, u32 draw_count, u32 stride) {
  K3D_UNUSED(args_buff);
  K3D_UNUSED(offset);
  K3D_UNUSED(draw_count);
  K3D_UNUSED(stride);
}

void OpenGLDevice::dispatch_compute(u32 x, u32 y, u32 z) {
  K3D_UNUSED(x);
  K3D_UNUSED(y);
  K3D_UNUSED(z);
}

} // namespace k3d::rhi
