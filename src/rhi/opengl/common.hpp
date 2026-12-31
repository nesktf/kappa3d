#pragma once

#include "../../internal.hpp"
#include <kappa3d/rhi/device.hpp>

#include <glad/glad.h>

#include <string>
#include <unordered_set>

namespace k3d::rhi {

using PFN_glSpecializeShader = void(APIENTRY*)(GLuint shader, const GLchar* entry_point,
                                               GLuint specialization_count,
                                               const GLuint* constant_indices,
                                               const GLuint* constant_values);

struct GLCapabilities {
  std::unordered_set<std::string> extensions;
  PFN_glSpecializeShader spirv_loader = nullptr;
  GLint max_texture_size = 0;
  GLint max_vertex_attribs = 0;
  GLint max_vertex_bindings = 0;
  GLint max_uniform_buffer_bindings = 0;
  GLint max_storage_buffer_bindings = 0;
  GLint max_texture_units = 0;
  GLint max_image_units = 0;
  GLint uniform_buffer_alignment = 1;
  GLint storage_buffer_alignment = 1;
  GLint max_color_attachments = 0;
  f32 max_anisotropy = 1.f;
  bool has_anisotropy = false;
  bool debug_callback_installed = false;
};

struct GLTexFormatInfo {
  static Option<GLTexFormatInfo> parse(TextureFormat format);

  GLenum internal_format = 0;
  GLenum format = 0;
  GLenum type = 0;
  u32 pixel_size = 0;
  u32 block_width = 1;
  u32 block_height = 1;
  u32 block_size = 0;
  bool compressed = false;
  bool depth = false;
  bool stencil = false;
  bool srgb = false;
};

} // namespace k3d::rhi
