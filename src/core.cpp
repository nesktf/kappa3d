#include "kappa3d/core.hpp"

#include <cstdio>

namespace {

k3dPanicFn s_panic_func = nullptr;

const char* trim_src_folder(const char* file) {
  return file; // TODO
}

} // namespace

extern "C" {

K3D_NORETURN void k3d__panic_handler(const char* file, const char* func, int line,
                                     const char* msg) {
  if (s_panic_func) {
    s_panic_func(trim_src_folder(file), func, line, msg);
  } else {
    if (msg) {
      fprintf(stderr, "PANIC: %s@%s:%d: %s\n", func, trim_src_folder(file), line, msg);
    } else {
      fprintf(stderr, "PANIC: %s@%s:%d\n", func, trim_src_folder(file), line);
    }
  }
  K3D_ABORT();
  K3D_UNREACHABLE();
}

void k3d_set_panic_func(k3dPanicFn func) {
  s_panic_func = func;
}

} // extern "C"
