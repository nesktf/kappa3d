#pragma once

#include "./vec.hpp"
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

class ILogger;

} // namespace k3d
