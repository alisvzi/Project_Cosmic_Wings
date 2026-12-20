#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

#include <glm/glm.hpp>

namespace cw::input {

/// Portable key identifiers. The platform layer translates SDL scancodes to
/// these values so the input module never includes SDL3 headers.
enum class Key : std::uint16_t {
    Unknown = 0,
    A,
    B,
    C,
    D,
    E,
    F,
    G,
    H,
    I,
    J,
    K,
    L,
    M,
    N,
    O,
    P,
    Q,
    R,
    S,
    T,
    U,
    V,
    W,
    X,
    Y,
    Z,
    Num0,
    Num1,
    Num2,
    Num3,
    Num4,
    Num5,
    Num6,
    Num7,
    Num8,
    Num9,
    Up,
    Down,
    Left,
    Right,
    Space,
    Enter,
    LeftShift,
    RightShift,
    LeftCtrl,
    RightCtrl,
    LeftAlt,
    RightAlt,
    Tab,
    Backspace,
    Escape,
    Minus,
    Equals,
    LeftBracket,
    RightBracket,
    Backslash,
    Semicolon,
    Apostrophe,
    Grave,
    Comma,
    Period,
    Slash,
    Count,
};

inline constexpr std::size_t kKeyCount = static_cast<std::size_t>(Key::Count);

/// Human-readable key name (for logs, settings UI and diagnostics).
const char* keyName(Key key) noexcept;

/// Portable gamepad buttons (SDL3 layout naming).
enum class GamepadButton : std::uint16_t {
    South = 0,
    East,
    West,
    North,
    Back,
    Guide,
    Start,
    LeftStick,
    RightStick,
    LeftShoulder,
    RightShoulder,
    DpadUp,
    DpadDown,
    DpadLeft,
    DpadRight,
    Count,
};

inline constexpr std::size_t kGamepadButtonCount = static_cast<std::size_t>(GamepadButton::Count);

/// Gamepad axes. Values are normalised to [-1, 1]; trigger axes use [0, 1].
enum class GamepadAxis : std::uint16_t {
    LeftX = 0,
    LeftY,
    RightX,
    RightY,
    TriggerLeft,
    TriggerRight,
    Count,
};

inline constexpr std::size_t kGamepadAxisCount = static_cast<std::size_t>(GamepadAxis::Count);

/// Per-device gamepad snapshot.
struct GamepadState {
    std::uint32_t buttons = 0;
    glm::vec2 leftStick{0.0f, 0.0f};
    glm::vec2 rightStick{0.0f, 0.0f};
    float triggerLeft = 0.0f;
    float triggerRight = 0.0f;

    bool isDown(GamepadButton button) const noexcept {
        const auto bit = static_cast<std::uint32_t>(button);
        return bit < 32u && (buttons & (1u << bit)) != 0u;
    }
    void setDown(GamepadButton button, bool down) noexcept {
        const auto bit = static_cast<std::uint32_t>(button);
        if (bit >= 32u) {
            return;
        }
        if (down) {
            buttons |= (1u << bit);
        } else {
            buttons &= ~(1u << bit);
        }
    }
    float axis(GamepadAxis axisId) const noexcept {
        switch (axisId) {
            case GamepadAxis::LeftX: return leftStick.x;
            case GamepadAxis::LeftY: return leftStick.y;
            case GamepadAxis::RightX: return rightStick.x;
            case GamepadAxis::RightY: return rightStick.y;
            case GamepadAxis::TriggerLeft: return triggerLeft;
            case GamepadAxis::TriggerRight: return triggerRight;
            default: return 0.0f;
        }
    }
    void setAxis(GamepadAxis axisId, float value) noexcept {
        switch (axisId) {
            case GamepadAxis::LeftX: leftStick.x = value; break;
            case GamepadAxis::LeftY: leftStick.y = value; break;
            case GamepadAxis::RightX: rightStick.x = value; break;
            case GamepadAxis::RightY: rightStick.y = value; break;
            case GamepadAxis::TriggerLeft: triggerLeft = value; break;
            case GamepadAxis::TriggerRight: triggerRight = value; break;
            default: break;
        }
    }
};

/// Gameplay actions every player can trigger. One shared enumeration serves
/// both player slots; bindings live in per-player ActionMap instances.
enum class PlayerAction : std::uint16_t {
    Up = 0,
    Down,
    Left,
    Right,
    Fire,
    Special,
    Count,
};

inline constexpr std::size_t kActionCount = static_cast<std::size_t>(PlayerAction::Count);

/// One frame of resolved player intent. Gameplay consumes only this struct;
/// it never reads raw devices, so both players stay completely independent.
struct PlayerInput {
    /// Movement direction in world space (Y up). Length is clamped to 1.
    glm::vec2 move{0.0f, 0.0f};
    bool fire = false;
    bool firePressed = false;  // true only on the frame fire went down
    bool special = false;
    bool specialPressed = false;  // true only on the frame special went down

    void clearEdges() noexcept {
        firePressed = false;
        specialPressed = false;
    }
};

/// Returns the action name used in diagnostics ("Up", "Fire", ...).
const char* actionName(PlayerAction action) noexcept;

}  // namespace cw::input
