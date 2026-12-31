#include <SDL2/SDL_keyboard.h>
#include <kappa3d/platform/display.hpp>

#include "../internal.hpp"
#include <kappa3d/util/logger.hpp>

#include <SDL2/SDL.h>
#include <SDL2/SDL_video.h>

#include <algorithm>

namespace k3d {

struct Display::Impl {
  SDL_Window* win;
  SDL_GLContext gl_context;
  SDL_GameController* controller;
  DisplayMode mode;
  NullRef<IDisplayListener> listener;
  f64 cursor_x = 0.0;
  f64 cursor_y = 0.0;
  u64 last_perf_counter = 0;
  i64 touch_finger = -1;
  bool grabbed = false;
  bool should_close = false;
  bool active = true;
  bool touch_active = false;
  bool touch_left_pressed = false;
};

DisplayExpect<void> Display::init_library(NullRef<ILogger> logger) {
  SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
  SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
  SDL_SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "0");

  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
    k3d_error("Failed to initialize SDL2: {}", SDL_GetError());
    return unexpected(DisplayError::LibaryInitFailed);
  }
  return {};
}

void Display::destroy_library() {
  SDL_Quit();
}

void* Display::proc_address_func() {
  return reinterpret_cast<void*>(&SDL_GL_GetProcAddress);
}

namespace {

SDL_GameController* connected_controller() {
  SDL_GameController* controller = nullptr;
  for (int i = 0; i < SDL_NumJoysticks(); ++i) {
    if (SDL_IsGameController(i)) {
      controller = SDL_GameControllerOpen(i);
      if (controller) {
        break;
      }
    }
  }
  return controller;
}

} // namespace

DisplayExpect<Display> Display::create(const char* title, u32 width, u32 height, bool fullscreen,
                                       RendererBackend renderer,
                                       NullRef<IDisplayListener> listener,
                                       NullRef<ILogger> logger) {
  K3D_UNUSED(renderer); // TODO: create context based on this

  DisplayMode display_mode;
  display_mode.can_fullscreen = true;
#ifdef __SWITCH__
  display_mode.width = 1280;
  display_mode.height = 720;
#endif
  SDL_DisplayMode dm;
  if (SDL_GetDesktopDisplayMode(0, &dm) != 0) {
    return unexpected(DisplayError::NoMonitor);
  }
  display_mode.width = dm.w;
  display_mode.height = dm.h;
  display_mode.freq = dm.refresh_rate > 0 ? dm.refresh_rate : 60;
  display_mode.bpp = SDL_BITSPERPIXEL(dm.format);

  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
  SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

  Uint32 flags =
    SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
  if (fullscreen && display_mode.can_fullscreen) {
    flags |= SDL_WINDOW_FULLSCREEN;
  }
  auto* win =
    SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height, flags);
  if (!win) {
    k3d_error("Failed to create SDL2 window: {}", SDL_GetError());
    return unexpected(DisplayError::WindowCreationFailed);
  }

  auto* gl_context = SDL_GL_CreateContext(win);
  if (!gl_context) {
    SDL_DestroyWindow(win);
    k3d_error("Failed to create SDL2 OpenGL context: {}", SDL_GetError());
    return unexpected(DisplayError::ContextCreationFailed);
  }

  SDL_GL_MakeCurrent(win, gl_context);
  SDL_StartTextInput();
  auto* controller = connected_controller();

  DisplayExpect<Display> ret{
    in_place, create_t(),
    DisplayPtr{new Display::Impl(win, gl_context, controller, display_mode, listener)}};
  ret->poll_events();
  return ret;
}

void Display::Deleter::operator()(Impl* ptr) const noexcept {
  SDL_DestroyWindow(ptr->win);
  delete ptr;
}

namespace {

InputKey map_scancode(SDL_Scancode code) {
  switch (code) {
    case SDL_SCANCODE_0:
      return KEY_0;
    case SDL_SCANCODE_1:
      return KEY_1;
    case SDL_SCANCODE_2:
      return KEY_2;
    case SDL_SCANCODE_3:
      return KEY_3;
    case SDL_SCANCODE_4:
      return KEY_4;
    case SDL_SCANCODE_5:
      return KEY_5;
    case SDL_SCANCODE_6:
      return KEY_6;
    case SDL_SCANCODE_7:
      return KEY_7;
    case SDL_SCANCODE_8:
      return KEY_8;
    case SDL_SCANCODE_9:
      return KEY_9;
    case SDL_SCANCODE_A:
      return KEY_A;
    case SDL_SCANCODE_B:
      return KEY_B;
    case SDL_SCANCODE_C:
      return KEY_C;
    case SDL_SCANCODE_D:
      return KEY_D;
    case SDL_SCANCODE_E:
      return KEY_E;
    case SDL_SCANCODE_F:
      return KEY_F;
    case SDL_SCANCODE_G:
      return KEY_G;
    case SDL_SCANCODE_H:
      return KEY_H;
    case SDL_SCANCODE_I:
      return KEY_I;
    case SDL_SCANCODE_J:
      return KEY_J;
    case SDL_SCANCODE_K:
      return KEY_K;
    case SDL_SCANCODE_L:
      return KEY_L;
    case SDL_SCANCODE_M:
      return KEY_M;
    case SDL_SCANCODE_N:
      return KEY_N;
    case SDL_SCANCODE_O:
      return KEY_O;
    case SDL_SCANCODE_P:
      return KEY_P;
    case SDL_SCANCODE_Q:
      return KEY_Q;
    case SDL_SCANCODE_R:
      return KEY_R;
    case SDL_SCANCODE_S:
      return KEY_S;
    case SDL_SCANCODE_T:
      return KEY_T;
    case SDL_SCANCODE_U:
      return KEY_U;
    case SDL_SCANCODE_V:
      return KEY_V;
    case SDL_SCANCODE_W:
      return KEY_W;
    case SDL_SCANCODE_X:
      return KEY_X;
    case SDL_SCANCODE_Y:
      return KEY_Y;
    case SDL_SCANCODE_Z:
      return KEY_Z;
    case SDL_SCANCODE_ESCAPE:
      return KEY_ESCAPE;
    case SDL_SCANCODE_RETURN:
      return KEY_RETURN;
    case SDL_SCANCODE_BACKSPACE:
      return KEY_BACK;
    case SDL_SCANCODE_TAB:
      return KEY_TAB;
    case SDL_SCANCODE_SPACE:
      return KEY_SPACE;
    case SDL_SCANCODE_MINUS:
      return KEY_MINUS;
    case SDL_SCANCODE_EQUALS:
      return KEY_EQUALS;
    case SDL_SCANCODE_LEFTBRACKET:
      return KEY_LBRACKET;
    case SDL_SCANCODE_RIGHTBRACKET:
      return KEY_RBRACKET;
    case SDL_SCANCODE_BACKSLASH:
      return KEY_BACKSLASH;
    case SDL_SCANCODE_SEMICOLON:
      return KEY_SEMICOLON;
    case SDL_SCANCODE_APOSTROPHE:
      return KEY_APOSTROPHE;
    case SDL_SCANCODE_GRAVE:
      return KEY_GRAVE;
    case SDL_SCANCODE_COMMA:
      return KEY_COMMA;
    case SDL_SCANCODE_PERIOD:
      return KEY_PERIOD;
    case SDL_SCANCODE_SLASH:
      return KEY_SLASH;
    case SDL_SCANCODE_LSHIFT:
      return KEY_LSHIFT;
    case SDL_SCANCODE_RSHIFT:
      return KEY_RSHIFT;
    case SDL_SCANCODE_LCTRL:
      return KEY_LCONTROL;
    case SDL_SCANCODE_LALT:
      return KEY_LMENU;
    case SDL_SCANCODE_CAPSLOCK:
      return KEY_CAPITAL;
    case SDL_SCANCODE_F1:
      return KEY_F1;
    case SDL_SCANCODE_F2:
      return KEY_F2;
    case SDL_SCANCODE_F3:
      return KEY_F3;
    case SDL_SCANCODE_F4:
      return KEY_F4;
    case SDL_SCANCODE_F5:
      return KEY_F5;
    case SDL_SCANCODE_F6:
      return KEY_F6;
    case SDL_SCANCODE_F7:
      return KEY_F7;
    case SDL_SCANCODE_F8:
      return KEY_F8;
    case SDL_SCANCODE_F9:
      return KEY_F9;
    case SDL_SCANCODE_F10:
      return KEY_F10;
    case SDL_SCANCODE_F11:
      return KEY_F11;
    case SDL_SCANCODE_F12:
      return KEY_F12;
    case SDL_SCANCODE_UP:
      return KEY_UP;
    case SDL_SCANCODE_LEFT:
      return KEY_LEFT;
    case SDL_SCANCODE_RIGHT:
      return KEY_RIGHT;
    case SDL_SCANCODE_DOWN:
      return KEY_DOWN;
    default:
      return KEY_NONE;
  }
}

MouseButton map_button(Uint8 button) {
  switch (button) {
    case SDL_BUTTON_LEFT:
      return MOUSE_BUTTON_LEFT;
    case SDL_BUTTON_RIGHT:
      return MOUSE_BUTTON_RIGHT;
    case SDL_BUTTON_MIDDLE:
      return MOUSE_BUTTON_MIDDLE;
    default:
      return MOUSE_BUTTON_NONE;
  }
}

Option<GamepadButton> map_gamepad_button(SDL_GameControllerButton button) {
  switch (button) {
    case SDL_CONTROLLER_BUTTON_A:
      return GAMEPAD_BUTTON_A;
    case SDL_CONTROLLER_BUTTON_B:
      return GAMEPAD_BUTTON_B;
    case SDL_CONTROLLER_BUTTON_X:
      return GAMEPAD_BUTTON_X;
    case SDL_CONTROLLER_BUTTON_Y:
      return GAMEPAD_BUTTON_Y;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
      return GAMEPAD_BUTTON_LB;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
      return GAMEPAD_BUTTON_RB;
    case SDL_CONTROLLER_BUTTON_BACK:
      return GAMEPAD_BUTTON_BACK;
    case SDL_CONTROLLER_BUTTON_START:
      return GAMEPAD_BUTTON_START;
    case SDL_CONTROLLER_BUTTON_GUIDE:
      return GAMEPAD_BUTTON_GUIDE;
    case SDL_CONTROLLER_BUTTON_LEFTSTICK:
      return GAMEPAD_BUTTON_LSTICK;
    case SDL_CONTROLLER_BUTTON_RIGHTSTICK:
      return GAMEPAD_BUTTON_RSTICK;
    case SDL_CONTROLLER_BUTTON_DPAD_UP:
      return GAMEPAD_BUTTON_DPAD_UP;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
      return GAMEPAD_BUTTON_DPAD_RIGHT;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
      return GAMEPAD_BUTTON_DPAD_DOWN;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
      return GAMEPAD_BUTTON_DPAD_LEFT;
    default:
      return nullopt;
  }
}

Option<GamepadAxis> map_gamepad_axis(SDL_GameControllerAxis axis) {
  switch (axis) {
    case SDL_CONTROLLER_AXIS_LEFTX:
      return GAMEPAD_AXIS_LEFT_X;
    case SDL_CONTROLLER_AXIS_LEFTY:
      return GAMEPAD_AXIS_LEFT_Y;
    case SDL_CONTROLLER_AXIS_RIGHTX:
      return GAMEPAD_AXIS_RIGHT_X;
    case SDL_CONTROLLER_AXIS_RIGHTY:
      return GAMEPAD_AXIS_RIGHT_Y;
    case SDL_CONTROLLER_AXIS_TRIGGERLEFT:
      return GAMEPAD_AXIS_LEFT_TRIGGER;
    case SDL_CONTROLLER_AXIS_TRIGGERRIGHT:
      return GAMEPAD_AXIS_RIGHT_TRIGGER;
    default:
      return nullopt;
  }
}

} // namespace

void Display::poll_events() {
  k3d_assert(_impl, "Moved from Display");

  auto [fb_w, fb_h] = fb_size();
  if (fb_w == 0) {
    fb_w = _impl->mode.width;
  }
  if (fb_h == 0) {
    fb_h = _impl->mode.height;
  }

  SDL_Event ev;
  while (SDL_PollEvent(&ev)) {
    switch (ev.type) {
      case SDL_QUIT: {
        _impl->should_close = true;
      } break;
      case SDL_WINDOWEVENT: {
        if (ev.window.event == SDL_WINDOWEVENT_RESIZED ||
            ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
            ev.window.event == SDL_WINDOWEVENT_MAXIMIZED ||
            ev.window.event == SDL_WINDOWEVENT_RESTORED) {
          int w = 0, h = 0;
          SDL_GL_GetDrawableSize(_impl->win, &w, &h);
          if (w <= 0 || h <= 0) {
            w = ev.window.data1;
            h = ev.window.data2;
          }
          if (w <= 0 || h <= 0) {
            SDL_GetWindowSize(_impl->win, &w, &h);
          }
          if (w > 0 && h > 0 && _impl->listener) {
            _impl->listener->on_fb_resize(w, h);
          }
        } else if (ev.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) {
          _impl->active = true;
        } else if (ev.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
          _impl->active = false;
        }
      } break;
      case SDL_MOUSEBUTTONDOWN:
        [[fallthrough]];
      case SDL_MOUSEBUTTONUP: {
        const auto butt = map_button(ev.button.button);
        if (_impl->listener) {
          _impl->listener->on_mouse_button(butt, ev.button.state == SDL_PRESSED);
        }
      } break;
      case SDL_MOUSEMOTION: {
        if (_impl->listener) {
          if (_impl->grabbed) {
            _impl->cursor_x += (f64)ev.motion.xrel;
            _impl->cursor_y += (f64)ev.motion.yrel;
          } else {
            _impl->cursor_x = (f64)ev.motion.x;
            _impl->cursor_y = (f64)ev.motion.y;
          }
          _impl->listener->on_cursor_pos(_impl->cursor_x, _impl->cursor_y);
        }
      } break;
      case SDL_MOUSEWHEEL: {
        if (_impl->listener) {
          _impl->listener->on_scroll((f64)ev.wheel.y);
        }
      } break;
      case SDL_KEYDOWN:
        [[fallthrough]];
      case SDL_KEYUP: {
        const auto key = map_scancode(ev.key.keysym.scancode);
        if (_impl->listener) {
          _impl->listener->on_key(key, ev.key.state == SDL_PRESSED, ev.key.repeat != 0);
        }
      } break;
      case SDL_TEXTINPUT: {
        if (_impl->listener) {
          for (const char* p = ev.text.text; *p; ++p) {
            _impl->listener->on_char((u32)(u8)*p);
          }
        }
      } break;
      case SDL_CONTROLLERDEVICEADDED: {
        if (!_impl->controller && SDL_IsGameController(ev.cdevice.which)) {
          _impl->controller = SDL_GameControllerOpen(ev.cdevice.which);
        }
      } break;
      case SDL_CONTROLLERDEVICEREMOVED: {
        if (_impl->controller) {
          SDL_Joystick* joy = SDL_GameControllerGetJoystick(_impl->controller);
          if (joy && SDL_JoystickInstanceID(joy) == ev.cdevice.which) {
            SDL_GameControllerClose(_impl->controller);
            _impl->controller = connected_controller();
          }
        }
      } break;
      case SDL_CONTROLLERBUTTONDOWN:
        [[fallthrough]];
      case SDL_CONTROLLERBUTTONUP: {
        const auto butt =
          map_gamepad_button(static_cast<SDL_GameControllerButton>(ev.cbutton.button));
        if (butt && _impl->listener) {
          _impl->listener->on_gamepad_button(*butt, ev.cbutton.state == SDL_PRESSED);
        }
      } break;
      case SDL_CONTROLLERAXISMOTION: {
        const auto axis = map_gamepad_axis(static_cast<SDL_GameControllerAxis>(ev.caxis.axis));
        if (axis && _impl->listener) {
          f32 value = static_cast<f32>(ev.caxis.value) / 32767.f;
          if (*axis == GAMEPAD_AXIS_LEFT_TRIGGER || *axis == GAMEPAD_AXIS_RIGHT_TRIGGER) {
            value = std::clamp(value, 0.f, 1.f);
          }
          _impl->listener->on_gamepad_axis(*axis, value);
        }
      } break;
      case SDL_FINGERDOWN: {
        if (!_impl->touch_active) {
          _impl->touch_active = true;
          _impl->touch_finger = ev.tfinger.fingerId;
          if (_impl->grabbed) {
            if (_impl->listener) {
              _impl->listener->on_cursor_pos(_impl->cursor_x, _impl->cursor_y);
            }
          } else {
            _impl->cursor_x = (f64)ev.tfinger.x * (f64)fb_w;
            _impl->cursor_y = (f64)ev.tfinger.y * (f64)fb_h;
            if (_impl->listener) {
              _impl->listener->on_cursor_pos(_impl->cursor_x, _impl->cursor_y);
              _impl->touch_left_pressed = true;
              _impl->listener->on_mouse_button(MOUSE_BUTTON_LEFT, true);
            }
          }
        }
      } break;
      case SDL_FINGERMOTION: {
        if (_impl->touch_active && ev.tfinger.fingerId == _impl->touch_finger && _impl->listener) {
          if (_impl->grabbed) {
            _impl->cursor_x += (f64)ev.tfinger.dx * (f64)fb_w;
            _impl->cursor_y += (f64)ev.tfinger.dy * (f64)fb_h;
          } else {
            _impl->cursor_x = (f64)ev.tfinger.x * (f64)fb_w;
            _impl->cursor_y = (f64)ev.tfinger.y * (f64)fb_h;
          }
          _impl->listener->on_cursor_pos(_impl->cursor_x, _impl->cursor_y);
        }
      } break;
      case SDL_FINGERUP: {
        if (_impl->touch_active && ev.tfinger.fingerId == _impl->touch_finger) {
          _impl->touch_active = false;
          if (!_impl->grabbed && _impl->listener) {
            _impl->cursor_x = (f64)ev.tfinger.x * (f64)fb_w;
            _impl->cursor_y = (f64)ev.tfinger.y * (f64)fb_h;
            _impl->listener->on_cursor_pos(_impl->cursor_x, _impl->cursor_y);
          }
          if (_impl->touch_left_pressed) {
            _impl->touch_left_pressed = false;
            if (_impl->listener) {
              _impl->listener->on_mouse_button(MOUSE_BUTTON_LEFT, false);
            }
          }
        }
      } break;
    }
  }

  const u64 now = SDL_GetPerformanceCounter();
  const u64 freq = SDL_GetPerformanceFrequency();
  f64 dt = 1.0 / 60.0;
  if (_impl->last_perf_counter != 0 && freq > 0) {
    dt = std::clamp((f64)(now - _impl->last_perf_counter) / (f64)freq, 0.0, 0.1);
  }
  _impl->last_perf_counter = now;

  static constexpr f64 STICK_DEADZONE = 0.15;
  static constexpr f64 STICK_CURSOR_SPEED = 750.0;
  if (_impl->controller && _impl->listener) {
    const f64 rx =
      (f64)SDL_GameControllerGetAxis(_impl->controller, SDL_CONTROLLER_AXIS_RIGHTX) / 32767.0;
    const f64 ry =
      (f64)SDL_GameControllerGetAxis(_impl->controller, SDL_CONTROLLER_AXIS_RIGHTY) / 32767.0;
    const f64 mag = std::hypot(rx, ry);
    if (mag > STICK_DEADZONE) {
      const f64 norm = std::min((mag - STICK_DEADZONE) / (1.0 - STICK_DEADZONE), 1.0);
      const f64 speed = norm * (0.35 + 0.65 * norm) * STICK_CURSOR_SPEED * dt;
      _impl->cursor_x += (rx / mag) * speed;
      _impl->cursor_y += (ry / mag) * speed;
      if (!_impl->grabbed) {
        _impl->cursor_x = std::clamp(_impl->cursor_x, 0.0, (f64)(fb_w - 1));
        _impl->cursor_y = std::clamp(_impl->cursor_y, 0.0, (f64)(fb_h - 1));
      }
      _impl->listener->on_cursor_pos(_impl->cursor_x, _impl->cursor_y);
    }
  }
}

void Display::swap_buffers() {
  k3d_assert(_impl, "Moved from Display");
  SDL_GL_SwapWindow(_impl->win);
}

bool Display::is_active() const {
  k3d_assert(_impl, "Moved from Display");
  return (SDL_GetWindowFlags(_impl->win) & SDL_WINDOW_INPUT_FOCUS) != 0;
}

void Display::close() {
  k3d_assert(_impl, "Moved from Display");
  _impl->should_close = true;
}

bool Display::should_close() const {
  k3d_assert(_impl, "Moved from Display");
  return _impl->should_close;
}

DisplaySize Display::fb_size() const {
  k3d_assert(_impl, "Moved from Display");
  int w = 0, h = 0;
  SDL_GL_GetDrawableSize(_impl->win, &w, &h);
  if (w <= 0 || h <= 0) {
    SDL_GetWindowSize(_impl->win, &w, &h);
  }
  return {(u32)w, (u32)h};
}

void Display::set_grabbed(bool grabbed) {
  k3d_assert(_impl, "Moved from Display");
  _impl->grabbed = grabbed;
  SDL_SetRelativeMouseMode(grabbed ? SDL_TRUE : SDL_FALSE);
  if (grabbed) {
    _impl->touch_active = false;
    if (_impl->touch_left_pressed) {
      _impl->touch_left_pressed = false;
      if (_impl->listener) {
        _impl->listener->on_mouse_button(MOUSE_BUTTON_LEFT, false);
      }
    }
  } else {
    auto [w, h] = fb_size();
    if (w > 0 && h > 0) {
      _impl->cursor_x = (f64)w * 0.5;
      _impl->cursor_y = (f64)h * 0.5;
      if (_impl->listener) {
        _impl->listener->on_cursor_pos(_impl->cursor_x, _impl->cursor_y);
      }
    }
  }
}

bool Display::is_grabbed() const {
  k3d_assert(_impl, "Moved from Display");
  return _impl->grabbed;
}

} // namespace k3d
