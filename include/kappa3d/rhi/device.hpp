#pragma once

#include <kappa3d/core.hpp>
#include <kappa3d/util/expected.hpp>
#include <kappa3d/util/optional.hpp>

#include <span>
#include <string_view>
#include <variant>

namespace k3d {

class ILogger;

} // namespace k3d

namespace k3d::rhi {

// NOTE:
// These handles CANNOT be null, if you need nullable handles use the OptionInt typedefs.
// Returned handles are never NONE, and handles are internally asserted != NONE before usage.

K3D_ENUM_HANDLE(TextureHandle, TEXTURE_HANDLE_NONE, u64, 0);
using OptionTextureHandle = OptionInt<TextureHandle, TEXTURE_HANDLE_NONE>;

K3D_ENUM_HANDLE(SamplerHandle, SAMPLER_HANDLE_NONE, u64, 0);
using OptionSamplerHandle = OptionInt<SamplerHandle, SAMPLER_HANDLE_NONE>;

K3D_ENUM_HANDLE(BufferHandle, BUFFER_HANDLE_NONE, u64, 0);
using OptionBufferHandle = OptionInt<BufferHandle, BUFFER_HANDLE_NONE>;

K3D_ENUM_HANDLE(ShaderHandle, SHADER_HANDLE_NONE, u64, 0);
using OptionShaderHandle = OptionInt<ShaderHandle, SHADER_HANDLE_NONE>;

K3D_ENUM_HANDLE(BindGroupHandle, BIND_GROUP_HANDLE_NONE, u64, 0);
using OptionBindGroupHandle = OptionInt<BindGroupHandle, BIND_GROUP_HANDLE_NONE>;

K3D_ENUM_HANDLE(BindGroupLayoutHandle, BIND_GROUP_LAYOUT_HANDLE_NONE, u64, 0);
using OptionBindGroupLayoutHandle =
  OptionInt<BindGroupLayoutHandle, BIND_GROUP_LAYOUT_HANDLE_NONE>;

K3D_ENUM_HANDLE(RenderTargetHandle, RENDER_TARGET_HANDLE_NONE, u64, 0);
using OptionRenderTargetHandle = OptionInt<RenderTargetHandle, RENDER_TARGET_HANDLE_NONE>;

K3D_ENUM_HANDLE(GfxPipelineHandle, GFX_PIPELINE_HANDLE_NONE, u64, 0);
using OptionGfxPipelineHandle = OptionInt<GfxPipelineHandle, GFX_PIPELINE_HANDLE_NONE>;

K3D_ENUM_HANDLE(ComputePipelineHandle, COMPUTE_PIPELINE_HANDLE_NONE, u64, 0);
using OptionComputePipelineHandle = OptionInt<ComputePipelineHandle, COMPUTE_PIPELINE_HANDLE_NONE>;

template<typename H>
H pack_handle(u32 index, u32 gen) {
  return static_cast<H>(static_cast<u64>(index) << 32 | static_cast<u64>(gen));
}

template<typename H>
std::pair<u32, u32> unpack_handle(H handle) {
  return {static_cast<u32>((handle & 0xFFFFFFFF00000000) >> 32), static_cast<u32>(handle)};
}

enum class TextureType : u8 {
  Texture2D = 0,
  Cube,
  Texture3D,
  Texture2DArray,
};

enum class TextureFormat : u16 {
  R8 = 0,
  RG8,
  RGBA8,
  RGBA8_sRGB,
  R16F,
  RG16F,
  RGBA16F,
  R32F,
  RG32F,
  RGBA32F,
  D16,
  D24S8,
  D32F,
  BC7,
  ETC_RGBA8,
  ASTC_4x4,
  ASTC_6x6,
  ASTC_8x8,
};

enum TextureUsageFlags : u32 {
  TEXTURE_USAGE_NONE = 0,
  TEXTURE_USAGE_SAMPLED = 1 << 0,
  TEXTURE_USAGE_RENDER_TARGET = 1 << 1,
  TEXTURE_USAGE_DEPTH_STENCIL = 1 << 2,
  TEXTURE_USAGE_STORAGE = 1 << 3,
  TEXTURE_USAGE_TRANSFER_DST = 1 << 4,
  TEXTURE_USAGE_TRANSFER_SRC = 1 << 5,
};

struct TextureDesc {
  TextureType type;
  u32 width;
  u32 height;
  BitFlags<TextureUsageFlags> usage;
  TextureFormat format = TextureFormat::RGBA8;
  u32 depth_or_layers = 1;
  u32 mip_levels = 1;
  u32 sample_count = 1;
};

enum class SamplerFilter : u8 {
  Nearest = 0,
  Linear,
};

enum class SamplerWrap : u8 {
  Repeat = 0,
  Clamp,
  Mirror,
};

struct SamplerDesc {
  SamplerFilter min_filter;
  SamplerFilter mag_filter;
  SamplerFilter mip_filter;
  SamplerWrap address_u;
  SamplerWrap address_v;
  SamplerWrap address_w;
  f32 max_anisotropy = 1.f;
};

enum BufferUsageFlags : u32 {
  BUFFER_USAGE_NONE = 0,
  BUFFER_USAGE_VERTEX = 1 << 0,
  BUFFER_USAGE_INDEX = 1 << 1,
  BUFFER_USAGE_UNIFORM = 1 << 2,
  BUFFER_USAGE_STORAGE = 1 << 3,
  BUFFER_USAGE_INDIRECT = 1 << 4,
  BUFFER_USAGE_TRANSFER_DST = 1 << 5,
  BUFFER_USAGE_TRANSFER_SRC = 1 << 6,
};

struct BufferDesc {
  u64 size;
  BitFlags<BufferUsageFlags> usage;
  const void* initial_data = nullptr;
};

enum class ShaderStage : u8 {
  Vertex = 0,
  Fragment,
  Geometry,
  TessEval,
  TessCtrl,
  Compute,
};

struct ShaderDesc {
  ShaderStage stage;
  std::span<const u8> bytecode;
  std::string_view entrypoint;
};

enum class VertexFormat : u8 {
  F32 = 0,
  F32x2,
  F32x3,
  F32x4,
  U8x4_Normalized,
};

struct VertexAttrib {
  u32 location;
  VertexFormat format;
  u32 offset;
};

struct VertexLayout {
  u32 stride;
  std::span<const VertexAttrib> attributes;
};

enum class BindGroupKind : u8 {
  UniformBuffer = 0,
  StorageBuffer,
  SampledTexture,
  Sampler,
  StorageTexture,
};

enum ShaderStageFlags : u8 {
  SHADER_STAGE_NONE = 0,
  SHADER_STAGE_VERTEX = 1 << 0,
  SHADER_STAGE_FRAGMENT = 1 << 1,
  SHADER_STAGE_GEOMETRY = 1 << 2,
  SHADER_STAGE_TESS_EVAL = 1 << 3,
  SHADER_STAGE_TESS_CTRL = 1 << 4,
  SHADER_STAGE_COMPUTE = 1 << 5,
};

struct BindGroupLayout {
  u32 binding;
  BindGroupKind kind;
  BitFlags<ShaderStageFlags> visibility;
};

struct BindGroupLayoutDesc {
  std::span<const BindGroupLayout> entries;
};

using BindVariant = std::variant<BufferHandle, TextureHandle, SamplerHandle>;

struct BindGroup {
  u32 binding;
  BindVariant handle;
  u64 offset = 0; // for buffers
  u64 range = 0;  // for buffers
};

struct BindGroupDesc {
  BindGroupLayoutHandle layout;
  std::span<const BindGroup> entries;
};

enum class PrimitiveTopology : u8 {
  TriangleList = 0,
  TriangleStrip,
  LineList,
  PointList,
};

enum class CullMode : u8 {
  None = 0,
  Back,
  Front,
};

enum class CompareOp : u8 {
  Never = 0,
  Less,
  Equal,
  LessEqual,
  Greater,
  GreaterEqual,
  Always,
};

enum class BlendMode : u8 {
  None = 0,
  AlphaBlend,
  Additive,
  Premultiplied,
};

enum class IndexFormat : u8 {
  U16 = 0,
  U32,
};

struct GfxShaders {
  ShaderHandle vertex;
  ShaderHandle fragment;
  OptionShaderHandle geometry{};
  OptionShaderHandle tess_eval{};
  OptionShaderHandle tess_ctrl{};
};

struct DepthOpts {
  CompareOp depth_compare;
  TextureFormat depth_format = TextureFormat::D24S8;
  bool depth_write = true;
};

struct GfxPipelineDesc {
  GfxShaders shaders;
  VertexLayout vertex_layout;
  std::span<const TextureFormat> color_formats; // has to match the render target
  std::span<const BindGroupLayoutHandle> bind_group_layouts;
  PrimitiveTopology topology = PrimitiveTopology::TriangleList;
  CullMode cull_mode = CullMode::None;
  BlendMode blend = BlendMode::None;
  Option<DepthOpts> depth_test{};
};

struct ComputePipelineDesc {
  ShaderHandle compute_shader;
  std::span<const BindGroupLayoutHandle> bind_group_layouts;
};

struct RenderTargetDesc {
  std::span<const TextureHandle> color_attachments;
  OptionTextureHandle depth_attachment;
};

struct ClearColor {
  f32 r = 0.f;
  f32 g = 0.f;
  f32 b = 0.f;
  f32 a = 1.f;
};

struct RenderPassDesc {
  RenderTargetHandle target;
  Option<ClearColor> clear_color{};
  Option<f32> depth{};
  Option<u8> stencil{};
};

struct Viewport {
  f32 x = 0.f, y = 0.f;
  f32 w = 1.f, h = 1.f;
  f32 min_depth = 0.f;
  f32 max_depth = 1.f;
};

struct Scissor {
  f32 x = 0.f, y = 0.f;
  f32 w = 1.f, h = 1.f;
};

struct TextureRegion {
  u32 x = 0, y = 0, z = 0;
  u32 w = 1, h = 1, d = 1;
};

struct DeviceCaps {
  u64 uniform_buffer_alignment;
  u32 max_color_attachments;
  u32 max_bind_groups;
  TextureFormat preferred_swapchain_format;
  bool supports_compute;
  bool supports_push_constants;
  bool supports_indirect_draw;
  bool supports_storage_buffers;
  bool clip_space_y_down;
};

struct DeviceDesc {
  RendererBackend backend;
  void* window;
  u32 width = 1280;
  u32 height = 720;
  bool vsync = true;
  bool enable_validation_layers = true;
  NullRef<ILogger> logger = nullptr;
};

enum class DeviceError {
  Unsupported,
  OutOfMemory,
  InvalidArgs,
};

template<typename T>
using DeviceExpect = Expected<T, DeviceError>;

class IRenderDevice {
public:
  static DeviceExpect<Unq<IRenderDevice>> create_device(const DeviceDesc& desc);

public:
  virtual ~IRenderDevice() = default;
  virtual DeviceCaps caps() const noexcept = 0;
  virtual RendererBackend backend_type() const noexcept = 0;

public:
  virtual DeviceExpect<BufferHandle> create_buffer(const BufferDesc& desc) = 0;
  virtual DeviceExpect<void> update_buffer(BufferHandle buff, u64 offset, const void* data,
                                           size_t data_size) = 0;
  virtual void destroy_buffer(BufferHandle buff) noexcept = 0;

public:
  virtual DeviceExpect<TextureHandle> create_texture(const TextureDesc& desc) = 0;
  virtual DeviceExpect<void> update_texture(TextureHandle tex, const TextureRegion& region,
                                            const void* data, u32 row_pitch) = 0;
  virtual void destroy_texture(TextureHandle tex) noexcept = 0;

public:
  virtual DeviceExpect<SamplerHandle> create_sampler(const SamplerDesc& desc) = 0;
  virtual void destroy_sampler(SamplerHandle sampler) noexcept = 0;

public:
  virtual DeviceExpect<BindGroupHandle> create_bind_group(const BindGroupDesc& desc) = 0;
  virtual void destroy_bind_group(BindGroupHandle bind) = 0;
  virtual DeviceExpect<BindGroupLayoutHandle>
  create_bind_group_layout(const BindGroupLayoutDesc& desc) = 0;
  virtual void destroy_bind_group_layout(BindGroupLayoutHandle layout) noexcept = 0;

public:
  virtual DeviceExpect<ShaderHandle> create_shader(const ShaderDesc& desc) = 0;
  virtual void destroy_shader(ShaderHandle shader) noexcept = 0;
  virtual DeviceExpect<GfxPipelineHandle> create_gfx_pipeline(const GfxPipelineDesc& desc) = 0;
  virtual void destroy_gfx_pipeline(GfxPipelineHandle gfx) noexcept = 0;
  virtual DeviceExpect<ComputePipelineHandle>
  create_compute_pipeline(const ComputePipelineDesc& desc) = 0;
  virtual void destroy_compute_pipeline(ComputePipelineHandle comp) noexcept = 0;

public:
  virtual DeviceExpect<RenderTargetHandle> create_target(const RenderTargetDesc& desc) = 0;
  virtual void destroy_target(RenderTargetHandle target) noexcept = 0;

public:
  virtual IRenderDevice& set_pipeline(GfxPipelineHandle gfx) = 0;
  virtual IRenderDevice& set_compute_pipeline(ComputePipelineHandle comp) = 0;
  virtual IRenderDevice& set_bind_group(u32 slot, BindGroupHandle group) = 0;
  virtual IRenderDevice& set_vertex_buffer(u32 slot, BufferHandle buff, u64 offset) = 0;
  virtual IRenderDevice& set_index_buffer(OptionBufferHandle buff, IndexFormat format,
                                          u64 offset) = 0;
  virtual IRenderDevice& set_viewport(const Viewport& viewport) = 0;
  virtual IRenderDevice& set_scissor(const Scissor& scissor) = 0;
  virtual IRenderDevice& set_push_constants(const void* data, size_t size) = 0;

public:
  virtual DeviceExpect<void> resize_swapchain(u32 w, u32 h) = 0;
  virtual DeviceExpect<void> begin_frame() = 0;
  virtual DeviceExpect<void> end_frame() = 0;
  virtual void wait_idle() = 0;
  virtual RenderTargetHandle current_back_buffer() = 0;
  virtual DeviceExpect<void> begin_render_pass(const RenderPassDesc& desc) = 0;
  virtual void end_render_pass() = 0;
  virtual void draw(u32 vertex_count, u32 instance_count, u32 first_vertex,
                    u32 first_instance) = 0;
  virtual void draw_indexed(u32 index_count, u32 instance_count, u32 first_index, u32 base_vertex,
                            u32 first_instance) = 0;
  virtual void draw_indirect(BufferHandle arg_buff, u64 offset, u32 draw_count, u32 stride) = 0;
  virtual void dispatch_compute(u32 x, u32 y, u32 z) = 0;
};

} // namespace k3d::rhi
