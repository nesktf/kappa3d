#include <kappa3d/kappa3d.hpp>

#include <ranmath/ran.hpp>

#include "rika_texture.h"

#include <chrono>
#include <cstddef>
#include <cstring>
#include <vector>

using namespace k3d::numdefs;

namespace {

using clock = std::chrono::steady_clock;

struct Vertex {
  f32 position[3];
  f32 uv[2];
};

static_assert(sizeof(Vertex) == 20);

constexpr Vertex cube_vertices[] = {
  // +Z
  {{-0.5f, -0.5f, 0.5f}, {0.f, 0.f}},
  {{0.5f, -0.5f, 0.5f}, {1.f, 0.f}},
  {{0.5f, 0.5f, 0.5f}, {1.f, 1.f}},
  {{-0.5f, 0.5f, 0.5f}, {0.f, 1.f}},
  // -Z
  {{0.5f, -0.5f, -0.5f}, {0.f, 0.f}},
  {{-0.5f, -0.5f, -0.5f}, {1.f, 0.f}},
  {{-0.5f, 0.5f, -0.5f}, {1.f, 1.f}},
  {{0.5f, 0.5f, -0.5f}, {0.f, 1.f}},
  // +X
  {{0.5f, -0.5f, 0.5f}, {0.f, 0.f}},
  {{0.5f, -0.5f, -0.5f}, {1.f, 0.f}},
  {{0.5f, 0.5f, -0.5f}, {1.f, 1.f}},
  {{0.5f, 0.5f, 0.5f}, {0.f, 1.f}},
  // -X
  {{-0.5f, -0.5f, -0.5f}, {0.f, 0.f}},
  {{-0.5f, -0.5f, 0.5f}, {1.f, 0.f}},
  {{-0.5f, 0.5f, 0.5f}, {1.f, 1.f}},
  {{-0.5f, 0.5f, -0.5f}, {0.f, 1.f}},
  // +Y
  {{-0.5f, 0.5f, 0.5f}, {0.f, 0.f}},
  {{0.5f, 0.5f, 0.5f}, {1.f, 0.f}},
  {{0.5f, 0.5f, -0.5f}, {1.f, 1.f}},
  {{-0.5f, 0.5f, -0.5f}, {0.f, 1.f}},
  // -Y
  {{-0.5f, -0.5f, -0.5f}, {0.f, 0.f}},
  {{0.5f, -0.5f, -0.5f}, {1.f, 0.f}},
  {{0.5f, -0.5f, 0.5f}, {1.f, 1.f}},
  {{-0.5f, -0.5f, 0.5f}, {0.f, 1.f}},
};

constexpr u16 cube_indices[] = {
  0,  1,  2,  2,  3,  0,  4,  5,  6,  6,  7,  4,  8,  9,  10, 10, 11, 8,
  12, 13, 14, 14, 15, 12, 16, 17, 18, 18, 19, 16, 20, 21, 22, 22, 23, 20,
};

constexpr u32 cube_index_count = sizeof(cube_indices) / sizeof(cube_indices[0]);

const char* vertex_shader_src = R"(
#version 430 core
layout(location = 0) in vec3 a_position;
layout(location = 1) in vec2 a_uv;

layout(std140, binding = 0) uniform Camera {
  mat4 u_mvp;
};

layout(location = 0) out vec2 v_uv;

void main() {
  v_uv = a_uv;
  gl_Position = u_mvp * vec4(a_position, 1.0);
}
)";

const char* fragment_shader_src = R"(
#version 430 core
layout(binding = 1) uniform sampler2D u_texture;
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 o_color;

void main() {
  o_color = vec4(texture(u_texture, v_uv).rgb, 1.0);
}
)";

auto create_shader(k3d::IRenderDevice& device, k3d::ShaderStage stage, const char* source)
  -> k3d::DeviceExpect<k3d::ShaderHandle> {
  return device.create_shader({
    .stage = stage,
    .bytecode = std::span<const u8>(reinterpret_cast<const u8*>(source), std::strlen(source)),
    .entrypoint = "main",
  });
}

std::vector<u8> make_texture_rgba() {
  const auto* src = rika_texture_pixels();
  const u32 width = rika_texture_width();
  const u32 height = rika_texture_height();

  std::vector<u8> pixels(static_cast<size_t>(width) * height * 4);
  for (u32 y = 0; y < height; ++y) {
    const u8* src_row = src + static_cast<size_t>(height - 1 - y) * width * 3;
    auto* dst_row = pixels.data() + static_cast<size_t>(y) * width * 4;
    for (u32 x = 0; x < width; ++x) {
      dst_row[x * 4 + 0] = src_row[x * 3 + 0];
      dst_row[x * 4 + 1] = src_row[x * 3 + 1];
      dst_row[x * 4 + 2] = src_row[x * 3 + 2];
      dst_row[x * 4 + 3] = 255;
    }
  }
  return pixels;
}

ran::Mat4f32 calc_transform(f32 time, f32 width, f32 height) {
  const auto model = ran::rotate(ran::Mat4f32::identity(), time, ran::Vec3f32(0.4f, 1.0f, 0.2f));
  const auto view = ran::lookat_rh(ran::Vec3f32(0.f, 0.f, 3.f), ran::Vec3f32(0.f, 0.f, 0.f),
                                   ran::Vec3f32(0.f, 1.f, 0.f));
  const auto projection = ran::perspective(ran::rad(60.f), width / height, 0.1f, 100.f);
  return projection * view * model;
}

int run_example(k3d::FileLogger& logger) {
  auto display = k3d::Display::create("kappa3d - rhi device", 1280, 720, false,
                                      k3d::RendererBackend::OpenGL4, nullptr, &logger);
  if (!display) {
    return 1;
  }
  display->set_swap_interval(1);

  auto [width, height] = display->fb_size();
  const auto device_exp = k3d::IRenderDevice::create_device({
    .backend = k3d::RendererBackend::OpenGL4,
    .window = nullptr,
    .width = width,
    .height = height,
    .logger = &logger,
  });
  if (!device_exp) {
    return 1;
  }
  const auto& device = *device_exp;

  const auto vertex_shader = create_shader(*device, k3d::ShaderStage::Vertex, vertex_shader_src);
  const auto fragment_shader =
    create_shader(*device, k3d::ShaderStage::Fragment, fragment_shader_src);
  if (!vertex_shader || !fragment_shader) {
    return 1;
  }

  const auto vertex_buffer = device->create_buffer({
    .size = sizeof(cube_vertices),
    .usage = k3d::BUFFER_USAGE_VERTEX,
    .initial_data = cube_vertices,
  });
  if (!vertex_buffer) {
    return 1;
  }

  const auto index_buffer = device->create_buffer({
    .size = sizeof(cube_indices),
    .usage = k3d::BUFFER_USAGE_INDEX,
    .initial_data = cube_indices,
  });
  if (!index_buffer) {
    return 1;
  }

  const auto texture_width = rika_texture_width();
  const auto texture_height = rika_texture_height();
  const auto texture_pixels = make_texture_rgba();
  const auto texture = device->create_texture({
    .type = k3d::TextureType::Texture2D,
    .width = texture_width,
    .height = texture_height,
    .usage = k3d::TEXTURE_USAGE_SAMPLED | k3d::TEXTURE_USAGE_TRANSFER_DST,
    .format = k3d::TextureFormat::RGBA8,
  });
  if (!texture) {
    return 1;
  }

  const k3d::TextureRegion texture_region{
    .w = texture_width,
    .h = texture_height,
  };
  if (!device->update_texture(*texture, texture_region, texture_pixels.data(), 0)) {
    return 1;
  }

  const auto sampler = device->create_sampler({
    .min_filter = k3d::SamplerFilter::Linear,
    .mag_filter = k3d::SamplerFilter::Linear,
    .mip_filter = k3d::SamplerFilter::Linear,
    .address_u = k3d::SamplerWrap::Clamp,
    .address_v = k3d::SamplerWrap::Clamp,
    .address_w = k3d::SamplerWrap::Clamp,
  });
  if (!sampler) {
    return 1;
  }

  static constexpr auto identity = ran::Mat4f32::identity();
  auto uniform_buffer = device->create_buffer({
    .size = sizeof(ran::Mat4f32),
    .usage = k3d::BUFFER_USAGE_UNIFORM,
    .initial_data = &identity,
  });
  if (!uniform_buffer) {
    return 1;
  }

  static constexpr k3d::BindGroupLayout layout_entries[] = {
    {0, k3d::BindGroupKind::UniformBuffer, k3d::SHADER_STAGE_VERTEX},
    {1, k3d::BindGroupKind::SampledTexture, k3d::SHADER_STAGE_FRAGMENT},
    {2, k3d::BindGroupKind::Sampler, k3d::SHADER_STAGE_FRAGMENT},
  };
  const auto layout = device->create_bind_group_layout({
    .entries = layout_entries,
  });
  if (!layout) {
    return 1;
  }
  const k3d::BindGroup bind_group_entries[] = {
    {0, *uniform_buffer, 0, 0},
    {1, *texture, 0, 0},
    {2, *sampler, 0, 0},
  };
  const auto bind_group = device->create_bind_group({
    .layout = *layout,
    .entries = bind_group_entries,
  });
  if (!bind_group) {
    return 1;
  }

  static constexpr k3d::VertexAttrib attributes[] = {
    {0, k3d::VertexFormat::F32x3, static_cast<u32>(offsetof(Vertex, position))},
    {1, k3d::VertexFormat::F32x2, static_cast<u32>(offsetof(Vertex, uv))},
  };
  static constexpr k3d::TextureFormat color_formats[] = {k3d::TextureFormat::RGBA8};
  const k3d::BindGroupLayoutHandle layouts[] = {*layout};
  const auto pipeline = device->create_gfx_pipeline({
    .shaders =
      {
        .vertex = *vertex_shader,
        .fragment = *fragment_shader,
      },
    .vertex_layout =
      {
        .stride = sizeof(Vertex),
        .attributes = attributes,
      },
    .color_formats = color_formats,
    .bind_group_layouts = layouts,
    .topology = k3d::PrimitiveTopology::TriangleList,
    .cull_mode = k3d::CullMode::Back,
    .blend = k3d::BlendMode::None,
    .depth_test =
      k3d::DepthOpts{
        .depth_compare = k3d::CompareOp::Less,
        .depth_format = k3d::TextureFormat::D24S8,
        .depth_write = true,
      },
  });
  if (!pipeline) {
    return 1;
  }

  const auto start = clock::now();
  while (!display->should_close()) {
    display->poll_events();

    const auto [fb_w, fb_h] = display->fb_size();
    if (fb_w == 0 || fb_h == 0) {
      continue;
    }
    if (fb_w != width || fb_h != height) {
      width = fb_w;
      height = fb_h;
      if (!device->resize_swapchain(width, height)) {
        return 1;
      }
    }

    const f32 time = std::chrono::duration<f32>(clock::now() - start).count();
    const auto mvp = calc_transform(time, static_cast<f32>(width), static_cast<f32>(height));
    if (!device->update_buffer(*uniform_buffer, 0, &mvp, sizeof(mvp))) {
      return 1;
    }

    if (!device->begin_frame()) {
      return 1;
    }

    if (!device->begin_render_pass({
          .target = device->current_back_buffer(),
          .clear_color = k3d::ClearColor{0.05f, 0.05f, 0.08f, 1.f},
          .depth = 1.f,
        })) {
      return 1;
    }

    device->set_viewport({0.f, 0.f, static_cast<f32>(width), static_cast<f32>(height), 0.f, 1.f})
      .set_scissor({0.f, 0.f, static_cast<f32>(width), static_cast<f32>(height)})
      .set_pipeline(*pipeline)
      .set_bind_group(0, *bind_group)
      .set_vertex_buffer(0, *vertex_buffer, 0)
      .set_index_buffer(*index_buffer, k3d::IndexFormat::U16, 0)
      .draw_indexed(cube_index_count, 1, 0, 0, 0);

    device->end_render_pass();
    if (!device->end_frame()) {
      return 1;
    }
    display->swap_buffers();
  }
  device->wait_idle();

  return 0;
}

} // namespace

int main() {
  k3d::FileLogger logger;
  logger.set_level(k3d::LogLevel::Info);
  if (!k3d::Display::init_library(&logger)) {
    return 1;
  }
  const k3d::DeferFn lib_def = k3d::Display::destroy_library;
  return run_example(logger);
}
