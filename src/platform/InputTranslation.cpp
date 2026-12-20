#include "platform/InputTranslation.h"

namespace cw::platform {

bool translateKey(SDL_Scancode scancode, input::Key* out) noexcept {
    if (out == nullptr) {
        return false;
    }

    // Letters and digits are contiguous in SDL3's scancode layout.
    if (scancode >= SDL_SCANCODE_A && scancode <= SDL_SCANCODE_Z) {
        *out = static_cast<input::Key>(static_cast<int>(input::Key::A) +
                                       (scancode - SDL_SCANCODE_A));
        return true;
    }
    if (scancode >= SDL_SCANCODE_1 && scancode <= SDL_SCANCODE_9) {
        *out = static_cast<input::Key>(static_cast<int>(input::Key::Num1) +
                                       (scancode - SDL_SCANCODE_1));
        return true;
    }

    switch (scancode) {
        case SDL_SCANCODE_0: *out = input::Key::Num0; return true;
        case SDL_SCANCODE_UP: *out = input::Key::Up; return true;
        case SDL_SCANCODE_DOWN: *out = input::Key::Down; return true;
        case SDL_SCANCODE_LEFT: *out = input::Key::Left; return true;
        case SDL_SCANCODE_RIGHT: *out = input::Key::Right; return true;
        case SDL_SCANCODE_SPACE: *out = input::Key::Space; return true;
        case SDL_SCANCODE_RETURN: *out = input::Key::Enter; return true;
        case SDL_SCANCODE_LSHIFT: *out = input::Key::LeftShift; return true;
        case SDL_SCANCODE_RSHIFT: *out = input::Key::RightShift; return true;
        case SDL_SCANCODE_LCTRL: *out = input::Key::LeftCtrl; return true;
        case SDL_SCANCODE_RCTRL: *out = input::Key::RightCtrl; return true;
        case SDL_SCANCODE_LALT: *out = input::Key::LeftAlt; return true;
        case SDL_SCANCODE_RALT: *out = input::Key::RightAlt; return true;
        case SDL_SCANCODE_TAB: *out = input::Key::Tab; return true;
        case SDL_SCANCODE_BACKSPACE: *out = input::Key::Backspace; return true;
        case SDL_SCANCODE_ESCAPE: *out = input::Key::Escape; return true;
        case SDL_SCANCODE_MINUS: *out = input::Key::Minus; return true;
        case SDL_SCANCODE_EQUALS: *out = input::Key::Equals; return true;
        case SDL_SCANCODE_LEFTBRACKET: *out = input::Key::LeftBracket; return true;
        case SDL_SCANCODE_RIGHTBRACKET: *out = input::Key::RightBracket; return true;
        case SDL_SCANCODE_BACKSLASH: *out = input::Key::Backslash; return true;
        case SDL_SCANCODE_SEMICOLON: *out = input::Key::Semicolon; return true;
        case SDL_SCANCODE_APOSTROPHE: *out = input::Key::Apostrophe; return true;
        case SDL_SCANCODE_GRAVE: *out = input::Key::Grave; return true;
        case SDL_SCANCODE_COMMA: *out = input::Key::Comma; return true;
        case SDL_SCANCODE_PERIOD: *out = input::Key::Period; return true;
        case SDL_SCANCODE_SLASH: *out = input::Key::Slash; return true;
        default: return false;
    }
}

bool translateGamepadButton(Uint8 sdlButton, input::GamepadButton* out) noexcept {
    if (out == nullptr) {
        return false;
    }
    switch (sdlButton) {
        case SDL_GAMEPAD_BUTTON_SOUTH: *out = input::GamepadButton::South; return true;
        case SDL_GAMEPAD_BUTTON_EAST: *out = input::GamepadButton::East; return true;
        case SDL_GAMEPAD_BUTTON_WEST: *out = input::GamepadButton::West; return true;
        case SDL_GAMEPAD_BUTTON_NORTH: *out = input::GamepadButton::North; return true;
        case SDL_GAMEPAD_BUTTON_BACK: *out = input::GamepadButton::Back; return true;
        case SDL_GAMEPAD_BUTTON_GUIDE: *out = input::GamepadButton::Guide; return true;
        case SDL_GAMEPAD_BUTTON_START: *out = input::GamepadButton::Start; return true;
        case SDL_GAMEPAD_BUTTON_LEFT_STICK: *out = input::GamepadButton::LeftStick; return true;
        case SDL_GAMEPAD_BUTTON_RIGHT_STICK: *out = input::GamepadButton::RightStick; return true;
        case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: *out = input::GamepadButton::LeftShoulder; return true;
        case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: *out = input::GamepadButton::RightShoulder; return true;
        case SDL_GAMEPAD_BUTTON_DPAD_UP: *out = input::GamepadButton::DpadUp; return true;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN: *out = input::GamepadButton::DpadDown; return true;
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT: *out = input::GamepadButton::DpadLeft; return true;
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: *out = input::GamepadButton::DpadRight; return true;
        default: return false;
    }
}

bool translateGamepadAxis(Uint8 sdlAxis, input::GamepadAxis* out) noexcept {
    if (out == nullptr) {
        return false;
    }
    switch (sdlAxis) {
        case SDL_GAMEPAD_AXIS_LEFTX: *out = input::GamepadAxis::LeftX; return true;
        case SDL_GAMEPAD_AXIS_LEFTY: *out = input::GamepadAxis::LeftY; return true;
        case SDL_GAMEPAD_AXIS_RIGHTX: *out = input::GamepadAxis::RightX; return true;
        case SDL_GAMEPAD_AXIS_RIGHTY: *out = input::GamepadAxis::RightY; return true;
        case SDL_GAMEPAD_AXIS_LEFT_TRIGGER: *out = input::GamepadAxis::TriggerLeft; return true;
        case SDL_GAMEPAD_AXIS_RIGHT_TRIGGER: *out = input::GamepadAxis::TriggerRight; return true;
        default: return false;
    }
}

}  // namespace cw::platform
