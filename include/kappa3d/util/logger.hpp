#pragma once

#include <kappa3d/macro.h>

#include <fmt/format.h>

#define k3d_error(fmt, ...)   ::k3d::Logger::log_error(fmt __VA_OPT__(, ) __VA_ARGS__)
#define k3d_warn(fmt, ...)    ::k3d::Logger::log_warn(fmt __VA_OPT__(, ) __VA_ARGS__)
#define k3d_info(fmt, ...)    ::k3d::Logger::log_info(fmt __VA_OPT__(, ) __VA_ARGS__)
#define k3d_debug(fmt, ...)   ::k3d::Logger::log_debug(fmt __VA_OPT__(, ) __VA_ARGS__)
#define k3d_verbose(fmt, ...) ::k3d::Logger::log_verbose(fmt __VA_OPT__(, ) __VA_ARGS__)

namespace k3d {

enum class LogLevel : uint32_t {
  Error = 0,
  Warn,
  Info,
  Debug,
  Verbose,
};

class Logger {
public:
  static void set_level(LogLevel level);
  static LogLevel get_level();
  static void set_err_file(FILE* f);
  static void set_out_file(FILE* f);

public:
  static void log_str(LogLevel lvl, std::string_view str);

  template<typename... Args>
  static void log_fmt(LogLevel lvl, fmt::format_string<Args...> fmt, Args&&... args) {
    const auto str = fmt::format(fmt, std::forward<Args>(args)...);
    log_str(lvl, str);
  }

  template<typename... Args>
  static void log_error(fmt::format_string<Args...> fmt, Args&&... args) {
    log_fmt(LogLevel::Error, fmt, std::forward<Args>(args)...);
  }

  template<typename... Args>
  static void log_warn(fmt::format_string<Args...> fmt, Args&&... args) {
    log_fmt(LogLevel::Warn, fmt, std::forward<Args>(args)...);
  }

  template<typename... Args>
  static void log_info(fmt::format_string<Args...> fmt, Args&&... args) {
    log_fmt(LogLevel::Info, fmt, std::forward<Args>(args)...);
  }

  template<typename... Args>
  static void log_debug(fmt::format_string<Args...> fmt, Args&&... args) {
    log_fmt(LogLevel::Debug, fmt, std::forward<Args>(args)...);
  }

  template<typename... Args>
  static void log_verbose(fmt::format_string<Args...> fmt, Args&&... args) {
    log_fmt(LogLevel::Verbose, fmt, std::forward<Args>(args)...);
  }
};

} // namespace k3d
