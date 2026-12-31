#pragma once

#include <kappa3d/macro.h>

#include <cstring>
#include <memory>
#include <stdexcept>
#include <vector>

namespace k3d {

template<typename T, typename Alloc = std::allocator<T>>
using Vec = std::vector<T, Alloc>;

template<typename T, size_t N>
class InlineVec {
public:
  static_assert(N > 0, "Invalid size");
  using value_type = T;
  using size_type = size_t;
  using difference_type = ptrdiff_t;
  using iterator = T*;
  using const_iterator = const T*;
  using reverse_iterator = std::reverse_iterator<iterator>;
  using const_reverse_iterator = std::reverse_iterator<const_iterator>;

public:
  InlineVec() noexcept : _size() {}

  InlineVec(std::initializer_list<T> il) : _size(il.size()) {
    size_type i = 0;
    for (const auto& v : il) {
      _construct(i++, v);
    }
  }

  template<typename It>
  InlineVec(It first, It last)
  requires(std::input_iterator<std::remove_cvref_t<It>>)
      : _size() {
    for (; first != last; ++first, ++_size) {
      _construct(_size, *first);
    }
  }

  InlineVec(size_type n, const T& val) noexcept(std::is_nothrow_copy_constructible_v<T>) :
      _size(n > capacity() ? capacity() : n) {
    for (size_type i = 0; i < _size; ++i) {
      _construct(i, val);
    }
  }

  InlineVec(const InlineVec& other) noexcept
  requires(std::is_trivially_copy_constructible_v<T>)
  = default;

  InlineVec(InlineVec&& other) noexcept
  requires(std::is_trivially_move_constructible_v<T>)
  = default;

  InlineVec(const InlineVec& other) noexcept(std::is_nothrow_copy_constructible_v<T>)
  requires(!std::is_trivially_copy_constructible_v<T>)
      : _size(other.size()) {
    for (size_type i = 0; i < other.size(); ++i) {
      _construct(i, other[i]);
    }
  }

  InlineVec(InlineVec&& other) noexcept(std::is_nothrow_move_constructible_v<T>)
  requires(!std::is_trivially_move_constructible_v<T>)
      : _size(other.size()) {
    for (size_type i = 0; i < other.size(); ++i) {
      _construct(i, std::move(other[i]));
    }
    if constexpr (!std::is_trivially_destructible_v<T>) {
      other._destroy_range(other.begin(), other.end());
    }
    other._size = 0;
  }

  ~InlineVec()
  requires(!std::is_trivially_destructible_v<T>)
  {
    _destroy_range(begin(), end());
  }

  ~InlineVec()
  requires(std::is_trivially_destructible_v<T>)
  = default;

public:
  InlineVec& operator=(const InlineVec& other) noexcept(std::is_trivially_copyable_v<T> ||
                                                        std::is_nothrow_copy_constructible_v<T>) {
    if (this == &other) {
      return *this;
    }
    if constexpr (!std::is_trivially_destructible_v<T>) {
      _destroy_range(begin(), end());
    }
    if constexpr (std::is_trivially_copyable_v<T>) {
      if (other._size > 0) {
        std::memcpy(_ptr(), other._ptr(), other._size * sizeof(T));
      }
    } else {
      for (size_t i = 0; i < other._size; ++i) {
        K3D_PNEW(_ptr() + i) T(other._ptr()[i]);
      }
    }
    _size = other._size;
    return *this;
  }

  InlineVec& operator=(InlineVec&& other) noexcept(std::is_nothrow_move_constructible_v<T>) {
    if (this == &other) {
      return *this;
    }
    if constexpr (!std::is_trivially_destructible_v<T>) {
      _destroy_range(begin(), end());
    }
    if constexpr (std::is_trivially_move_constructible_v<T> && std::is_trivially_copyable_v<T>) {
      if (other._size > 0) {
        std::memcpy(_ptr(), other._ptr(), other._size * sizeof(T));
      }
    } else {
      for (size_t i = 0; i < other._size; ++i) {
        K3D_PNEW(_ptr() + i) T(std::move(other._ptr()[i]));
      }
      if constexpr (!std::is_trivially_destructible_v<T>) {
        other._destroy_range(other.begin(), other.end());
      }
    }
    _size = other._size;
    other._size = 0;
    return *this;
  }

public:
  template<typename... Args>
  T& emplace_back(Args&&... args) {
#ifdef __cpp_exceptions
    if (_size == capacity()) {
      throw std::bad_alloc();
    }
#else
    k3d_assert(_size != capacity(), "Thrown std::bad_alloc");
#endif
    return *_construct(_size++, std::forward<Args>(args)...);
  }

  T& push_back(const T& obj) { return emplace_back(obj); }

  T& push_back(T&& obj) { return emplace_back(std::move(obj)); }

  template<typename... Args>
  T& unchecked_emplace_back(Args&&... args) {
    k3d_assert(_size < capacity());
    return *_construct(_size++, std::forward<Args>(args)...);
  }

  T& unchecked_push_back(const T& obj) { return unchecked_emplace_back(obj); }

  T& unchecked_push_back(T&& obj) { return unchecked_emplace_back(std::move(obj)); }

  template<typename... Args>
  T* try_emplace_back(Args&&... args) {
    if (_size == capacity()) {
      return nullptr;
    }
    return _construct(_size++, std::forward<Args>(args)...);
  }

  T* try_push_back(const T& obj) { return try_emplace_back(obj); }

  T* try_push_back(T&& obj) { return try_emplace_back(std::move(obj)); }

  void pop_back() {
    if (empty()) {
      return;
    }
    --_size;
    if constexpr (!std::is_trivially_destructible_v<T>) {
      (_ptr() + _size)->~T();
    }
  }

  void clear() {
    if constexpr (!std::is_trivially_destructible_v<T>) {
      _destroy_range(begin(), end());
    }
    _size = 0;
  }

  static void reserve(size_type n) { k3d_assert(n < capacity()); }

  static void shrink_to_fit() noexcept {}

  void resize(size_type n, const T& val) {
    if (n == _size) {
      return;
    }

    if (n < _size) {
      if constexpr (!std::is_trivially_destructible_v<T>) {
        _destroy_range(begin() + n, begin() + _size);
      }
      _size = n;
    } else {
      n = n > capacity() ? capacity() : n;
      for (size_t i = _size; i < n; ++i) {
        _construct(i, val);
      }
      _size = n;
    }
  }

  void resize(size_type n) {
    if (n == _size) {
      return;
    }

    if (n < _size) {
      if constexpr (!std::is_trivially_destructible_v<T>) {
        _destroy_range(begin() + n, begin() + _size);
      }
      _size = n;
    } else {
      n = n > capacity() ? capacity() : n;
      for (size_t i = _size; i < n; ++i) {
        _construct(i);
      }
      _size = n;
    }
  }

public:
  T& back() {
    k3d_assert(!empty());
    return _ptr()[_size - 1];
  }

  T& front() {
    k3d_assert(!empty());
    return *_ptr();
  }

  const T& back() const {
    k3d_assert(!empty());
    return _ptr()[_size - 1];
  }

  const T& front() const {
    k3d_assert(!empty());
    return *_ptr();
  }

  T& operator[](size_type i) {
    k3d_assert(i < _size);
    return _ptr()[i];
  }

  const T& operator[](size_type i) const {
    k3d_assert(i < _size);
    return _ptr()[i];
  }

  T& at(size_type i) {
#ifdef __cpp_exceptions
    if (i == size()) {
      throw std::out_of_range("Out of range");
    }
#else
    k3d_assert(_size != capacity(), "Thrown std::out_of_range");
#endif

    return _ptr()[i];
  }

  const T& at(size_type i) const {
#ifdef __cpp_exceptions
    if (i == size()) {
      throw std::out_of_range("Out of range");
    }
#else
    k3d_assert(_size != capacity(), "Thrown std::out_of_range");
#endif

    return _ptr()[i];
  }

public:
  size_type size() const noexcept { return _size; }

  bool empty() const noexcept { return _size == 0; }

  static constexpr size_type capacity() noexcept { return N; }

  static constexpr size_type max_size() noexcept { return N; }

public:
  T* data() noexcept { return _ptr(); }

  const T* data() const noexcept { return _ptr(); }

  iterator begin() { return _ptr(); }

  const_iterator begin() const { return _ptr(); }

  const_iterator cbegin() const { return _ptr(); }

  reverse_iterator rbegin() { return _ptr(); }

  const_reverse_iterator rbegin() const { return _ptr(); }

  const_reverse_iterator crbegin() const { return _ptr(); }

  iterator end() { return _ptr() + _size; }

  const_iterator end() const { return _ptr() + _size; }

  const_iterator cend() const { return _ptr() + _size; }

  reverse_iterator rend() { return _ptr() + _size; }

  const_reverse_iterator rend() const { return _ptr() + _size; }

  const_reverse_iterator crend() const { return _ptr() + _size; }

private:
  static void _destroy_range(iterator first, iterator last) {
    for (; first != last; ++first) {
      first->~T();
    }
  }

  template<typename... Args>
  T* _construct(size_type i, Args&&... args) {
    k3d_assert(i < capacity());
    return K3D_PNEW(reinterpret_cast<T*>(_data) + i) T(std::forward<Args>(args)...);
  }

  T* _ptr() { return std::launder(reinterpret_cast<T*>(_data)); }

  const T* _ptr() const { return std::launder(reinterpret_cast<const T*>(_data)); }

private:
  alignas(T) uint8_t _data[sizeof(T) * N];
  size_type _size;
};

template<typename T, size_t SmallSz, typename Alloc = std::allocator<T>>
class SmallVec : private Alloc {
public:
  static_assert(SmallSz > 0, "SmallSz must be greater than 0");

public:
  using value_type = T;
  using size_type = size_t;
  using difference_type = ptrdiff_t;
  using reference = T&;
  using const_reference = const T&;
  using pointer = T*;
  using const_pointer = const T*;
  using iterator = T*;
  using const_iterator = const T*;
  using reverse_iterator = std::reverse_iterator<iterator>;
  using const_reverse_iterator = std::reverse_iterator<const_iterator>;

public:
  SmallVec() noexcept(std::is_nothrow_default_constructible_v<Alloc>) :
      _data(_inline_ptr()), _size(), _capacity(SmallSz) {}

  explicit SmallVec(size_t count) : SmallVec() { resize(count); }

  explicit SmallVec(const Alloc& alloc) noexcept(std::is_nothrow_copy_constructible_v<Alloc>) :
      Alloc(alloc), _data(_inline_ptr()), _size(), _capacity(SmallSz) {}

  explicit SmallVec(size_t count, const Alloc& alloc) : SmallVec(alloc) { resize(count); }

  SmallVec(size_t count, const T& value, const Alloc& alloc = Alloc()) : SmallVec(alloc) {
    resize(count, value);
  }

  SmallVec(std::initializer_list<T> init) : SmallVec() {
    reserve(init.size());
    for (const auto& item : init) {
      push_back(item);
    }
  }

  template<typename It>
  SmallVec(It first, It last)
  requires(std::input_iterator<std::remove_cvref_t<It>>)
      : SmallVec() {
    for (; first != last; ++first) {
      push_back(*first);
    }
  }

  SmallVec(const SmallVec& other) :
      Alloc(other.allocator()), _data(_inline_ptr()), _size(other._size), _capacity(SmallSz) {
    if (other._size > SmallSz) {
      _data = Alloc::allocate(other._size);
      _capacity = other._size;
    }
    if constexpr (std::is_trivially_copy_constructible_v<T>) {
      if (other._size > 0) {
        std::memcpy(_data, other._data, other._size * sizeof(T));
      }
    } else {
      for (size_t i = 0; i < other._size; ++i) {
        K3D_PNEW(_data + i) T(other._data[i]);
      }
    }
  }

  SmallVec(SmallVec&& other) noexcept(std::is_nothrow_move_constructible_v<T> &&
                                      std::is_nothrow_copy_constructible_v<Alloc>) :
      Alloc(other.allocator()), _data(_inline_ptr()), _size(other._size), _capacity(SmallSz) {
    if (other.is_small()) {
      if constexpr (std::is_trivially_copyable_v<T>) {
        if (other._size > 0) {
          std::memcpy(_data, other._data, other._size * sizeof(T));
        }
      } else {
        for (size_t i = 0; i < other._size; ++i) {
          K3D_PNEW(_data + i) T(std::move(other._data[i]));
        }
        other._destroy_elements();
      }
      other._size = 0;
    } else {
      _data = other._data;
      _capacity = other._capacity;
      other._data = other._inline_ptr();
      other._size = 0;
      other._capacity = SmallSz;
    }
  }

  ~SmallVec() noexcept { _release_storage(); }

  SmallVec& operator=(const SmallVec& other) {
    if (this == &other) {
      return *this;
    }
    _release_storage();
    if (other._size > SmallSz) {
      _data = Alloc::allocate(other._size);
      _capacity = other._size;
    }
    if constexpr (std::is_trivially_copyable_v<T>) {
      if (other._size > 0) {
        std::memcpy(_data, other._data, other._size * sizeof(T));
      }
    } else {
      for (size_t i = 0; i < other._size; ++i) {
        K3D_PNEW(_data + i) T(other._data[i]);
      }
    }
    _size = other._size;
    return *this;
  }

  SmallVec& operator=(SmallVec&& other) noexcept(std::is_nothrow_move_constructible_v<T>) {
    if (this == &other) {
      return *this;
    }
    _release_storage();
    _size = other._size;
    if (other.is_small()) {
      if constexpr (std::is_trivially_copyable_v<T>) {
        if (other._size > 0) {
          std::memcpy(_data, other._data, other._size * sizeof(T));
        }
      } else {
        for (size_t i = 0; i < other._size; ++i) {
          K3D_PNEW(_data + i) T(std::move(other._data[i]));
        }
        other._destroy_elements();
      }
      other._size = 0;
    } else {
      _data = other._data;
      _capacity = other._capacity;
      other._data = other._inline_ptr();
      other._size = 0;
      other._capacity = SmallSz;
    }
    return *this;
  }

public:
  void reserve(size_t new_cap) {
    if (new_cap <= _capacity || new_cap <= SmallSz) {
      return;
    }
    T* new_buf = Alloc::allocate(new_cap);
    if constexpr (std::is_trivially_copyable_v<T>) {
      if (_size > 0) {
        std::memcpy(new_buf, _data, _size * sizeof(T));
      }
    } else {
      for (size_t i = 0; i < _size; ++i) {
        K3D_PNEW(new_buf + i) T(std::move(_data[i]));
        _data[i].~T();
      }
    }
    if (!is_small()) {
      Alloc::deallocate(_data, _capacity);
    }
    _data = new_buf;
    _capacity = new_cap;
  }

  void resize(size_t new_size) {
    if (new_size < _size) {
      if constexpr (!std::is_trivially_destructible_v<T>) {
        for (size_t i = new_size; i < _size; ++i) {
          _data[i].~T();
        }
      }
    } else if (new_size > _size) {
      reserve(new_size);
      if constexpr (std::is_trivially_constructible_v<T>) {
        memset(_data + _size, 0, (new_size - _size) * sizeof(T));
      } else {
        for (size_t i = _size; i < new_size; ++i) {
          K3D_PNEW(_data + i) T();
        }
      }
    }
    _size = new_size;
  }

  void resize(size_t new_size, const T& val) {
    if (new_size < _size) {
      if constexpr (!std::is_trivially_destructible_v<T>) {
        for (size_t i = new_size; i < _size; ++i) {
          _data[i].~T();
        }
      }
    } else if (new_size > _size) {
      reserve(new_size);
      for (size_t i = _size; i < new_size; ++i) {
        if constexpr (std::is_trivially_copyable_v<T>) {
          std::memcpy(_data + i, std::addressof(val), sizeof(T));
        } else {
          K3D_PNEW(_data + i) T(val);
        }
      }
    }
    _size = new_size;
  }

  void push_back(const T& val) {
    if (_size == _capacity) {
      reserve(_capacity * 2);
    }
    if constexpr (std::is_trivially_copyable_v<T>) {
      std::memcpy(_data + _size, std::addressof(val), sizeof(T));
    } else {
      K3D_PNEW(_data + _size) T(val);
    }
    ++_size;
  }

  void push_back(T&& val) {
    if (_size == _capacity) {
      reserve(_capacity * 2);
    }
    if constexpr (std::is_trivially_copyable_v<T>) {
      std::memcpy(_data + _size, std::addressof(val), sizeof(T));
    } else {
      K3D_PNEW(_data + _size) T(std::move(val));
    }
    ++_size;
  }

  template<typename... Args>
  T& emplace_back(Args&&... args) {
    if (_size == _capacity) {
      reserve(_capacity * 2);
    }
    T* p = K3D_PNEW(_data + _size) T(std::forward<Args>(args)...);
    ++_size;
    return *p;
  }

  void pop_back() noexcept {
    if (_size == 0) {
      return;
    }
    --_size;
    if constexpr (!std::is_trivially_destructible_v<T>) {
      _data[_size].~T();
    }
  }

  void clear() noexcept { _destroy_elements(); }

public:
  bool operator==(const SmallVec& other) const noexcept {
    if (_size != other._size) {
      return false;
    }
    for (size_t i = 0; i < _size; ++i) {
      if (!(_data[i] == other._data[i])) {
        return false;
      }
    }
    return true;
  }

public:
  bool empty() const noexcept { return _size == 0; }

  size_t size() const noexcept { return _size; }

  size_t capacity() const noexcept { return _capacity; }

  bool is_small() const noexcept { return _data == _inline_ptr(); }

  T* data() noexcept { return _data; }

  const T* data() const noexcept { return _data; }

  T& operator[](size_t idx) {
    k3d_assert(idx < _size);
    return _data[idx];
  }

  const T& operator[](size_t idx) const {
    k3d_assert(idx < _size);
    return _data[idx];
  }

  T& front() {
    k3d_assert(_size > 0);
    return _data[0];
  }

  const T& front() const {
    k3d_assert(_size > 0);
    return _data[0];
  }

  T& back() {
    k3d_assert(_size > 0);
    return _data[_size - 1];
  }

  const T& back() const {
    k3d_assert(_size > 0);
    return _data[_size - 1];
  }

  iterator begin() noexcept { return _data; }

  const_iterator begin() const noexcept { return _data; }

  const_iterator cbegin() const noexcept { return _data; }

  reverse_iterator rbegin() noexcept { return _data; }

  const_reverse_iterator rbegin() const noexcept { return _data; }

  const_reverse_iterator crbegin() const noexcept { return _data; }

  iterator end() noexcept { return _data + _size; }

  const_iterator end() const noexcept { return _data + _size; }

  const_iterator cend() const noexcept { return _data + _size; }

  reverse_iterator rend() noexcept { return _data + _size; }

  const_reverse_iterator rend() const noexcept { return _data + _size; }

  const_reverse_iterator crend() const noexcept { return _data + _size; }

  Alloc& allocator() noexcept { return static_cast<Alloc&>(*this); }

  const Alloc& allocator() const noexcept { return static_cast<const Alloc&>(*this); }

private:
  void _destroy_elements() noexcept {
    if constexpr (!std::is_trivially_destructible_v<T>) {
      for (size_t i = 0; i < _size; ++i) {
        _data[i].~T();
      }
    }
    _size = 0;
  }

  void _release_storage() noexcept {
    _destroy_elements();
    if (!is_small() && _data) {
      Alloc::deallocate(_data, _capacity);
    }
    _data = _inline_ptr();
    _capacity = SmallSz;
    _size = 0;
  }

  T* _inline_ptr() noexcept { return std::launder(reinterpret_cast<T*>(_inline_buf)); }

  const T* _inline_ptr() const noexcept {
    return std::launder(reinterpret_cast<const T*>(_inline_buf));
  }

private:
  alignas(T) uint8_t _inline_buf[sizeof(T) * SmallSz];
  T* _data;
  size_t _size;
  size_t _capacity;
};

} // namespace k3d
