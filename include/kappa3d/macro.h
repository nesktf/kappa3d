#ifndef KAPPA3D_MACRO_H
#define KAPPA3D_MACRO_H

#include <stdint.h>
#include <stdlib.h>

#define K3D_NOOP         (void)0
#define K3D_UNUSED(expr) (void)(true ? K3D_NOOP : ((void)(expr)))

#ifdef NDEBUG
#define K3D_ABORT() ::abort()
#else
#ifdef __clang__
#define K3D_ABORT() __builtin_debugtrap()
#else
#define K3D_ABORT() __builtin_trap()
#endif
#endif

#if defined(_MSC_VER)
#define K3D_INLINE   __forceinline
#define K3D_NOINLINE __declspec((noinline))
#define K3D_NORETURN __declspec((noreturn))
#elif defined(__GNUC__) || defined(__MINGW32__)
#define K3D_INLINE   inline __attribute__((__always_inline__))
#define K3D_NOINLINE __attribute__((__noinline__))
#define K3D_NORETURN __attribute__((__noreturn__))
#elif defined(__clang__)
#define K3D_INLINE   __forceinline__
#define K3D_NOINLINE __noinline__
#define K3D_NORETURN __noreturn__
#else
#define K3D_INLINE inline
#define K3D_NOINLINE
#endif

#define K3D_APPLY_VA_ARGS_(M, args) M args
#define K3D_APPLY_VA_ARGS(M, ...)   K3D_APPLY_VA_ARGS_(M, (__VA_ARGS__))

#define K3D_NARG_(_0, _1, _2, _3, _4, _5, _6, _7, _8, _9, _10, _11, _12, _13, _14, _15, _16, _17, \
                  _18, _19, _20, _21, _22, _23, _24, _25, _26, _27, _28, _29, _30, _31, _32, _33, \
                  ...)                                                                            \
  _33

#define K3D_EMPTY_MACRO
#define K3D_NARG(...)                                                                             \
  K3D_APPLY_VA_ARGS(K3D_NARG_, K3D_EMPTY_MACRO __VA_OPT__(, ) __VA_ARGS__, 32, 31, 30, 29, 28,    \
                    27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, \
                    7, 6, 5, 4, 3, 2, 1, 0, K3D_EMPTY_MACRO)

#define K3D_JOIN__(lhs, rhs) lhs##rhs
#define K3D_JOIN_(lhs, rhs)  K3D_JOIN__(lhs, rhs)
#define K3D_JOIN(lhs, rhs)   K3D_JOIN_(lhs, rhs)

#define K3D_STRINGIFY_(a) #a
#define K3D_STRINGIFY(a)  K3D_STRINGIFY_(a)

#define K3D_LIKELY(_arg)   __builtin_expect(!!(_arg), !0)
#define K3D_UNLIKELY(_arg) __builtin_expect(!!(_arg), 0)
#define K3D_UNREACHABLE()  __builtin_unreachable()

#define k3d_panic(_msg)                                                  \
  do {                                                                   \
    ::k3d__panic_handler(__FILE__, __PRETTY_FUNCTION__, __LINE__, _msg); \
    K3D_UNREACHABLE();                                                   \
  } while (0)

#define k3d_todo_1(_msg) k3d_panic("TODO: " _msg)
#define k3d_todo_0()     k3d_panic("TODO")
#define k3d_todo(...)    K3D_APPLY_VA_ARGS(K3D_JOIN(k3d_todo_, K3D_NARG(__VA_ARGS__)), __VA_ARGS__)

#define k3d_assert_2(_cond, _msg)                                      \
  do {                                                                 \
    if (K3D_UNLIKELY(!(_cond))) {                                      \
      k3d_panic("Assertion failure (" K3D_STRINGIFY(_cond) ") " _msg); \
    }                                                                  \
  } while (0)

#define k3d_assert_1(_cond)                                      \
  do {                                                           \
    if (K3D_UNLIKELY(!(_cond))) {                                \
      k3d_panic("Assertion failure (" K3D_STRINGIFY(_cond) ")"); \
    }                                                            \
  } while (0)

#define k3d_assert(...) \
  K3D_APPLY_VA_ARGS(K3D_JOIN(k3d_assert_, K3D_NARG(__VA_ARGS__)), __VA_ARGS__)

#define K3D_NO_MOVE(_typename)     \
  _typename(_typename&&) = delete; \
  _typename& operator=(_typename&&) = delete
#define K3D_NO_COPY(_typename)          \
  _typename(const _typename&) = delete; \
  _typename& operator=(const _typename&) = delete
#define K3D_DEFAULT_MOVE(_typename)          \
  _typename(_typename&&) noexcept = default; \
  _typename& operator=(_typename&&) noexcept = default
#define K3D_DEFAULT_COPY(_typename)               \
  _typename(const _typename&) noexcept = default; \
  _typename& operator=(const _typename&) = default
#define K3D_ROF_DEFAULT_NO_COPY(_typename) \
  ~_typename() noexcept = default;         \
  K3D_NO_COPY(_typename);                  \
  K3D_DEFAULT_MOVE(_typename);

#define K3D_HANDLE(_typename) typedef struct _typename##_T* _typename

#ifdef __cplusplus
extern "C" {
#endif

K3D_NORETURN void k3d__panic_handler(const char* file, const char* func, int line,
                                     const char* msg);

typedef void (*k3dPanicFn)(const char* file, const char* func, int line, const char* msg);

void k3d_set_panic_func(k3dPanicFn func);

#ifdef __cplusplus
} // extern "C"

enum K3D_PNEW_T {
  K3D_PNEW_TAG,
};

constexpr inline void* operator new(size_t, void* ptr, K3D_PNEW_T) {
  return ptr;
}

constexpr inline void operator delete(void*, void*, K3D_PNEW_T) {}

#define K3D_PNEW(_ptr) ::new (_ptr, ::K3D_PNEW_TAG)

#endif

#endif // KAPPA3D_MACRO_H
