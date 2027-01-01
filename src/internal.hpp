#pragma once

#include "./vec.hpp"
#include "kappa3d/rhi/device.hpp"
#include <kappa3d/core.hpp>
#include <kappa3d/util/logger.hpp>

#include <fmt/format.h>

// Remember to store a NullRef<ILogger> when you use this
#define K3D__DO_LOG(_level, _fmt, ...)                                       \
  do {                                                                       \
    if (logger) {                                                            \
      const auto _k3d__msg = ::fmt::format(_fmt __VA_OPT__(, ) __VA_ARGS__); \
      logger->log_str(LogLevel::_level, _k3d__msg);                          \
    }                                                                        \
  } while (0)

#define k3d_error(_fmt, ...)   K3D__DO_LOG(Error, _fmt, __VA_ARGS__)
#define k3d_warn(_fmt, ...)    K3D__DO_LOG(Warn, _fmt, __VA_ARGS__)
#define k3d_info(_fmt, ...)    K3D__DO_LOG(Info, _fmt, __VA_ARGS__)
#define k3d_debug(_fmt, ...)   K3D__DO_LOG(Debug, _fmt, __VA_ARGS__)
#define k3d_verbose(_fmt, ...) K3D__DO_LOG(Verbose, _fmt, __VA_ARGS__)

namespace k3d {

namespace rhi {

struct HandlePacker {
  template<RHIResource Resource>
  static constexpr TypedRHIHandle<Resource> pack(u32 index, u32 gen) {
    using handle_t = TypedRHIHandle<Resource>;
    return handle_t{typename handle_t::create_t(),
                    static_cast<u64>(index) << 32 | static_cast<u64>(gen)};
  }

  template<RHIResource Resource>
  static constexpr std::pair<u32, u32> unpack(TypedRHIHandle<Resource> handle) {
    return {static_cast<u32>((handle._value & 0xFFFFFFFF00000000) >> 32),
            static_cast<u32>(handle._value)};
  }
};

} // namespace rhi

} // namespace k3d
