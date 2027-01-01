#include "./context.hpp"
#include "../../internal.hpp"
#include "kappa3d/rhi/device.hpp"

namespace k3d::rhi {

VulkanContext::VulkanContext() {}

VulkanContext::~VulkanContext() {}

DeviceCaps VulkanContext::caps() const noexcept {
  return {};
}

RendererBackend VulkanContext::backend_type() const noexcept {
  return RendererBackend::Vulkan;
}

DeviceExpect<Buffer> VulkanContext::create_buffer(const BufferDesc& desc) {
  K3D_UNUSED(desc);
  return unexpected(DeviceError::Unsupported);
}

DeviceExpect<void> VulkanContext::update_buffer(Buffer buff, u64 offset, const void* data,
                                                size_t data_size) {
  K3D_UNUSED(buff);
  K3D_UNUSED(offset);
  K3D_UNUSED(data);
  K3D_UNUSED(data_size);
  return {};
}

void VulkanContext::destroy_buffer(Buffer buff) noexcept {
  K3D_UNUSED(buff);
}

DeviceExpect<Texture> VulkanContext::create_texture(const TextureDesc& desc) {
  K3D_UNUSED(desc);
  return unexpected(DeviceError::Unsupported);
}

DeviceExpect<void> VulkanContext::update_texture(Texture tex, const TextureRegion& region,
                                                 const void* data, u32 row_pitch) {
  K3D_UNUSED(tex);
  K3D_UNUSED(region);
  K3D_UNUSED(data);
  K3D_UNUSED(row_pitch);
  return {};
}

void VulkanContext::destroy_texture(Texture tex) noexcept {
  K3D_UNUSED(tex);
}

DeviceExpect<Sampler> VulkanContext::create_sampler(const SamplerDesc& desc) {
  K3D_UNUSED(desc);
  return unexpected(DeviceError::Unsupported);
}

void VulkanContext::destroy_sampler(Sampler sampler) noexcept {
  K3D_UNUSED(sampler);
}

DeviceExpect<BindGroup> VulkanContext::create_bind_group(const BindGroupDesc& desc) {
  K3D_UNUSED(desc);
  return unexpected(DeviceError::Unsupported);
}

void VulkanContext::destroy_bind_group(BindGroup bind) {
  K3D_UNUSED(bind);
}

DeviceExpect<BindGroupLayout>
VulkanContext::create_bind_group_layout(const BindGroupLayoutDesc& desc) {
  K3D_UNUSED(desc);
  return unexpected(DeviceError::Unsupported);
}

void VulkanContext::destroy_bind_group_layout(BindGroupLayout layout) noexcept {
  K3D_UNUSED(layout);
}

DeviceExpect<Shader> VulkanContext::create_shader(const ShaderDesc& desc) {
  K3D_UNUSED(desc);
  return unexpected(DeviceError::Unsupported);
}

void VulkanContext::destroy_shader(Shader shader) noexcept {
  K3D_UNUSED(shader);
}

DeviceExpect<GfxPipeline> VulkanContext::create_gfx_pipeline(const GfxPipelineDesc& desc) {
  K3D_UNUSED(desc);
  return unexpected(DeviceError::Unsupported);
}

void VulkanContext::destroy_gfx_pipeline(GfxPipeline gfx) noexcept {
  K3D_UNUSED(gfx);
}

DeviceExpect<ComputePipeline>
VulkanContext::create_compute_pipeline(const ComputePipelineDesc& desc) {
  K3D_UNUSED(desc);
  return unexpected(DeviceError::Unsupported);
}

void VulkanContext::destroy_compute_pipeline(ComputePipeline comp) noexcept {
  K3D_UNUSED(comp);
}

DeviceExpect<RenderTarget> VulkanContext::create_target(const RenderTargetDesc& desc) {
  K3D_UNUSED(desc);
  return unexpected(DeviceError::Unsupported);
}

void VulkanContext::destroy_target(RenderTarget target) noexcept {
  K3D_UNUSED(target);
}

IRenderDevice& VulkanContext::set_pipeline(GfxPipeline gfx) {
  K3D_UNUSED(gfx);
  return *this;
}

IRenderDevice& VulkanContext::set_compute_pipeline(ComputePipeline comp) {
  K3D_UNUSED(comp);
  return *this;
}

IRenderDevice& VulkanContext::set_bind_group(u32 slot, BindGroup group) {
  K3D_UNUSED(slot);
  K3D_UNUSED(group);
  return *this;
}

IRenderDevice& VulkanContext::set_vertex_buffer(u32 slot, Buffer buff, u64 offset) {
  K3D_UNUSED(slot);
  K3D_UNUSED(buff);
  K3D_UNUSED(offset);
  return *this;
}

IRenderDevice& VulkanContext::set_index_buffer(Option<Buffer> buff, IndexFormat format,
                                               u64 offset) {
  K3D_UNUSED(buff);
  K3D_UNUSED(format);
  K3D_UNUSED(offset);
  return *this;
}

IRenderDevice& VulkanContext::set_viewport(const Viewport& viewport) {
  K3D_UNUSED(viewport);
  return *this;
}

IRenderDevice& VulkanContext::set_scissor(const Scissor& scissor) {
  K3D_UNUSED(scissor);
  return *this;
}

IRenderDevice& VulkanContext::set_push_constants(const void* data, size_t size) {
  K3D_UNUSED(data);
  K3D_UNUSED(size);
  return *this;
}

DeviceExpect<void> VulkanContext::resize_swapchain(u32 w, u32 h) {
  K3D_UNUSED(w);
  K3D_UNUSED(h);
  return {};
}

DeviceExpect<void> VulkanContext::begin_frame() {
  return {};
}

DeviceExpect<void> VulkanContext::end_frame() {
  return {};
}

void VulkanContext::wait_idle() {}

RenderTarget VulkanContext::current_back_buffer() {
  return HandlePacker::pack<RHIResource::RenderTarget>(0, 0); // remove this later
}

DeviceExpect<void> VulkanContext::begin_render_pass(const RenderPassDesc& desc) {
  K3D_UNUSED(desc);
  return {};
}

void VulkanContext::end_render_pass() {}

void VulkanContext::draw(u32 vertex_count, u32 instance_count, u32 first_vertex,
                         u32 first_instance) {
  K3D_UNUSED(vertex_count);
  K3D_UNUSED(instance_count);
  K3D_UNUSED(first_vertex);
  K3D_UNUSED(first_instance);
}

void VulkanContext::draw_indexed(u32 index_count, u32 instance_count, u32 first_index,
                                 u32 base_vertex, u32 first_instance) {
  K3D_UNUSED(index_count);
  K3D_UNUSED(instance_count);
  K3D_UNUSED(first_index);
  K3D_UNUSED(base_vertex);
  K3D_UNUSED(first_instance);
}

void VulkanContext::draw_indirect(Buffer args_buff, u64 offset, u32 draw_count, u32 stride) {
  K3D_UNUSED(args_buff);
  K3D_UNUSED(offset);
  K3D_UNUSED(draw_count);
  K3D_UNUSED(stride);
}

void VulkanContext::dispatch_compute(u32 x, u32 y, u32 z) {
  K3D_UNUSED(x);
  K3D_UNUSED(y);
  K3D_UNUSED(z);
}

} // namespace k3d::rhi
