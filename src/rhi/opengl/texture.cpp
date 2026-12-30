#include "./texture.hpp"

#include <algorithm>

#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif
#ifndef GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
#endif

namespace k3d::rhi {

GLTextureManager::GLTextureManager(const GLCapabilities& caps) :
    _caps(caps), _textures(), _samplers(), _scratch_buff() {}

GLTextureManager::~GLTextureManager() {
  for (auto& texture : _textures) {
    if (texture.id != 0) {
      glDeleteTextures(1, &texture.id);
      texture.id = 0;
    }
  }
  for (auto& sampler : _samplers) {
    if (sampler.id != 0) {
      glDeleteSamplers(1, &sampler.id);
      sampler.id = 0;
    }
  }
}

auto GLTexFormatInfo::parse(TextureFormat format) -> Option<GLTexFormatInfo> {
  switch (format) {
    case TextureFormat::R8: {
      Option<GLTexFormatInfo> info{in_place};
      info->internal_format = GL_R8;
      info->format = GL_RED;
      info->type = GL_UNSIGNED_BYTE;
      info->pixel_size = 1;
      return info;
    } break;
    case TextureFormat::RG8: {
      Option<GLTexFormatInfo> info{in_place};
      info->internal_format = GL_RG8;
      info->format = GL_RG;
      info->type = GL_UNSIGNED_BYTE;
      info->pixel_size = 2;
      return info;
    } break;
    case TextureFormat::RGBA8: {
      Option<GLTexFormatInfo> info{in_place};
      info->internal_format = GL_RGBA8;
      info->format = GL_RGBA;
      info->type = GL_UNSIGNED_BYTE;
      info->pixel_size = 4;
      return info;
    }
    case TextureFormat::RGBA8_sRGB: {
      Option<GLTexFormatInfo> info{in_place};
      info->internal_format = GL_SRGB8_ALPHA8;
      info->format = GL_RGBA;
      info->type = GL_UNSIGNED_BYTE;
      info->pixel_size = 4;
      info->srgb = true;
      return info;
    }
    case TextureFormat::R16F: {
      Option<GLTexFormatInfo> info{in_place};
      info->internal_format = GL_R16F;
      info->format = GL_RED;
      info->type = GL_HALF_FLOAT;
      info->pixel_size = 2;
      return info;
    } break;
    case TextureFormat::RG16F: {
      Option<GLTexFormatInfo> info{in_place};
      info->internal_format = GL_RG16F;
      info->format = GL_RG;
      info->type = GL_HALF_FLOAT;
      info->pixel_size = 4;
      return info;
    } break;
    case TextureFormat::RGBA16F: {
      Option<GLTexFormatInfo> info{in_place};
      info->internal_format = GL_RGBA16F;
      info->format = GL_RGBA;
      info->type = GL_HALF_FLOAT;
      info->pixel_size = 8;
      return info;
    } break;
    case TextureFormat::R32F: {
      Option<GLTexFormatInfo> info{in_place};
      info->internal_format = GL_R32F;
      info->format = GL_RED;
      info->type = GL_FLOAT;
      info->pixel_size = 4;
      return info;
    } break;
    case TextureFormat::RG32F: {
      Option<GLTexFormatInfo> info{in_place};
      info->internal_format = GL_RG32F;
      info->format = GL_RG;
      info->type = GL_FLOAT;
      info->pixel_size = 8;
      return info;
    } break;
    case TextureFormat::RGBA32F: {
      Option<GLTexFormatInfo> info{in_place};
      info->internal_format = GL_RGBA32F;
      info->format = GL_RGBA;
      info->type = GL_FLOAT;
      info->pixel_size = 16;
      return info;
    } break;
    case TextureFormat::D16: {
      Option<GLTexFormatInfo> info{in_place};
      info->internal_format = GL_DEPTH_COMPONENT16;
      info->format = GL_DEPTH_COMPONENT;
      info->type = GL_UNSIGNED_SHORT;
      info->pixel_size = 2;
      info->depth = true;
      return info;
    } break;
    case TextureFormat::D24S8: {
      Option<GLTexFormatInfo> info{in_place};
      info->internal_format = GL_DEPTH24_STENCIL8;
      info->format = GL_DEPTH_STENCIL;
      info->type = GL_UNSIGNED_INT_24_8;
      info->pixel_size = 4;
      info->depth = true;
      info->stencil = true;
      return info;
    } break;
    case TextureFormat::D32F: {
      Option<GLTexFormatInfo> info{in_place};
      info->internal_format = GL_DEPTH_COMPONENT32F;
      info->format = GL_DEPTH_COMPONENT;
      info->type = GL_FLOAT;
      info->pixel_size = 4;
      info->depth = true;
      return info;
    } break;
    case TextureFormat::BC7: {
      Option<GLTexFormatInfo> info{in_place};
      info->internal_format = GL_COMPRESSED_RGBA_BPTC_UNORM;
      info->block_width = 4;
      info->block_height = 4;
      info->block_size = 16;
      info->compressed = true;
      return info;
    } break;
    case TextureFormat::ETC_RGBA8: {
      Option<GLTexFormatInfo> info{in_place};
      info->internal_format = GL_COMPRESSED_RGBA8_ETC2_EAC;
      info->block_width = 4;
      info->block_height = 4;
      info->block_size = 16;
      info->compressed = true;
      return info;
    } break;
    case TextureFormat::ASTC_4x4:
      [[fallthrough]];
    case TextureFormat::ASTC_6x6:
      [[fallthrough]];
    case TextureFormat::ASTC_8x8:
      [[fallthrough]];
      // ASTC is not part of OpenGL 4.3 core
    default:
      return nullopt;
  }
  K3D_UNREACHABLE();
}

namespace {

GLenum texture_target(TextureType type, u32 sample_count) {
  switch (type) {
    case TextureType::Texture2D:
      return sample_count > 1 ? GL_TEXTURE_2D_MULTISAMPLE : GL_TEXTURE_2D;
    case TextureType::Cube:
      return GL_TEXTURE_CUBE_MAP;
    case TextureType::Texture3D:
      return GL_TEXTURE_3D;
    case TextureType::Texture2DArray:
      return sample_count > 1 ? GL_TEXTURE_2D_MULTISAMPLE_ARRAY : GL_TEXTURE_2D_ARRAY;
  }
  K3D_UNREACHABLE();
}

auto scoped_binding(GLenum target) {
  GLint prev = 0;
  switch (target) {
    case GL_TEXTURE_2D: {
      glGetIntegerv(GL_TEXTURE_BINDING_2D, &prev);
    } break;
    case GL_TEXTURE_CUBE_MAP: {
      glGetIntegerv(GL_TEXTURE_BINDING_CUBE_MAP, &prev);
    } break;
    case GL_TEXTURE_3D: {
      glGetIntegerv(GL_TEXTURE_BINDING_3D, &prev);
    } break;
    case GL_TEXTURE_2D_ARRAY: {
      glGetIntegerv(GL_TEXTURE_BINDING_2D_ARRAY, &prev);
    } break;
    case GL_TEXTURE_2D_MULTISAMPLE: {
      glGetIntegerv(GL_TEXTURE_BINDING_2D_MULTISAMPLE, &prev);
    } break;
    case GL_TEXTURE_2D_MULTISAMPLE_ARRAY: {
      glGetIntegerv(GL_TEXTURE_BINDING_2D_MULTISAMPLE_ARRAY, &prev);
    } break;
    default:
      K3D_UNREACHABLE();
      break;
  }
  return [=]() {
    glBindTexture(target, static_cast<GLuint>(prev));
  };
};

} // namespace

DeviceExpect<TextureHandle> GLTextureManager::create_texture(const TextureDesc& desc) {
  if (desc.width == 0 || desc.height == 0 || desc.mip_levels == 0 || desc.sample_count == 0) {
    return unexpected(DeviceError::InvalidArgs);
  }
  if (desc.width > static_cast<u32>(_caps->max_texture_size) ||
      desc.height > static_cast<u32>(_caps->max_texture_size)) {
    return unexpected(DeviceError::InvalidArgs);
  }
  if (desc.type == TextureType::Cube && desc.width != desc.height) {
    return unexpected(DeviceError::InvalidArgs);
  }
  if (desc.type == TextureType::Texture3D && desc.depth_or_layers == 0) {
    return unexpected(DeviceError::InvalidArgs);
  }
  if (desc.type == TextureType::Texture2DArray && desc.depth_or_layers == 0) {
    return unexpected(DeviceError::InvalidArgs);
  }
  if (desc.sample_count > 1) {
    if (desc.mip_levels > 1) {
      return unexpected(DeviceError::InvalidArgs);
    }
    if (desc.type == TextureType::Cube || desc.type == TextureType::Texture3D) {
      return unexpected(DeviceError::InvalidArgs);
    }
  }

  const auto format_info = GLTexFormatInfo::parse(desc.format);
  if (!format_info) {
    return unexpected(DeviceError::Unsupported);
  }
  const auto target = texture_target(desc.type, desc.sample_count);
  GLuint id = 0;
  glGenTextures(1, &id);
  if (id == 0) {
    return unexpected(DeviceError::OutOfMemory);
  }

  const DeferFn texture_binding = scoped_binding(target);
  glBindTexture(target, id);

  const u32 layers = [&]() -> u32 {
    if (desc.type == TextureType::Cube) {
      return 6;
    }
    if (desc.type == TextureType::Texture2D) {
      return 1;
    }
    return desc.depth_or_layers;
  }();

  if (desc.sample_count > 1) {
    if (target == GL_TEXTURE_2D_MULTISAMPLE) {
      glTexStorage2DMultisample(target, static_cast<GLsizei>(desc.sample_count),
                                format_info->internal_format, static_cast<GLsizei>(desc.width),
                                static_cast<GLsizei>(desc.height), GL_TRUE);
    } else {
      glTexStorage3DMultisample(target, static_cast<GLsizei>(desc.sample_count),
                                format_info->internal_format, static_cast<GLsizei>(desc.width),
                                static_cast<GLsizei>(desc.height), static_cast<GLsizei>(layers),
                                GL_TRUE);
    }
  } else if (target == GL_TEXTURE_2D || target == GL_TEXTURE_CUBE_MAP) {
    glTexStorage2D(target, static_cast<GLsizei>(desc.mip_levels), format_info->internal_format,
                   static_cast<GLsizei>(desc.width), static_cast<GLsizei>(desc.height));
  } else {
    glTexStorage3D(target, static_cast<GLsizei>(desc.mip_levels), format_info->internal_format,
                   static_cast<GLsizei>(desc.width), static_cast<GLsizei>(desc.height),
                   static_cast<GLsizei>(layers));
  }

  if (desc.sample_count == 1) {
    glTexParameteri(target, GL_TEXTURE_BASE_LEVEL, 0);
    glTexParameteri(target, GL_TEXTURE_MAX_LEVEL, static_cast<GLint>(desc.mip_levels) - 1);
  }

  const auto init_tex = [&](TextureResource& resource) {
    resource.id = id;
    resource.type = desc.type;
    resource.format = desc.format;
    resource.target = target;
    resource.width = desc.width;
    resource.height = desc.height;
    resource.depth_or_layers = layers;
    resource.mip_levels = desc.mip_levels;
    resource.sample_count = desc.sample_count;
    resource.usage = desc.usage;
  };

  const auto it = std::find_if(_textures.begin(), _textures.end(),
                               [](const TextureResource& tex) { return tex.id == 0; });
  if (it == _textures.end()) {
    const u32 idx = static_cast<u32>(_textures.size());
    auto& tex = _textures.emplace_back();
    init_tex(tex);
    return pack_handle<TextureHandle>(idx, tex.gen);
  } else {
    const u32 idx = static_cast<u32>(std::distance(_textures.begin(), it));
    init_tex(*it);
    return pack_handle<TextureHandle>(idx, ++it->gen);
  }
}

void GLTextureManager::destroy_texture(TextureHandle handle) noexcept {
  if (auto tex = find_texture(handle)) {
    k3d_assert(tex->id != 0);
    glDeleteTextures(1, &tex->id);
    tex->id = 0;
  }
}

namespace {

auto scoped_unpack() {
  GLint align = 4;
  GLint row_len = 0;
  GLint image_h = 0;
  GLint skip_px = 0;
  GLint skip_rows = 0;
  GLint skip_imgs = 0;

  glGetIntegerv(GL_UNPACK_ALIGNMENT, &align);
  glGetIntegerv(GL_UNPACK_ROW_LENGTH, &row_len);
  glGetIntegerv(GL_UNPACK_IMAGE_HEIGHT, &image_h);
  glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &skip_px);
  glGetIntegerv(GL_UNPACK_SKIP_ROWS, &skip_rows);
  glGetIntegerv(GL_UNPACK_SKIP_IMAGES, &skip_imgs);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
  glPixelStorei(GL_UNPACK_IMAGE_HEIGHT, 0);
  glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
  glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
  glPixelStorei(GL_UNPACK_SKIP_IMAGES, 0);
  return [=]() {
    glPixelStorei(GL_UNPACK_ALIGNMENT, align);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, row_len);
    glPixelStorei(GL_UNPACK_IMAGE_HEIGHT, image_h);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, skip_px);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, skip_rows);
    glPixelStorei(GL_UNPACK_SKIP_IMAGES, skip_imgs);
  };
}

} // namespace

DeviceExpect<void> GLTextureManager::update_texture(TextureHandle handle,
                                                    const TextureRegion& region, const void* data,
                                                    u32 row_pitch) {

  auto* texture = find_texture(handle);
  if (!texture) {
    return unexpected(DeviceError::InvalidArgs);
  }
  if (texture->sample_count > 1) {
    return unexpected(DeviceError::InvalidArgs);
  }
  if (!data || region.w == 0 || region.h == 0 || region.d == 0) {
    return unexpected(DeviceError::InvalidArgs);
  }
  if (region.x > texture->width || region.y > texture->height ||
      region.w > texture->width - region.x || region.h > texture->height - region.y) {
    return unexpected(DeviceError::InvalidArgs);
  }
  if (texture->type == TextureType::Cube) {
    if (region.d != 1 || region.z >= 6) {
      return unexpected(DeviceError::InvalidArgs);
    }
  } else if (texture->type == TextureType::Texture2D) {
    if (region.z != 0 || region.d != 1) {
      return unexpected(DeviceError::InvalidArgs);
    }
  } else {
    if (region.z >= texture->depth_or_layers || region.d > texture->depth_or_layers - region.z) {
      return unexpected(DeviceError::InvalidArgs);
    }
  }

  const auto format_info = GLTexFormatInfo::parse(texture->format);
  k3d_assert(format_info); // was parsed already on creation

  const u32 slices =
    texture->type == TextureType::Texture3D || texture->type == TextureType::Texture2DArray
      ? region.d
      : 1;

  u32 row_bytes = 0;
  u32 rows_per_slice = 0;
  if (format_info->compressed) {
    if (region.x % format_info->block_width != 0 || region.y % format_info->block_height != 0) {
      return unexpected(DeviceError::InvalidArgs);
    }
    const u32 blocks_x = (region.w + format_info->block_width - 1) / format_info->block_width;
    const u32 blocks_y = (region.h + format_info->block_height - 1) / format_info->block_height;
    row_bytes = blocks_x * format_info->block_size;
    rows_per_slice = blocks_y;
  } else {
    row_bytes = region.w * format_info->pixel_size;
    rows_per_slice = region.h;
  }
  if (row_bytes == 0) {
    return unexpected(DeviceError::InvalidArgs);
  }

  const u32 source_pitch = row_pitch == 0 ? row_bytes : row_pitch;
  if (source_pitch < row_bytes) {
    return unexpected(DeviceError::InvalidArgs);
  }

  const u64 slice_bytes = static_cast<u64>(row_bytes) * rows_per_slice;
  const u64 total_size = slice_bytes * slices;
  const auto upload_data = [&]() -> const void* {
    if (source_pitch == row_bytes) {
      return data;
    }

    _scratch_buff.clear();
    _scratch_buff.resize(static_cast<size_t>(total_size));
    const auto* source = static_cast<const u8*>(data);
    for (u32 slice = 0; slice < slices; ++slice) {
      for (u32 row = 0; row < rows_per_slice; ++row) {
        const u64 source_offset = (static_cast<u64>(slice) * rows_per_slice + row) * source_pitch;
        const u64 destination_offset =
          (static_cast<u64>(slice) * rows_per_slice + row) * row_bytes;
        std::memcpy(_scratch_buff.data() + destination_offset, source + source_offset, row_bytes);
      }
    }
    return _scratch_buff.data();
  }();

  const DeferFn texture_binding = scoped_binding(texture->target);
  glBindTexture(texture->target, texture->id);

  const DeferFn unpack = scoped_unpack();
  if (format_info->compressed) {
    const auto image_size = static_cast<GLsizei>(total_size);
    if (texture->type == TextureType::Texture2D) {
      glCompressedTexSubImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(region.x),
                                static_cast<GLint>(region.y), static_cast<GLsizei>(region.w),
                                static_cast<GLsizei>(region.h), format_info->internal_format,
                                image_size, upload_data);
    } else if (texture->type == TextureType::Cube) {
      glCompressedTexSubImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + static_cast<GLenum>(region.z), 0,
                                static_cast<GLint>(region.x), static_cast<GLint>(region.y),
                                static_cast<GLsizei>(region.w), static_cast<GLsizei>(region.h),
                                format_info->internal_format, image_size, upload_data);
    } else {
      glCompressedTexSubImage3D(texture->target, 0, static_cast<GLint>(region.x),
                                static_cast<GLint>(region.y), static_cast<GLint>(region.z),
                                static_cast<GLsizei>(region.w), static_cast<GLsizei>(region.h),
                                static_cast<GLsizei>(region.d), format_info->internal_format,
                                image_size, upload_data);
    }
  } else {
    if (texture->type == TextureType::Texture2D) {
      glTexSubImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(region.x), static_cast<GLint>(region.y),
                      static_cast<GLsizei>(region.w), static_cast<GLsizei>(region.h),
                      format_info->format, format_info->type, upload_data);
    } else if (texture->type == TextureType::Cube) {
      glTexSubImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + static_cast<GLenum>(region.z), 0,
                      static_cast<GLint>(region.x), static_cast<GLint>(region.y),
                      static_cast<GLsizei>(region.w), static_cast<GLsizei>(region.h),
                      format_info->format, format_info->type, upload_data);
    } else {
      glTexSubImage3D(texture->target, 0, static_cast<GLint>(region.x),
                      static_cast<GLint>(region.y), static_cast<GLint>(region.z),
                      static_cast<GLsizei>(region.w), static_cast<GLsizei>(region.h),
                      static_cast<GLsizei>(region.d), format_info->format, format_info->type,
                      upload_data);
    }
  }
  return {};
}

auto GLTextureManager::find_texture(TextureHandle handle) -> TextureResource* {
  k3d_assert(handle != TEXTURE_HANDLE_NONE);
  const auto [idx, gen] = unpack_handle(handle);
  if (idx >= _textures.size()) {
    return nullptr;
  }
  if (_textures[idx].gen != gen) {
    return nullptr;
  }
  if (_textures[idx].id == 0) {
    return nullptr;
  }
  return &_textures[idx];
}

DeviceExpect<SamplerHandle> GLTextureManager::create_sampler(const SamplerDesc& desc) {
  GLuint id = 0;
  glGenSamplers(1, &id);
  if (id == 0) {
    return unexpected(DeviceError::OutOfMemory);
  }

  const auto min_filter = [&]() -> GLint {
    if (desc.min_filter == SamplerFilter::Nearest) {
      if (desc.mip_filter == SamplerFilter::Nearest) {
        return GL_NEAREST_MIPMAP_NEAREST;
      } else {
        return GL_NEAREST_MIPMAP_LINEAR;
      }
    } else if (desc.mip_filter == SamplerFilter::Nearest) {
      return GL_LINEAR_MIPMAP_NEAREST;
    } else {
      return GL_LINEAR_MIPMAP_LINEAR;
    }
  }();
  const auto mag_filter = desc.mag_filter == SamplerFilter::Nearest ? GL_NEAREST : GL_LINEAR;
  glSamplerParameteri(id, GL_TEXTURE_MIN_FILTER, min_filter);
  glSamplerParameteri(id, GL_TEXTURE_MAG_FILTER, mag_filter);

  const auto wrap_mode = [](SamplerWrap wrap) -> GLint {
    switch (wrap) {
      case SamplerWrap::Repeat:
        return GL_REPEAT;
      case SamplerWrap::Clamp:
        return GL_CLAMP_TO_EDGE;
      case SamplerWrap::Mirror:
        return GL_MIRRORED_REPEAT;
    }
    return GL_REPEAT;
  };
  glSamplerParameteri(id, GL_TEXTURE_WRAP_S, wrap_mode(desc.address_u));
  glSamplerParameteri(id, GL_TEXTURE_WRAP_T, wrap_mode(desc.address_v));
  glSamplerParameteri(id, GL_TEXTURE_WRAP_R, wrap_mode(desc.address_w));

  if (_caps->has_anisotropy && desc.max_anisotropy > 1.f) {
    const f32 anisotropy = std::clamp(desc.max_anisotropy, 1.f, _caps->max_anisotropy);
    glSamplerParameterf(id, GL_TEXTURE_MAX_ANISOTROPY_EXT, anisotropy);
  }

  const auto it = std::find_if(_samplers.begin(), _samplers.end(),
                               [](const SamplerResource& sampler) { return sampler.id == 0; });
  if (it == _samplers.end()) {
    const u32 idx = static_cast<u32>(_samplers.size());
    auto& sampler = _samplers.emplace_back();
    sampler.id = id;
    return pack_handle<SamplerHandle>(idx, sampler.gen);
  } else {
    const u32 idx = static_cast<u32>(std::distance(_samplers.begin(), it));
    it->id = id;
    return pack_handle<SamplerHandle>(idx, ++it->gen);
  }
}

void GLTextureManager::destroy_sampler(SamplerHandle sampler) noexcept {
  if (auto samp = find_sampler(sampler)) {
    k3d_assert(samp->id != 0);
    glDeleteSamplers(1, &samp->id);
    samp->id = 0;
  }
}

auto GLTextureManager::find_sampler(SamplerHandle handle) -> SamplerResource* {
  k3d_assert(handle != SAMPLER_HANDLE_NONE);
  const auto [idx, gen] = unpack_handle(handle);
  if (idx >= _samplers.size()) {
    return nullptr;
  }
  if (_samplers[idx].gen != gen) {
    return nullptr;
  }
  if (_samplers[idx].id == 0) {
    return nullptr;
  }
  return &_samplers[idx];
}

} // namespace k3d::rhi
