#include "./render_target.hpp"

#include "./texture.hpp"

#include <algorithm>

namespace k3d::rhi {

GLRenderTargetManager::GLRenderTargetManager(const GLCapabilities& caps,
                                             GLTextureManager& textures) :
    _caps(caps), _targets(), _textures(textures) {}

GLRenderTargetManager::~GLRenderTargetManager() {
  for (auto& target : _targets) {
    if (target.id != 0) {
      glDeleteFramebuffers(1, &target.id);
      target.id = 0;
    }
  }
}

auto GLRenderTargetManager::create_back_buffer(u32 width, u32 height) -> RenderTargetResource {
  // TODO: read this from the Display, somehow?
  RenderTargetResource target{};
  target.id = 0;
  target.color_formats.push_back(TextureFormat::RGBA8);
  target.depth_format = TextureFormat::D24S8;
  target.width = width;
  target.height = height;
  return target;
}

namespace {

using TextureResource = GLTextureManager::TextureResource;

struct TargetTextures {
  Vec<Ref<const TextureResource>> color_textures;
  NullRef<const TextureResource> depth_texture;
  u32 width;
  u32 height;
};

DeviceExpect<TargetTextures> parse_target(const RenderTargetDesc& desc,
                                          GLTextureManager& _textures) {
  Vec<Ref<const TextureResource>> color_textures;
  u32 target_width = 0;
  u32 target_height = 0;
  u32 target_samples = 0;

  for (const auto handle : desc.color_attachments) {
    const auto* texture = _textures.find_texture(handle);
    if (!texture) {
      return unexpected(DeviceError::InvalidArgs);
    }
    const auto info = GLTexFormatInfo::parse(texture->format);
    if (!info || info->depth || info->stencil || info->compressed) {
      return unexpected(DeviceError::InvalidArgs);
    }
    if (color_textures.empty()) {
      target_width = texture->width;
      target_height = texture->height;
      target_samples = texture->sample_count;
    } else if (texture->width != target_width || texture->height != target_height ||
               texture->sample_count != target_samples) {
      return unexpected(DeviceError::InvalidArgs);
    }
    color_textures.push_back(*texture);
  }

  const TextureResource* depth_texture = nullptr;
  if (desc.depth_attachment) {
    depth_texture = _textures.find_texture(*desc.depth_attachment);
    if (!depth_texture) {
      return unexpected(DeviceError::InvalidArgs);
    }
    const auto info = GLTexFormatInfo::parse(depth_texture->format);
    if (!info || !info->depth) {
      return unexpected(DeviceError::InvalidArgs);
    }
    if (color_textures.empty()) {
      target_width = depth_texture->width;
      target_height = depth_texture->height;
      target_samples = depth_texture->sample_count;
    } else if (depth_texture->width != target_width || depth_texture->height != target_height ||
               depth_texture->sample_count != target_samples) {
      return unexpected(DeviceError::InvalidArgs);
    }
  }

  if (color_textures.empty() && !depth_texture) {
    return unexpected(DeviceError::InvalidArgs);
  }

  return {in_place, std::move(color_textures), depth_texture, target_width, target_height};
}

} // namespace

DeviceExpect<RenderTargetHandle>
GLRenderTargetManager::create_target(const RenderTargetDesc& desc) {
  if (desc.color_attachments.size() > static_cast<size_t>(_caps->max_color_attachments)) {
    return unexpected(DeviceError::InvalidArgs);
  }

  auto target = parse_target(desc, _textures);
  if (!target) {
    return unexpected(target.error());
  }

  GLuint fbo = 0;
  glGenFramebuffers(1, &fbo);
  if (fbo == 0) {
    return unexpected(DeviceError::OutOfMemory);
  }

  GLint previous_fbo = 0;
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previous_fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);

  const auto attach_texture = [&](GLenum attachment, const TextureResource& texture) {
    if (texture.type == TextureType::Texture2D) {
      const GLenum target =
        texture.sample_count > 1 ? GL_TEXTURE_2D_MULTISAMPLE : GL_TEXTURE_2D;
      glFramebufferTexture2D(GL_FRAMEBUFFER, attachment, target, texture.id, 0);
    } else if (texture.type == TextureType::Cube) {
      glFramebufferTexture2D(GL_FRAMEBUFFER, attachment, GL_TEXTURE_CUBE_MAP_POSITIVE_X,
                             texture.id, 0);
    } else {
      glFramebufferTextureLayer(GL_FRAMEBUFFER, attachment, texture.id, 0, 0);
    }
  };

  for (size_t i = 0; i < target->color_textures.size(); ++i) {
    attach_texture(GL_COLOR_ATTACHMENT0 + static_cast<GLenum>(i), *target->color_textures[i]);
  }
  if (target->depth_texture) {
    const auto depth_info = GLTexFormatInfo::parse(target->depth_texture->format);
    const GLenum attachment =
      depth_info->stencil ? GL_DEPTH_STENCIL_ATTACHMENT : GL_DEPTH_ATTACHMENT;
    attach_texture(attachment, *target->depth_texture);
  }

  if (target->color_textures.empty()) {
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
  } else {
    _draw_buffer_cache.clear();
    _draw_buffer_cache.reserve(target->color_textures.size());
    for (size_t i = 0; i < target->color_textures.size(); ++i) {
      _draw_buffer_cache.push_back(GL_COLOR_ATTACHMENT0 + static_cast<GLenum>(i));
    }
    glDrawBuffers(static_cast<GLsizei>(_draw_buffer_cache.size()), _draw_buffer_cache.data());
  }

  const auto status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
  glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(previous_fbo));
  if (status != GL_FRAMEBUFFER_COMPLETE) {
    glDeleteFramebuffers(1, &fbo);
    return unexpected(DeviceError::InvalidArgs);
  }

  const auto init_target = [&](RenderTargetResource& resource) {
    resource.id = fbo;
    resource.color_formats.reserve(target->color_textures.size());
    for (const auto& tex : target->color_textures) {
      resource.color_formats.push_back(tex->format);
    }
    if (target->depth_texture) {
      resource.depth_format = target->depth_texture->format;
    }
    resource.width = target->width;
    resource.height = target->height;
  };

  const auto it = std::find_if(_targets.begin(), _targets.end(),
                               [](const auto& target) { return target.id == 0; });
  if (it == _targets.end()) {
    const u32 idx = static_cast<u32>(_targets.size());
    auto& target = _targets.emplace_back();
    init_target(target);
    return pack_handle<RenderTargetHandle>(idx, target.gen);
  } else {
    const u32 idx = static_cast<u32>(std::distance(_targets.begin(), it));
    init_target(*it);
    ++it->gen;
    return pack_handle<RenderTargetHandle>(idx, it->gen);
  }
}

void GLRenderTargetManager::destroy_target(RenderTargetHandle target) noexcept {
  if (auto* res = find_target(target)) {
    k3d_assert(res->id != 0);
    glDeleteFramebuffers(1, &res->id);
    res->id = 0;
  }
}

auto GLRenderTargetManager::find_target(RenderTargetHandle handle) noexcept
  -> RenderTargetResource* {
  k3d_assert(handle != RENDER_TARGET_HANDLE_NONE);
  const auto [idx, gen] = unpack_handle(handle);
  if (idx >= _targets.size()) {
    return nullptr;
  }
  auto& target = _targets[idx];
  if (target.id == 0 || target.gen != gen) {
    return nullptr;
  }
  return &target;
}

} // namespace k3d::rhi
