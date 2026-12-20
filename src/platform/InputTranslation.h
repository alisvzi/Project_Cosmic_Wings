#pragma once

#include "input/InputTypes.h"

#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_scancode.h>

namespace cw::platform {

/// Translates SDL scancodes to the SDL-free input::Key identifiers.
/// Returns false for keys the game does not bind (they are ignored).
bool translateKey(SDL_Scancode scancode, input::Key* out) noexcept;

/// Translates SDL gamepad buttons to input::GamepadButton.
bool translateGamepadButton(Uint8 sdlButton, input::GamepadButton* out) noexcept;

/// Translates SDL gamepad axes to input::GamepadAxis.
bool translateGamepadAxis(Uint8 sdlAxis, input::GamepadAxis* out) noexcept;

}  // namespace cw::platform
