#pragma once

#include <kappa3d/macro.h>
#include <kappa3d/util/expected.hpp>
#include <kappa3d/util/optional.hpp>
#include <kappa3d/util/vec.hpp>

#include <array>
#include <memory>
#include <utility>

#define K3D_ENUM_HANDLE(_typename, _null_name, _size_type, _null_value) \
  enum _typename : _size_type {                                         \
    _null_name = static_cast<_size_type>(_null_value),                  \
  }

namespace k3d {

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

enum class RendererType {
  OpenGL4 = 0,
  Vulkan,
};

} // namespace k3d
