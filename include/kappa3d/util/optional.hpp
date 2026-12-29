#pragma once

#include <kappa3d/macro.h>

#include <optional>

namespace k3d {

template<typename T>
using Option = std::optional<T>;

using std::nullopt;
using std::nullopt_t;

template<typename T, T NullVal>
class OptionInt {
public:
  constexpr OptionInt() noexcept : _val(NullVal) {}

  constexpr OptionInt(nullopt_t) noexcept : _val(NullVal) {}

  constexpr OptionInt(T val) noexcept : _val(val) {}

public:
  constexpr ~OptionInt() = default;
  constexpr OptionInt(const OptionInt&) = default;
  constexpr OptionInt(OptionInt&&) = default;
  constexpr OptionInt& operator=(const OptionInt&) = default;
  constexpr OptionInt& operator=(OptionInt&&) = default;

public:
  constexpr OptionInt& operator=(nullopt_t) noexcept {
    _val = NullVal;
    return *this;
  }

  template<typename U = T>
  requires(!std::is_same_v<std::remove_cvref_t<U>, OptionInt>)
  OptionInt& operator=(U&& val) noexcept {
    _val = val;
    return *this;
  }

  friend constexpr bool operator==(const OptionInt& lhs, const OptionInt& rhs) noexcept {
    return lhs._val == rhs._val;
  }

  friend constexpr bool operator==(const OptionInt& lhs, T rhs) noexcept {
    return lhs._val == rhs;
  }

  friend constexpr bool operator==(T lhs, const OptionInt& rhs) noexcept {
    return lhs == rhs._val;
  }

public:
  constexpr void reset(T val = NullVal) { _val = val; }

  constexpr bool has_value() const noexcept { return _val != NullVal; }

  constexpr explicit operator bool() const noexcept { return has_value(); }

  template<typename U>
  constexpr T value_or(U&& def) && {
    return has_value() ? std::move(_val) : static_cast<T>(std::forward<U>(def));
  }

  template<typename U>
  constexpr T value_or(U&& def) const& {
    return has_value() ? _val : static_cast<T>(std::forward<U>(def));
  }

  constexpr T&& value() && {
#ifdef __cpp_exceptions
    if (_val == NullVal) {
      throw std::bad_optional_access();
    }
#else
    k3d_assert(_val != NullVal, "Empty OptionInt");
#endif
    return std::move(_val);
  }

  constexpr T&& value() const&& {
#ifdef __cpp_exceptions
    if (_val == NullVal) {
      throw std::bad_optional_access();
    }
#else
    k3d_assert(_val != NullVal, "Empty OptionInt");
#endif
    return std::move(_val);
  }

  constexpr T& value() & {
#ifdef __cpp_exceptions
    if (_val == NullVal) {
      throw std::bad_optional_access();
    }
#else
    k3d_assert(_val != NullVal, "Empty OptionInt");
#endif
    return _val;
  }

  constexpr const T& value() const& {
#ifdef __cpp_exceptions
    if (_val == NullVal) {
      throw std::bad_optional_access();
    }
#else
    k3d_assert(_val != NullVal, "Empty OptionInt");
#endif
    return _val;
  }

  constexpr T& operator*() {
    k3d_assert(_val != NullVal, "Empty OptionInt");
    return _val;
  }

  constexpr const T& operator*() const {
    k3d_assert(_val != NullVal, "Empty OptionInt");
    return _val;
  }

private:
  T _val;
};

} // namespace k3d
