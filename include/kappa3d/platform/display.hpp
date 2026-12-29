#pragma once

#include <kappa3d/core.hpp>

namespace k3d {

enum InputKey : u8 {
  KEY_NONE = 0,
  KEY_ESCAPE = 1,
  KEY_1 = 2,
  KEY_2 = 3,
  KEY_3 = 4,
  KEY_4 = 5,
  KEY_5 = 6,
  KEY_6 = 7,
  KEY_7 = 8,
  KEY_8 = 9,
  KEY_9 = 10,
  KEY_0 = 11,
  KEY_MINUS = 12,
  KEY_EQUALS = 13,
  KEY_BACK = 14,
  KEY_TAB = 15,
  KEY_Q = 16,
  KEY_W = 17,
  KEY_E = 18,
  KEY_R = 19,
  KEY_T = 20,
  KEY_Y = 21,
  KEY_U = 22,
  KEY_I = 23,
  KEY_O = 24,
  KEY_P = 25,
  KEY_LBRACKET = 26,
  KEY_RBRACKET = 27,
  KEY_RETURN = 28,
  KEY_LCONTROL = 29,
  KEY_A = 30,
  KEY_S = 31,
  KEY_D = 32,
  KEY_F = 33,
  KEY_G = 34,
  KEY_H = 35,
  KEY_J = 36,
  KEY_K = 37,
  KEY_L = 38,
  KEY_SEMICOLON = 39,
  KEY_APOSTROPHE = 40,
  KEY_GRAVE = 41,
  KEY_LSHIFT = 42,
  KEY_BACKSLASH = 43,
  KEY_Z = 44,
  KEY_X = 45,
  KEY_C = 46,
  KEY_V = 47,
  KEY_B = 48,
  KEY_N = 49,
  KEY_M = 50,
  KEY_COMMA = 51,
  KEY_PERIOD = 52,
  KEY_SLASH = 53,
  KEY_RSHIFT = 54,
  KEY_MULTIPLY = 55,
  KEY_LMENU = 56,
  KEY_SPACE = 57,
  KEY_CAPITAL = 58,
  KEY_F1 = 59,
  KEY_F2 = 60,
  KEY_F3 = 61,
  KEY_F4 = 62,
  KEY_F5 = 63,
  KEY_F6 = 64,
  KEY_F7 = 65,
  KEY_F8 = 66,
  KEY_F9 = 67,
  KEY_F10 = 68,
  KEY_F11 = 87,
  KEY_F12 = 88,
  KEY_UP = 200,
  KEY_LEFT = 203,
  KEY_RIGHT = 205,
  KEY_DOWN = 208,
};

enum MouseButton : i8 {
  MOUSE_BUTTON_NONE = -1,
  MOUSE_BUTTON_LEFT = 0,
  MOUSE_BUTTON_RIGHT = 1,
  MOUSE_BUTTON_MIDDLE = 2,
};

enum GamepadButton : i8 {
  GAMEPAD_BUTTON_NONE = -1,
  GAMEPAD_BUTTON_A = 0,
  GAMEPAD_BUTTON_B = 1,
  GAMEPAD_BUTTON_X = 2,
  GAMEPAD_BUTTON_Y = 3,
  GAMEPAD_BUTTON_LB = 4,
  GAMEPAD_BUTTON_LR = 5,
  GAMEPAD_BUTTON_BACK = 6,
  GAMEPAD_BUTTON_START = 7,
  GAMEPAD_BUTTON_GUIDE = 8,
  GAMEPAD_BUTTON_LSTICK = 9,
  GAMEPAD_BUTTON_RSTICK = 10,
  GAMEPAD_BUTTON_DPAD_UP = 11,
  GAMEPAD_BUTTON_DPAD_RIGHT = 12,
  GAMEPAD_BUTTON_DPAD_DOWN = 13,
  GAMEPAD_BUTTON_DPAD_LEFT = 14,
};

// Not including NONE
constexpr inline size_t GAMEPAD_BUTTON_COUNT = static_cast<size_t>(GAMEPAD_BUTTON_DPAD_LEFT) + 1;

enum GamepadAxis : i8 {
  GAMEPAD_AXIS_NONE = -1,
  GAMEPAD_AXIS_LEFT_X = 0,
  GAMEPAD_AXIS_LEFT_Y = 1,
  GAMEPAD_AXIS_RIGHT_X = 2,
  GAMEPAD_AXIS_RIGHT_Y = 3,
  GAMEPAD_AXIS_LEFT_TRIGGER = 4,
  GAMEPAD_AXIS_RIGHT_TRIGGER = 5,
};

// Not including NONE
constexpr inline size_t GAMEPAD_AXIS_COUNT = static_cast<size_t>(GAMEPAD_AXIS_RIGHT_TRIGGER) + 1;

class IDisplayListener {
public:
  virtual ~IDisplayListener() = default;
  virtual void on_fb_resize(u32 width, u32 height) = 0;
  virtual void on_mouse_button(MouseButton button, bool pressed) = 0;
  virtual void on_cursor_pos(f64 xpos, f64 ypos) = 0;
  virtual void on_scroll(f64 yoffset) = 0;
  virtual void on_key(InputKey key, bool pressed, bool repeat) = 0;
  virtual void on_gamepad_button(GamepadButton button, bool pressed) = 0;
  virtual void on_gamepad_axis(GamepadAxis axis, f32 value) = 0;
  virtual void on_char(u32 codepoint) = 0;
};

struct DisplaySize {
  u32 width;
  u32 height;
};

struct DisplayMode {
  u32 width{1};
  u32 height{1};
  bool fullscreen{false};
};

enum class DisplayError {
  LibaryInitFailed,
};

template<typename T>
using DisplayExpect = Expected<T, DisplayError>;

class Display final {
private:
  struct Impl;

  struct Deleter {
    void operator()(Impl* ptr) const noexcept;
  };

  struct create_t {};

  using DisplayPtr = Unq<Impl, Deleter>;

public:
  static DisplayExpect<void> init_library();
  static void destroy_library();
  static void* proc_address_func();

  static DisplayExpect<Display> create(const char* title, const DisplayMode& mode,
                                       IDisplayListener* listener);

public:
  Display(create_t, DisplayPtr&& impl) noexcept : _impl(std::move(impl)) {}

  K3D_ROF_DEFAULT_NO_COPY(Display);

public:
  void poll_events();
  void swap_buffers();
  void set_swap_interval(u32 interval);
  void close();
  void set_grabbed(bool grabbed);

public:
  bool is_active() const;
  bool should_close() const;
  DisplaySize fb_size() const;
  bool is_grabbed() const;
  DisplayMode desktop_mode() const;

private:
  DisplayPtr _impl;

#if 0
  void* _handle{nullptr};
  void* _gl_context{nullptr};
  void* _controller{nullptr};
  IDisplayListener* _listener{nullptr};
  DisplayMode _mode{};
  Array<bool, GAMEPAD_BUTTON_COUNT> _gamepad_buttons{};
  Array<f32, GAMEPAD_AXIS_COUNT> _gamepad_axes{};
  f64 _cursor_x{0.0};
  f64 _cursor_y{0.0};
  u64 _last_perf_counter{0};
  i64 _touch_finger{-1};
  bool _grabbed{false};
  bool _should_close{false};
  bool _active{true};
  bool _touch_active{false};
  bool _touch_left_pressed{false};
  bool _gamepad_connected{false};
#endif
};

} // namespace k3d
