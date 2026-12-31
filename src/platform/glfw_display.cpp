#include <kappa3d/platform/display.hpp>

#include "../internal.hpp"
#include <kappa3d/util/logger.hpp>

#include <GLFW/glfw3.h>

#include <algorithm>

namespace k3d {

struct Display::Impl {
  GLFWwindow* win;
  DisplayMode mode;
  NullRef<IDisplayListener> listener;
  Array<bool, GAMEPAD_BUTTON_COUNT> gamepad_buttons{};
  Array<f32, GAMEPAD_AXIS_COUNT> gamepad_axes{};
  bool grabbed = false;
  bool gamepad_connected = false;
};

DisplayExpect<void> Display::init_library(NullRef<ILogger> logger) {
  if (!glfwInit()) {
    const char* err;
    glfwGetError(&err);
    k3d_error("Failed to initialize GLFW: {}", err);
    return unexpected(DisplayError::LibaryInitFailed);
  }
  return {};
}

void Display::destroy_library() {
  glfwTerminate();
}

void* Display::proc_address_func() {
  return reinterpret_cast<void*>(&glfwGetProcAddress);
}

namespace {

InputKey map_key(int key) {
  switch (key) {
    case GLFW_KEY_0:
      return KEY_0;
    case GLFW_KEY_1:
      return KEY_1;
    case GLFW_KEY_2:
      return KEY_2;
    case GLFW_KEY_3:
      return KEY_3;
    case GLFW_KEY_4:
      return KEY_4;
    case GLFW_KEY_5:
      return KEY_5;
    case GLFW_KEY_6:
      return KEY_6;
    case GLFW_KEY_7:
      return KEY_7;
    case GLFW_KEY_8:
      return KEY_8;
    case GLFW_KEY_9:
      return KEY_9;
    case GLFW_KEY_A:
      return KEY_A;
    case GLFW_KEY_B:
      return KEY_B;
    case GLFW_KEY_C:
      return KEY_C;
    case GLFW_KEY_D:
      return KEY_D;
    case GLFW_KEY_E:
      return KEY_E;
    case GLFW_KEY_F:
      return KEY_F;
    case GLFW_KEY_G:
      return KEY_G;
    case GLFW_KEY_H:
      return KEY_H;
    case GLFW_KEY_I:
      return KEY_I;
    case GLFW_KEY_J:
      return KEY_J;
    case GLFW_KEY_K:
      return KEY_K;
    case GLFW_KEY_L:
      return KEY_L;
    case GLFW_KEY_M:
      return KEY_M;
    case GLFW_KEY_N:
      return KEY_N;
    case GLFW_KEY_O:
      return KEY_O;
    case GLFW_KEY_P:
      return KEY_P;
    case GLFW_KEY_Q:
      return KEY_Q;
    case GLFW_KEY_R:
      return KEY_R;
    case GLFW_KEY_S:
      return KEY_S;
    case GLFW_KEY_T:
      return KEY_T;
    case GLFW_KEY_U:
      return KEY_U;
    case GLFW_KEY_V:
      return KEY_V;
    case GLFW_KEY_W:
      return KEY_W;
    case GLFW_KEY_X:
      return KEY_X;
    case GLFW_KEY_Y:
      return KEY_Y;
    case GLFW_KEY_Z:
      return KEY_Z;
    case GLFW_KEY_ESCAPE:
      return KEY_ESCAPE;
    case GLFW_KEY_ENTER:
      return KEY_RETURN;
    case GLFW_KEY_BACKSPACE:
      return KEY_BACK;
    case GLFW_KEY_TAB:
      return KEY_TAB;
    case GLFW_KEY_SPACE:
      return KEY_SPACE;
    case GLFW_KEY_MINUS:
      return KEY_MINUS;
    case GLFW_KEY_EQUAL:
      return KEY_EQUALS;
    case GLFW_KEY_LEFT_BRACKET:
      return KEY_LBRACKET;
    case GLFW_KEY_RIGHT_BRACKET:
      return KEY_RBRACKET;
    case GLFW_KEY_BACKSLASH:
      return KEY_BACKSLASH;
    case GLFW_KEY_SEMICOLON:
      return KEY_SEMICOLON;
    case GLFW_KEY_APOSTROPHE:
      return KEY_APOSTROPHE;
    case GLFW_KEY_GRAVE_ACCENT:
      return KEY_GRAVE;
    case GLFW_KEY_COMMA:
      return KEY_COMMA;
    case GLFW_KEY_PERIOD:
      return KEY_PERIOD;
    case GLFW_KEY_SLASH:
      return KEY_SLASH;
    case GLFW_KEY_LEFT_SHIFT:
      return KEY_LSHIFT;
    case GLFW_KEY_RIGHT_SHIFT:
      return KEY_RSHIFT;
    case GLFW_KEY_LEFT_CONTROL:
      return KEY_LCONTROL;
    case GLFW_KEY_LEFT_ALT:
      return KEY_LMENU;
    case GLFW_KEY_CAPS_LOCK:
      return KEY_CAPITAL;
    case GLFW_KEY_F1:
      return KEY_F1;
    case GLFW_KEY_F2:
      return KEY_F2;
    case GLFW_KEY_F3:
      return KEY_F3;
    case GLFW_KEY_F4:
      return KEY_F4;
    case GLFW_KEY_F5:
      return KEY_F5;
    case GLFW_KEY_F6:
      return KEY_F6;
    case GLFW_KEY_F7:
      return KEY_F7;
    case GLFW_KEY_F8:
      return KEY_F8;
    case GLFW_KEY_F9:
      return KEY_F9;
    case GLFW_KEY_F10:
      return KEY_F10;
    case GLFW_KEY_F11:
      return KEY_F11;
    case GLFW_KEY_F12:
      return KEY_F12;
    case GLFW_KEY_UP:
      return KEY_UP;
    case GLFW_KEY_LEFT:
      return KEY_LEFT;
    case GLFW_KEY_RIGHT:
      return KEY_RIGHT;
    case GLFW_KEY_DOWN:
      return KEY_DOWN;
    default:
      return KEY_NONE;
  }
}

MouseButton map_button(int button) {
  switch (button) {
    case GLFW_MOUSE_BUTTON_LEFT:
      return MOUSE_BUTTON_LEFT;
    case GLFW_MOUSE_BUTTON_RIGHT:
      return MOUSE_BUTTON_RIGHT;
    case GLFW_MOUSE_BUTTON_MIDDLE:
      return MOUSE_BUTTON_MIDDLE;
    default:
      return MOUSE_BUTTON_NONE;
  }
}

} // namespace

DisplayExpect<Display> Display::create(const char* title, u32 width, u32 height, bool fullscreen,
                                       RendererBackend renderer,
                                       NullRef<IDisplayListener> listener,
                                       NullRef<ILogger> logger) {
  K3D_UNUSED(renderer); // TODO: create context based on this
  auto monitor = glfwGetPrimaryMonitor();
  if (!monitor) {
    return unexpected(DisplayError::NoMonitor);
  }
  auto mode = glfwGetVideoMode(monitor);
  if (!mode) {
    return unexpected(DisplayError::NoMonitor);
  }

  DisplayMode display_mode;
  display_mode.width = mode->width;
  display_mode.height = mode->height;
  display_mode.freq = mode->refreshRate;
  display_mode.bpp = mode->redBits + mode->greenBits + mode->blueBits;
  display_mode.can_fullscreen = true;

  auto* win = glfwCreateWindow(display_mode.width, display_mode.height, title, nullptr, nullptr);
  if (!win) {
    const char* err;
    glfwGetError(&err);
    k3d_error("Failed to create GLFW window: {}", err);
    return unexpected(DisplayError::WindowCreationFailed);
  }
  glfwMakeContextCurrent(win);

  if (fullscreen && display_mode.can_fullscreen) {
    glfwSetWindowMonitor(win, glfwGetPrimaryMonitor(), 0, 0, display_mode.width,
                         display_mode.height, display_mode.freq);
  }

  auto* ctx = new Display::Impl(win, display_mode, listener);
  glfwSetWindowUserPointer(win, ctx);
  glfwSetFramebufferSizeCallback(
    win, +[](GLFWwindow* w, int width, int height) {
      auto& self = *static_cast<Display::Impl*>(glfwGetWindowUserPointer(w));
      if (self.listener) {
        self.listener->on_fb_resize(width, height);
      }
    });
  glfwSetMouseButtonCallback(
    win, +[](GLFWwindow* w, int button, int action, int mods) {
      K3D_UNUSED(mods);
      auto& self = *static_cast<Display::Impl*>(glfwGetWindowUserPointer(w));
      if (self.listener) {
        self.listener->on_mouse_button(map_button(button), action == GLFW_PRESS);
      }
    });
  glfwSetCursorPosCallback(
    win, +[](GLFWwindow* w, double xpos, double ypos) {
      auto& self = *static_cast<Display::Impl*>(glfwGetWindowUserPointer(w));
      if (self.listener) {
        self.listener->on_cursor_pos(xpos, ypos);
      }
    });
  glfwSetScrollCallback(
    win, +[](GLFWwindow* w, double xoffset, double yoffset) {
      K3D_UNUSED(xoffset);
      auto& self = *static_cast<Display::Impl*>(glfwGetWindowUserPointer(w));
      if (self.listener) {
        self.listener->on_scroll(yoffset);
      }
    });
  glfwSetKeyCallback(
    win, +[](GLFWwindow* w, int key, int scancode, int action, int mods) {
      K3D_UNUSED(scancode);
      K3D_UNUSED(mods);
      auto& self = *static_cast<Display::Impl*>(glfwGetWindowUserPointer(w));
      if (self.listener) {
        self.listener->on_key(map_key(key), action != GLFW_RELEASE, action == GLFW_REPEAT);
      }
    });
  glfwSetCharCallback(
    win, +[](GLFWwindow* w, unsigned int codepoint) {
      auto& self = *static_cast<Display::Impl*>(glfwGetWindowUserPointer(w));
      if (self.listener) {
        self.listener->on_char(codepoint);
      }
    });

  return {in_place, create_t(), DisplayPtr{ctx}};
}

void Display::Deleter::operator()(Impl* ptr) const noexcept {
  glfwDestroyWindow(ptr->win);
  delete ptr;
}

void Display::poll_events() {
  k3d_assert(_impl, "Moved from Display");
  glfwPollEvents();
  if (!_impl->listener) {
    return;
  }

  // TODO: Add more joysticks
  if (!glfwJoystickPresent(GLFW_JOYSTICK_1) || !glfwJoystickIsGamepad(GLFW_JOYSTICK_1)) {
    if (_impl->gamepad_connected) {
      for (u32 i = 0; i < GAMEPAD_BUTTON_COUNT; ++i) {
        _impl->gamepad_buttons[i] = false;
        _impl->listener->on_gamepad_button(static_cast<GamepadButton>(i), false);
      }
      for (u32 i = 0; i < GAMEPAD_AXIS_COUNT; ++i) {
        _impl->gamepad_buttons[i] = 0.f;
        _impl->listener->on_gamepad_axis(static_cast<GamepadAxis>(i), 0.f);
      }
    }
    _impl->gamepad_connected = false;
    return;
  }

  GLFWgamepadstate state;
  if (!glfwGetGamepadState(GLFW_JOYSTICK_1, &state)) {
    return;
  }

  if (!_impl->gamepad_connected) {
    _impl->gamepad_connected = true;
    for (size_t i = 0; i < _impl->gamepad_buttons.size(); ++i) {
      _impl->gamepad_buttons[i] = state.buttons[i] == GLFW_PRESS;
    }
    for (size_t i = 0; i < _impl->gamepad_axes.size(); ++i) {
      _impl->gamepad_axes[i] = state.axes[i];
    }
    return;
  }

  for (size_t i = 0; i < _impl->gamepad_buttons.size(); ++i) {
    const bool pressed = state.buttons[i] == GLFW_PRESS;
    if (pressed != _impl->gamepad_buttons[i]) {
      _impl->gamepad_buttons[i] = pressed;
      _impl->listener->on_gamepad_button(static_cast<GamepadButton>(i), pressed);
    }
  }

  for (size_t i = 0; i < _impl->gamepad_axes.size(); ++i) {
    f32 value = state.axes[i];
    if (i == (size_t)GAMEPAD_AXIS_LEFT_TRIGGER || i == (size_t)GAMEPAD_AXIS_RIGHT_TRIGGER) {
      value = std::clamp((value + 1.f) * 0.5f, 0.f, 1.f);
    }
    if (std::abs(value - _impl->gamepad_axes[i]) > 0.001f) {
      _impl->gamepad_axes[i] = value;
      _impl->listener->on_gamepad_axis(static_cast<GamepadAxis>(i), value);
    }
  }
}

void Display::swap_buffers() {
  k3d_assert(_impl, "Moved from Display");
  glfwSwapBuffers(_impl->win);
}

void Display::set_swap_interval(u32 interval) {
  k3d_assert(_impl, "Moved from Display");
  glfwSwapInterval((int)interval);
}

bool Display::is_active() const {
  k3d_assert(_impl, "Moved from Display");
  return glfwGetWindowAttrib(_impl->win, GLFW_FOCUSED);
}

void Display::close() {
  k3d_assert(_impl, "Moved from Display");
  glfwSetWindowShouldClose(_impl->win, 1);
}

bool Display::should_close() const {
  k3d_assert(_impl, "Moved from Display");
  return glfwWindowShouldClose(_impl->win);
}

DisplaySize Display::fb_size() const {
  k3d_assert(_impl, "Moved from Display");
  int w, h;
  glfwGetFramebufferSize(_impl->win, &w, &h);
  return {(u32)w, (u32)h};
}

void Display::set_grabbed(bool grabbed) {
  k3d_assert(_impl, "Moved from Display");
  _impl->grabbed = grabbed;
  glfwSetInputMode(_impl->win, GLFW_CURSOR, grabbed ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
}

bool Display::is_grabbed() const {
  k3d_assert(_impl, "Moved from Display");
  return glfwGetInputMode(_impl->win, GLFW_CURSOR) == GLFW_CURSOR_DISABLED;
}

} // namespace k3d
