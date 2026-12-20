#pragma once

#include "input/InputTypes.h"

#include <array>
#include <vector>

namespace cw::input {

/// Remappable action bindings for one player. Each action can hold several
/// keyboard keys and several gamepad buttons. The assigned gamepad's left
/// stick always contributes to movement (see InputRouter).
class ActionMap final {
public:
    ActionMap() = default;

    /// Default bindings: Player 1 = WASD / Space / Left Shift,
    /// Player 2 = Arrow keys / Enter / Right Shift. Gamepad defaults are the
    /// same for both slots: D-pad move, South fire, East special.
    static ActionMap defaultsForPlayer(int playerIndex);

    void clear() noexcept;

    /// Adds a key binding to the action (ignored when already bound).
    void bindKey(PlayerAction action, Key key);
    /// Replaces every key binding of the action with this single key.
    void setPrimaryKey(PlayerAction action, Key key);
    void unbindKey(PlayerAction action, Key key);

    /// Adds a gamepad button binding to the action (ignored when already bound).
    void bindGamepadButton(PlayerAction action, GamepadButton button);
    /// Replaces every gamepad binding of the action with this single button.
    void setPrimaryGamepadButton(PlayerAction action, GamepadButton button);
    void unbindGamepadButton(PlayerAction action, GamepadButton button);

    void clearAction(PlayerAction action) noexcept;

    bool isKeyBound(PlayerAction action, Key key) const noexcept;
    bool isGamepadButtonBound(PlayerAction action, GamepadButton button) const noexcept;

    const std::vector<Key>& keys(PlayerAction action) const noexcept;
    const std::vector<GamepadButton>& gamepadButtons(PlayerAction action) const noexcept;

private:
    static std::size_t index(PlayerAction action) noexcept {
        return static_cast<std::size_t>(action);
    }

    std::array<std::vector<Key>, kActionCount> keys_;
    std::array<std::vector<GamepadButton>, kActionCount> buttons_;
};

}  // namespace cw::input
