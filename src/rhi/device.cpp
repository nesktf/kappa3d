#include <kappa3d/rhi/device.hpp>
#include <kappa3d/util/logger.hpp>

#if defined(KAPPA3D_ENABLE_GL)
#include "./opengl/context.hpp"
#endif

namespace k3d::rhi {

DeviceExpect<Unq<IRenderDevice>> IRenderDevice::create_device(const DeviceDesc& desc) {
  auto logger = desc.logger;
  switch (desc.backend) {
    case RendererBackend::OpenGL4: {
#if defined(KAPPA3D_ENABLE_GL)
      auto context = OpenGLContext::create(desc);
      if (!context) {
        return unexpected(context.error());
      }
      return std::move(*context);
#else
      return unexpected(DeviceError::Unsupported);
#endif
    } break;
    case RendererBackend::Vulkan: {
      return unexpected(DeviceError::Unsupported);
    } break;
  }
  return unexpected(DeviceError::Unsupported);
}

} // namespace k3d::rhi
