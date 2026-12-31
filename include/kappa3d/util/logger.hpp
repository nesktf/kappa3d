#pragma once

#include <kappa3d/macro.h>

#include <string_view>
#include <cstdio>

namespace k3d {

enum class LogLevel : uint32_t {
  Error = 0,
  Warn,
  Info,
  Debug,
  Verbose,
};

class ILogger {
public:
  virtual ~ILogger() = default;
  virtual void log_str(LogLevel lvl, std::string_view str) = 0;

  void log_error(std::string_view str) { log_str(LogLevel::Error, str); }
  void log_warn(std::string_view str) { log_str(LogLevel::Warn, str); }
  void log_info(std::string_view str) { log_str(LogLevel::Info, str); }
  void log_debug(std::string_view str) { log_str(LogLevel::Debug, str); }
  void log_verbose(std::string_view str) { log_str(LogLevel::Verbose, str); }
};

class FileLogger final : public ILogger {
public:
  FileLogger(FILE* out_file = stdout, FILE* err_file = stderr) noexcept;

public:
  void log_str(LogLevel lvl, std::string_view str) override;
  void set_level(LogLevel level) noexcept;
  void set_out_file(FILE* file) noexcept;
  void set_err_file(FILE* file) noexcept;

private:
  LogLevel _level;
  FILE* _out_file;
  FILE* _err_file;
};


} // namespace k3d
