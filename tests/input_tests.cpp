#include <gtest/gtest.h>

#include "input/ActionMap.h"
#include "input/InputRouter.h"

#include <cmath>

using namespace cw::input;

namespace {

void press(InputRouter& router, Key key, bool down = true) {
    router.setKey(key, down);
}

}  // namespace

TEST(ActionMap, DefaultBindingsMatchDesign) {
    const ActionMap p1 = ActionMap::defaultsForPlayer(0);
    EXPECT_TRUE(p1.isKeyBound(PlayerAction::Up, Key::W));
    EXPECT_TRUE(p1.isKeyBound(PlayerAction::Down, Key::S));
    EXPECT_TRUE(p1.isKeyBound(PlayerAction::Left, Key::A));
    EXPECT_TRUE(p1.isKeyBound(PlayerAction::Right, Key::D));
    EXPECT_TRUE(p1.isKeyBound(PlayerAction::Fire, Key::Space));
    EXPECT_TRUE(p1.isKeyBound(PlayerAction::Special, Key::LeftShift));
    EXPECT_FALSE(p1.isKeyBound(PlayerAction::Fire, Key::Enter));

    const ActionMap p2 = ActionMap::defaultsForPlayer(1);
    EXPECT_TRUE(p2.isKeyBound(PlayerAction::Up, Key::Up));
    EXPECT_TRUE(p2.isKeyBound(PlayerAction::Down, Key::Down));
    EXPECT_TRUE(p2.isKeyBound(PlayerAction::Left, Key::Left));
    EXPECT_TRUE(p2.isKeyBound(PlayerAction::Right, Key::Right));
    EXPECT_TRUE(p2.isKeyBound(PlayerAction::Fire, Key::Enter));
    EXPECT_TRUE(p2.isKeyBound(PlayerAction::Special, Key::RightShift));
    EXPECT_FALSE(p2.isKeyBound(PlayerAction::Fire, Key::Space));

    // Gamepad defaults are shared by both slots.
    for (int slot = 0; slot < 2; ++slot) {
        const ActionMap map = ActionMap::defaultsForPlayer(slot);
        EXPECT_TRUE(map.isGamepadButtonBound(PlayerAction::Fire, GamepadButton::South));
        EXPECT_TRUE(map.isGamepadButtonBound(PlayerAction::Special, GamepadButton::East));
        EXPECT_TRUE(map.isGamepadButtonBound(PlayerAction::Up, GamepadButton::DpadUp));
    }
}

TEST(InputRouter, KeyboardPlayersActSimultaneouslyWithoutCrossTalk) {
    InputRouter router;

    // Player 1: W + Space. Player 2: Left + Enter. Both held together.
    press(router, Key::W);
    press(router, Key::Space);
    press(router, Key::Left);
    press(router, Key::Enter);
    router.update();

    const PlayerInput& p1 = router.input(0);
    const PlayerInput& p2 = router.input(1);

    EXPECT_FLOAT_EQ(p1.move.x, 0.0f);
    EXPECT_FLOAT_EQ(p1.move.y, 1.0f);
    EXPECT_TRUE(p1.fire);
    EXPECT_FALSE(p1.special);

    EXPECT_FLOAT_EQ(p2.move.x, -1.0f);
    EXPECT_FLOAT_EQ(p2.move.y, 0.0f);
    EXPECT_TRUE(p2.fire);
    EXPECT_FALSE(p2.special);

    // Opposite vertical directions must not cancel across players.
    press(router, Key::S);       // Player 1 down (plus W -> cancels for P1)
    press(router, Key::Up);      // Player 2 up (plus Left -> diagonal for P2)
    router.update();
    EXPECT_FLOAT_EQ(router.input(0).move.y, 0.0f);
    EXPECT_NEAR(router.input(1).move.x, -std::sqrt(0.5f), 1.0e-5f);
    EXPECT_NEAR(router.input(1).move.y, std::sqrt(0.5f), 1.0e-5f);
    EXPECT_FLOAT_EQ(router.input(0).move.x, 0.0f);
}

TEST(InputRouter, OnlyOwnKeysAffectEachPlayer) {
    InputRouter router;
    press(router, Key::D);  // Player 1 only
    router.update();
    EXPECT_FLOAT_EQ(router.input(0).move.x, 1.0f);
    EXPECT_FLOAT_EQ(router.input(1).move.x, 0.0f);
    EXPECT_FLOAT_EQ(router.input(1).move.y, 0.0f);
    EXPECT_FALSE(router.input(1).fire);

    router.clearState();
    press(router, Key::Up);  // Player 2 only
    router.update();
    EXPECT_FLOAT_EQ(router.input(1).move.y, 1.0f);
    EXPECT_FLOAT_EQ(router.input(0).move.y, 0.0f);
}

TEST(InputRouter, DiagonalMovementIsNormalised) {
    InputRouter router;
    press(router, Key::W);
    press(router, Key::D);
    router.update();
    const PlayerInput& p1 = router.input(0);
    EXPECT_NEAR(std::sqrt(p1.move.x * p1.move.x + p1.move.y * p1.move.y), 1.0f, 1.0e-5f);
    EXPECT_NEAR(p1.move.x, std::sqrt(0.5f), 1.0e-5f);
    EXPECT_NEAR(p1.move.y, std::sqrt(0.5f), 1.0e-5f);
}

TEST(InputRouter, PressedEdgesAreSingleFrame) {
    InputRouter router;
    router.update();
    EXPECT_FALSE(router.input(0).firePressed);

    press(router, Key::Space);
    router.update();
    EXPECT_TRUE(router.input(0).fire);
    EXPECT_TRUE(router.input(0).firePressed);

    router.update();  // still held
    EXPECT_TRUE(router.input(0).fire);
    EXPECT_FALSE(router.input(0).firePressed);

    press(router, Key::Space, false);
    router.update();
    EXPECT_FALSE(router.input(0).fire);

    press(router, Key::Space);
    router.update();
    EXPECT_TRUE(router.input(0).firePressed);

    press(router, Key::LeftShift);
    router.update();
    EXPECT_TRUE(router.input(0).specialPressed);
    router.update();
    EXPECT_FALSE(router.input(0).specialPressed);
}

TEST(InputRouter, BindingsCanBeRemapped) {
    InputRouter router;
    router.actionMap(0).setPrimaryKey(PlayerAction::Fire, Key::F);
    router.actionMap(0).setPrimaryKey(PlayerAction::Special, Key::Q);

    press(router, Key::Space);
    press(router, Key::LeftShift);
    router.update();
    EXPECT_FALSE(router.input(0).fire);
    EXPECT_FALSE(router.input(0).special);

    press(router, Key::F);
    press(router, Key::Q);
    router.update();
    EXPECT_TRUE(router.input(0).fire);
    EXPECT_TRUE(router.input(0).special);

    // Player 2 bindings are untouched by Player 1's remap.
    press(router, Key::Enter);
    router.update();
    EXPECT_TRUE(router.input(1).fire);
}

TEST(InputRouter, SecondaryBindingsAccumulate) {
    InputRouter router;
    router.actionMap(0).bindKey(PlayerAction::Fire, Key::F);
    press(router, Key::Space);
    router.update();
    EXPECT_TRUE(router.input(0).fire);
    press(router, Key::Space, false);
    press(router, Key::F);
    router.update();
    EXPECT_TRUE(router.input(0).fire);
}

TEST(InputRouter, GamepadIsIsolatedToAssignedPlayer) {
    InputRouter router;
    router.setGamepadConnected(10, true);
    router.setGamepadConnected(20, true);
    router.assignGamepad(0, 10);
    router.assignGamepad(1, 20);
    EXPECT_EQ(router.gamepadFor(0), 10);
    EXPECT_EQ(router.gamepadFor(1), 20);
    EXPECT_EQ(router.playerForGamepad(10), 0);
    EXPECT_EQ(router.playerForGamepad(20), 1);

    // Device 10: stick right + South fire. Device 20: East special only.
    router.setGamepadAxis(10, GamepadAxis::LeftX, 1.0f);
    router.setGamepadButton(10, GamepadButton::South, true);
    router.setGamepadButton(20, GamepadButton::East, true);
    router.update();

    EXPECT_FLOAT_EQ(router.input(0).move.x, 1.0f);
    EXPECT_TRUE(router.input(0).fire);
    EXPECT_FALSE(router.input(0).special);

    EXPECT_FLOAT_EQ(router.input(1).move.x, 0.0f);
    EXPECT_FALSE(router.input(1).fire);
    EXPECT_TRUE(router.input(1).special);
    EXPECT_TRUE(router.input(1).specialPressed);
}

TEST(InputRouter, StickDeadzoneAndClamp) {
    InputRouter router;
    router.setGamepadConnected(5, true);
    router.assignGamepad(0, 5);

    router.setGamepadAxis(5, GamepadAxis::LeftX, 0.1f);
    router.setGamepadAxis(5, GamepadAxis::LeftY, -0.2f);
    router.update();
    EXPECT_FLOAT_EQ(router.input(0).move.x, 0.0f);
    EXPECT_FLOAT_EQ(router.input(0).move.y, 0.0f);

    // Full up-right stick: SDL Y is down-positive, world Y is up-positive.
    router.setGamepadAxis(5, GamepadAxis::LeftX, 1.0f);
    router.setGamepadAxis(5, GamepadAxis::LeftY, -1.0f);
    router.update();
    const PlayerInput& p1 = router.input(0);
    EXPECT_NEAR(std::sqrt(p1.move.x * p1.move.x + p1.move.y * p1.move.y), 1.0f, 1.0e-5f);
    EXPECT_GT(p1.move.x, 0.0f);
    EXPECT_GT(p1.move.y, 0.0f);
}

TEST(InputRouter, KeyboardAndControllerCanCombinePerPlayer) {
    InputRouter router;
    router.setGamepadConnected(7, true);
    router.setGamepadConnected(8, true);
    router.assignGamepad(0, 7);
    router.assignGamepad(1, 8);

    // Player 1 moves with WASD and fires with the controller.
    press(router, Key::W);
    router.setGamepadButton(7, GamepadButton::South, true);
    // Player 2 moves with the controller stick and fires with Enter.
    router.setGamepadAxis(8, GamepadAxis::LeftX, -1.0f);
    press(router, Key::Enter);
    router.update();

    EXPECT_FLOAT_EQ(router.input(0).move.y, 1.0f);
    EXPECT_TRUE(router.input(0).fire);
    EXPECT_FLOAT_EQ(router.input(1).move.x, -1.0f);
    EXPECT_TRUE(router.input(1).fire);
}

TEST(InputRouter, ReassignmentAndDisconnectClearOwnership) {
    InputRouter router;
    router.setGamepadConnected(3, true);
    router.setGamepadConnected(4, true);
    router.assignGamepad(0, 3);
    router.assignGamepad(1, 4);

    // Moving device 3 to player 2 must release it from player 1.
    router.assignGamepad(1, 3);
    EXPECT_EQ(router.gamepadFor(0), -1);
    EXPECT_EQ(router.gamepadFor(1), 3);
    EXPECT_EQ(router.playerForGamepad(4), -1);

    router.setGamepadButton(3, GamepadButton::South, true);
    router.update();
    EXPECT_FALSE(router.input(0).fire);
    EXPECT_TRUE(router.input(1).fire);

    // Disconnecting clears the assignment and the device state.
    router.setGamepadConnected(3, false);
    EXPECT_EQ(router.gamepadFor(1), -1);
    router.update();
    EXPECT_FALSE(router.input(1).fire);
}

TEST(InputRouter, ClearStateKeepsBindingsAndAssignments) {
    InputRouter router;
    router.actionMap(0).setPrimaryKey(PlayerAction::Fire, Key::F);
    router.setGamepadConnected(9, true);
    router.assignGamepad(1, 9);
    press(router, Key::F);
    router.update();
    EXPECT_TRUE(router.input(0).fire);

    router.clearState();
    EXPECT_EQ(router.gamepadFor(1), 9);
    EXPECT_TRUE(router.actionMap(0).isKeyBound(PlayerAction::Fire, Key::F));
    router.update();
    EXPECT_FALSE(router.input(0).fire);
    EXPECT_FALSE(router.input(0).firePressed);
}
