#include "input/InputRouter.h"

#include <algorithm>
#include <cmath>

namespace cw::input {
namespace {

float applyDeadzone(float value) noexcept {
    const float magnitude = std::fabs(value);
    if (magnitude <= InputRouter::kStickDeadzone) {
        return 0.0f;
    }
    const float scaled =
        (magnitude - InputRouter::kStickDeadzone) /
        (InputRouter::kStickFullRange - InputRouter::kStickDeadzone);
    return std::copysign(std::clamp(scaled, 0.0f, 1.0f), value);
}

}  // namespace

InputRouter::InputRouter() {
    reset();
}

void InputRouter::reset() {
    maps_[0] = ActionMap::defaultsForPlayer(0);
    maps_[1] = ActionMap::defaultsForPlayer(1);
    gamepadAssignment_ = {-1, -1};
    clearState();
    gamepads_.clear();
}

void InputRouter::clearState() noexcept {
    keyDown_.fill(false);
    for (auto& state : gamepads_) {
        state.second = GamepadState{};
    }
    inputs_ = {};
    previous_ = {};
}

void InputRouter::setKey(Key key, bool down) noexcept {
    const auto index = static_cast<std::size_t>(key);
    if (index >= kKeyCount || key == Key::Unknown) {
        return;
    }
    keyDown_[index] = down;
}

bool InputRouter::isKeyDown(Key key) const noexcept {
    const auto index = static_cast<std::size_t>(key);
    if (index >= kKeyCount || key == Key::Unknown) {
        return false;
    }
    return keyDown_[index];
}

void InputRouter::setGamepadConnected(int deviceId, bool connected) noexcept {
    if (connected) {
        gamepads_.try_emplace(deviceId, GamepadState{});
        return;
    }
    gamepads_.erase(deviceId);
    for (int player = 0; player < kMaxPlayers; ++player) {
        if (gamepadAssignment_[player] == deviceId) {
            gamepadAssignment_[player] = -1;
        }
    }
}

void InputRouter::setGamepadButton(int deviceId, GamepadButton button, bool down) noexcept {
    if (button == GamepadButton::Count) {
        return;
    }
    auto it = gamepads_.find(deviceId);
    if (it == gamepads_.end()) {
        it = gamepads_.try_emplace(deviceId, GamepadState{}).first;
    }
    it->second.setDown(button, down);
}

void InputRouter::setGamepadAxis(int deviceId, GamepadAxis axis, float value) noexcept {
    if (axis == GamepadAxis::Count) {
        return;
    }
    auto it = gamepads_.find(deviceId);
    if (it == gamepads_.end()) {
        it = gamepads_.try_emplace(deviceId, GamepadState{}).first;
    }
    it->second.setAxis(axis, std::clamp(value, -1.0f, 1.0f));
}

void InputRouter::assignGamepad(int playerIndex, int deviceId) noexcept {
    if (!validPlayer(playerIndex)) {
        return;
    }
    if (deviceId >= 0) {
        // A device belongs to at most one player.
        for (int player = 0; player < kMaxPlayers; ++player) {
            if (player != playerIndex && gamepadAssignment_[player] == deviceId) {
                gamepadAssignment_[player] = -1;
            }
        }
        gamepads_.try_emplace(deviceId, GamepadState{});
    }
    gamepadAssignment_[playerIndex] = deviceId;
}

int InputRouter::gamepadFor(int playerIndex) const noexcept {
    return validPlayer(playerIndex) ? gamepadAssignment_[playerIndex] : -1;
}

int InputRouter::playerForGamepad(int deviceId) const noexcept {
    for (int player = 0; player < kMaxPlayers; ++player) {
        if (gamepadAssignment_[player] == deviceId) {
            return player;
        }
    }
    return -1;
}

ActionMap& InputRouter::actionMap(int playerIndex) noexcept {
    return maps_[validPlayer(playerIndex) ? playerIndex : 0];
}

const ActionMap& InputRouter::actionMap(int playerIndex) const noexcept {
    return maps_[validPlayer(playerIndex) ? playerIndex : 0];
}

bool InputRouter::actionDown(int playerIndex, PlayerAction action) const noexcept {
    const ActionMap& map = maps_[static_cast<std::size_t>(playerIndex)];
    for (Key key : map.keys(action)) {
        const auto index = static_cast<std::size_t>(key);
        if (index < kKeyCount && keyDown_[index]) {
            return true;
        }
    }

    const int deviceId = gamepadAssignment_[static_cast<std::size_t>(playerIndex)];
    if (deviceId >= 0) {
        const auto it = gamepads_.find(deviceId);
        if (it != gamepads_.end()) {
            for (GamepadButton button : map.gamepadButtons(action)) {
                if (it->second.isDown(button)) {
                    return true;
                }
            }
        }
    }
    return false;
}

PlayerInput InputRouter::sample(int playerIndex) const noexcept {
    PlayerInput result{};
    if (!validPlayer(playerIndex)) {
        return result;
    }

    float moveX = 0.0f;
    float moveY = 0.0f;

    if (actionDown(playerIndex, PlayerAction::Right)) moveX += 1.0f;
    if (actionDown(playerIndex, PlayerAction::Left)) moveX -= 1.0f;
    if (actionDown(playerIndex, PlayerAction::Up)) moveY += 1.0f;
    if (actionDown(playerIndex, PlayerAction::Down)) moveY -= 1.0f;

    // Analog left stick of the assigned gamepad (SDL Y axis points down,
    // world Y points up, hence the negation).
    const int deviceId = gamepadAssignment_[static_cast<std::size_t>(playerIndex)];
    if (deviceId >= 0) {
        const auto it = gamepads_.find(deviceId);
        if (it != gamepads_.end()) {
            moveX += applyDeadzone(it->second.leftStick.x);
            moveY -= applyDeadzone(it->second.leftStick.y);
        }
    }

    const float length = std::sqrt(moveX * moveX + moveY * moveY);
    if (length > 1.0f) {
        moveX /= length;
        moveY /= length;
    }
    result.move = {moveX, moveY};
    result.fire = actionDown(playerIndex, PlayerAction::Fire);
    result.special = actionDown(playerIndex, PlayerAction::Special);
    return result;
}

void InputRouter::update() noexcept {
    for (int player = 0; player < kMaxPlayers; ++player) {
        PlayerInput next = sample(player);
        const PlayerInput& prev = previous_[static_cast<std::size_t>(player)];
        next.firePressed = next.fire && !prev.fire;
        next.specialPressed = next.special && !prev.special;
        previous_[static_cast<std::size_t>(player)] = next;
        inputs_[static_cast<std::size_t>(player)] = next;
    }
}

const PlayerInput& InputRouter::input(int playerIndex) const noexcept {
    return inputs_[static_cast<std::size_t>(validPlayer(playerIndex) ? playerIndex : 0)];
}

}  // namespace cw::input
