#pragma once

#include "input/ActionMap.h"
#include "input/InputTypes.h"

#include <array>
#include <cstdint>
#include <unordered_map>

namespace cw::input {

/// Turns raw keyboard and gamepad state into one PlayerInput per player slot.
///
/// Every player only reads its own ActionMap and its own assigned gamepad,
/// so two players can act simultaneously without input cross-talk. Keyboard
/// and gamepad contributions are OR-ed per player, which supports keyboard +
/// controller combinations out of the box.
///
/// The class is SDL-free; the platform layer feeds it raw state through
/// setKey()/setGamepadButton()/setGamepadAxis() as SDL events arrive.
class InputRouter final {
public:
    static constexpr int kMaxPlayers = 2;
    static constexpr float kStickDeadzone = 0.25f;
    static constexpr float kStickFullRange = 0.95f;

    InputRouter();

    /// Restores default bindings/assignments and clears raw state.
    void reset();

    /// Clears raw device state and previous-frame edge state, keeping the
    /// configured bindings and gamepad assignments (e.g. on focus loss).
    void clearState() noexcept;

    // --- Raw device state (fed by the platform layer) ----------------------
    void setKey(Key key, bool down) noexcept;
    bool isKeyDown(Key key) const noexcept;

    void setGamepadConnected(int deviceId, bool connected) noexcept;
    void setGamepadButton(int deviceId, GamepadButton button, bool down) noexcept;
    void setGamepadAxis(int deviceId, GamepadAxis axis, float value) noexcept;

    // --- Configuration -----------------------------------------------------
    /// Assigns a gamepad device to a player slot (0 or 1); -1 removes it.
    /// A device can only be assigned to one player at a time.
    void assignGamepad(int playerIndex, int deviceId) noexcept;
    int gamepadFor(int playerIndex) const noexcept;
    int playerForGamepad(int deviceId) const noexcept;

    ActionMap& actionMap(int playerIndex) noexcept;
    const ActionMap& actionMap(int playerIndex) const noexcept;

    // --- Per-frame evaluation ----------------------------------------------
    /// Computes PlayerInput for both slots and derives pressed edges.
    void update() noexcept;

    const PlayerInput& input(int playerIndex) const noexcept;
    const std::array<PlayerInput, kMaxPlayers>& inputs() const noexcept { return inputs_; }

    /// Evaluates a slot from the current raw state without touching edges.
    PlayerInput sample(int playerIndex) const noexcept;

private:
    static bool validPlayer(int playerIndex) noexcept {
        return playerIndex >= 0 && playerIndex < kMaxPlayers;
    }
    bool actionDown(int playerIndex, PlayerAction action) const noexcept;

    std::array<ActionMap, kMaxPlayers> maps_;
    std::array<int, kMaxPlayers> gamepadAssignment_{-1, -1};
    std::array<bool, kKeyCount> keyDown_{};
    std::unordered_map<int, GamepadState> gamepads_;
    std::array<PlayerInput, kMaxPlayers> inputs_{};
    std::array<PlayerInput, kMaxPlayers> previous_{};
};

}  // namespace cw::input
