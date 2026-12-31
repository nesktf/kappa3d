#pragma once

#include <kappa3d/macro.h>
#include <kappa3d/util/expected.hpp>
#include <kappa3d/util/optional.hpp>

#include <array>
#include <memory>
#include <utility>

#define K3D_ENUM_HANDLE(_typename, _null_name, _size_type, _null_value) \
  enum _typename : _size_type {                                         \
    _null_name = static_cast<_size_type>(_null_value),                  \
  }

namespace k3d {

namespace numdefs {

using i8 = int8_t;
using i16 = int16_t;
using i32 = int32_t;
using i64 = int64_t;

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;

using f32 = float;
static_assert(sizeof(f32) == 4);

using f64 = double;
static_assert(sizeof(f64) == 8);

} // namespace numdefs

using namespace numdefs;

template<typename T, size_t N>
using Array = std::array<T, N>;

using std::to_array;

template<typename T, typename Deleter = std::default_delete<T>>
using Unq = std::unique_ptr<T, Deleter>;

template<typename Fn>
class DeferFn {
public:
  template<typename Func>
  constexpr DeferFn(Func&& func) : _func(std::forward<Func>(func)), _engaged(true) {}

  constexpr ~DeferFn() noexcept { invoke(); }

  DeferFn(DeferFn&&) = delete;
  DeferFn(const DeferFn&) = delete;
  DeferFn& operator=(DeferFn&&) = delete;
  DeferFn& operator=(const DeferFn&) = delete;

public:
  constexpr void invoke() noexcept {
    if (_engaged) {
      _func();
    }
    _engaged = false;
  }

  constexpr void operator()() noexcept { invoke(); }

  constexpr void disengage() noexcept { _engaged = false; }

private:
  Fn _func;
  bool _engaged;
};

template<typename Fn>
DeferFn(Fn) -> DeferFn<Fn>;

template<typename... Fs>
struct OverloadFn : Fs... {
  using Fs::operator()...;
};

template<typename... Fs>
OverloadFn(Fs...) -> OverloadFn<Fs...>;

enum class RendererBackend {
  OpenGL4 = 0,
  Vulkan,
};

// Bitflag wrapper for enums
template<typename E>
class BitFlags {
public:
  using underlying_t = std::underlying_type_t<E>;

public:
  constexpr BitFlags() noexcept : value() {}

  constexpr BitFlags(underlying_t val) noexcept : value(val) {}

public:
  constexpr BitFlags& set_flag(E val, bool flag = true) noexcept {
    if (flag) {
      value |= static_cast<underlying_t>(val);
    } else {
      value &= ~static_cast<underlying_t>(val);
    }
    return *this;
  }

  constexpr bool get_flag(E val) const noexcept {
    return (value & static_cast<underlying_t>(val));
  }

public:
  constexpr bool operator==(const BitFlags&) const noexcept = default;
  constexpr auto operator<=>(const BitFlags&) const noexcept = default;

public:
  underlying_t value;
};

// Non owning always valid reference, for usage in containers
template<typename T>
class Ref {
public:
  static_assert(!std::is_void_v<T>, "Can't be void");
  static_assert(!std::is_rvalue_reference_v<T>, "Can't use rvalues");

public:
  constexpr Ref(T& obj) noexcept : _ptr(std::addressof(obj)) {}

public:
  constexpr T* get() const { return _ptr; }

public:
  T& operator*() const {
    k3d_assert(_ptr);
    return *_ptr;
  }

  T* operator->() const {
    k3d_assert(_ptr);
    return _ptr;
  }

  operator T&() const { return **this; }

public:
  constexpr Ref& operator=(T& ref) noexcept {
    _ptr = std::addressof(ref);
    return *this;
  }

private:
  T* _ptr;
};

// Non owning nullable reference, for usage in containers and arguments (instead of raw pointers)
template<typename T>
class NullRef {
public:
  static_assert(!std::is_void_v<T>, "Can't be void");
  static_assert(!std::is_reference_v<T>, "Can't use references");

public:
  constexpr NullRef() noexcept : _ptr() {}

  constexpr NullRef(std::nullptr_t) noexcept : _ptr() {}

  constexpr NullRef(T* ptr) noexcept : _ptr(ptr) {}

  constexpr NullRef(T& ref) noexcept : _ptr(std::addressof(ref)) {}

public:
  constexpr T* get() const { return _ptr; }

public:
  T& operator*() const {
    k3d_assert(_ptr);
    return *_ptr;
  }

  T* operator->() const {
    k3d_assert(_ptr);
    return _ptr;
  }

public:
  constexpr NullRef& operator=(T& ref) noexcept {
    _ptr = std::addressof(ref);
    return *this;
  }

  constexpr NullRef& operator=(T* ptr) noexcept {
    _ptr = ptr;
    return *this;
  }

  constexpr explicit operator bool() const noexcept { return _ptr != nullptr; }

private:
  T* _ptr;
};

} // namespace k3d
