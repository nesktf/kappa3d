#include <kappa3d/util/logger.hpp>

#include <cstdint>
#include <cstdio>

namespace k3d {

namespace {

const char* level_name(LogLevel level) {
  switch (level) {
    case LogLevel::Error:
      return "error";
    case LogLevel::Warn:
      return "warn";
    case LogLevel::Info:
      return "info";
    case LogLevel::Debug:
      return "debug";
    case LogLevel::Verbose:
      return "verbose";
  }
  K3D_UNREACHABLE();
}

} // namespace

FileLogger::FileLogger(FILE* out_file, FILE* err_file) noexcept :
  _level(LogLevel::Info), _out_file(out_file ? out_file : stdout),
  _err_file(err_file ? err_file : stderr) {}

void FileLogger::log_str(LogLevel lvl, std::string_view str) {
  if (static_cast<uint32_t>(lvl) > static_cast<uint32_t>(_level)) {
    return;
  }
  FILE* file = (lvl == LogLevel::Error || lvl == LogLevel::Warn) ? _err_file : _out_file;
  std::fprintf(file, "[%s] %.*s\n", level_name(lvl), static_cast<int>(str.size()), str.data());
}

void FileLogger::set_level(LogLevel level) noexcept {
  _level = level;
}

void FileLogger::set_out_file(FILE* file) noexcept {
  _out_file = file ? file : stdout;
}

void FileLogger::set_err_file(FILE* file) noexcept {
  _err_file = file ? file : stderr;
}

} // namespace k3d
