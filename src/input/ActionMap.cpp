#include "input/ActionMap.h"

#include <algorithm>

namespace cw::input {
namespace {

template <typename T>
void addUnique(std::vector<T>& values, T value) {
    if (std::find(values.begin(), values.end(), value) == values.end()) {
        values.push_back(value);
    }
}

template <typename T>
void removeValue(std::vector<T>& values, T value) {
    values.erase(std::remove(values.begin(), values.end(), value), values.end());
}

}  // namespace

ActionMap ActionMap::defaultsForPlayer(int playerIndex) {
    ActionMap map;
    if (playerIndex == 0) {
        map.setPrimaryKey(PlayerAction::Up, Key::W);
        map.setPrimaryKey(PlayerAction::Down, Key::S);
        map.setPrimaryKey(PlayerAction::Left, Key::A);
        map.setPrimaryKey(PlayerAction::Right, Key::D);
        map.setPrimaryKey(PlayerAction::Fire, Key::Space);
        map.setPrimaryKey(PlayerAction::Special, Key::LeftShift);
    } else {
        map.setPrimaryKey(PlayerAction::Up, Key::Up);
        map.setPrimaryKey(PlayerAction::Down, Key::Down);
        map.setPrimaryKey(PlayerAction::Left, Key::Left);
        map.setPrimaryKey(PlayerAction::Right, Key::Right);
        map.setPrimaryKey(PlayerAction::Fire, Key::Enter);
        map.setPrimaryKey(PlayerAction::Special, Key::RightShift);
    }

    // Shared gamepad defaults for both slots.
    map.setPrimaryGamepadButton(PlayerAction::Up, GamepadButton::DpadUp);
    map.setPrimaryGamepadButton(PlayerAction::Down, GamepadButton::DpadDown);
    map.setPrimaryGamepadButton(PlayerAction::Left, GamepadButton::DpadLeft);
    map.setPrimaryGamepadButton(PlayerAction::Right, GamepadButton::DpadRight);
    map.setPrimaryGamepadButton(PlayerAction::Fire, GamepadButton::South);
    map.setPrimaryGamepadButton(PlayerAction::Special, GamepadButton::East);
    return map;
}

void ActionMap::clear() noexcept {
    for (std::size_t i = 0; i < kActionCount; ++i) {
        keys_[i].clear();
        buttons_[i].clear();
    }
}

void ActionMap::bindKey(PlayerAction action, Key key) {
    if (key == Key::Unknown || key == Key::Count) {
        return;
    }
    addUnique(keys_[index(action)], key);
}

void ActionMap::setPrimaryKey(PlayerAction action, Key key) {
    auto& list = keys_[index(action)];
    list.clear();
    if (key != Key::Unknown && key != Key::Count) {
        list.push_back(key);
    }
}

void ActionMap::unbindKey(PlayerAction action, Key key) {
    removeValue(keys_[index(action)], key);
}

void ActionMap::bindGamepadButton(PlayerAction action, GamepadButton button) {
    if (button == GamepadButton::Count) {
        return;
    }
    addUnique(buttons_[index(action)], button);
}

void ActionMap::setPrimaryGamepadButton(PlayerAction action, GamepadButton button) {
    auto& list = buttons_[index(action)];
    list.clear();
    if (button != GamepadButton::Count) {
        list.push_back(button);
    }
}

void ActionMap::unbindGamepadButton(PlayerAction action, GamepadButton button) {
    removeValue(buttons_[index(action)], button);
}

void ActionMap::clearAction(PlayerAction action) noexcept {
    keys_[index(action)].clear();
    buttons_[index(action)].clear();
}

bool ActionMap::isKeyBound(PlayerAction action, Key key) const noexcept {
    const auto& list = keys_[index(action)];
    return std::find(list.begin(), list.end(), key) != list.end();
}

bool ActionMap::isGamepadButtonBound(PlayerAction action, GamepadButton button) const noexcept {
    const auto& list = buttons_[index(action)];
    return std::find(list.begin(), list.end(), button) != list.end();
}

const std::vector<Key>& ActionMap::keys(PlayerAction action) const noexcept {
    return keys_[index(action)];
}

const std::vector<GamepadButton>& ActionMap::gamepadButtons(PlayerAction action) const noexcept {
    return buttons_[index(action)];
}

}  // namespace cw::input
