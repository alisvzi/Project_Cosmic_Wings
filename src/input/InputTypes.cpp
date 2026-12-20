#include "input/InputTypes.h"

namespace cw::input {

const char* keyName(Key key) noexcept {
    switch (key) {
        case Key::A: return "A";
        case Key::B: return "B";
        case Key::C: return "C";
        case Key::D: return "D";
        case Key::E: return "E";
        case Key::F: return "F";
        case Key::G: return "G";
        case Key::H: return "H";
        case Key::I: return "I";
        case Key::J: return "J";
        case Key::K: return "K";
        case Key::L: return "L";
        case Key::M: return "M";
        case Key::N: return "N";
        case Key::O: return "O";
        case Key::P: return "P";
        case Key::Q: return "Q";
        case Key::R: return "R";
        case Key::S: return "S";
        case Key::T: return "T";
        case Key::U: return "U";
        case Key::V: return "V";
        case Key::W: return "W";
        case Key::X: return "X";
        case Key::Y: return "Y";
        case Key::Z: return "Z";
        case Key::Num0: return "0";
        case Key::Num1: return "1";
        case Key::Num2: return "2";
        case Key::Num3: return "3";
        case Key::Num4: return "4";
        case Key::Num5: return "5";
        case Key::Num6: return "6";
        case Key::Num7: return "7";
        case Key::Num8: return "8";
        case Key::Num9: return "9";
        case Key::Up: return "Up";
        case Key::Down: return "Down";
        case Key::Left: return "Left";
        case Key::Right: return "Right";
        case Key::Space: return "Space";
        case Key::Enter: return "Enter";
        case Key::LeftShift: return "LeftShift";
        case Key::RightShift: return "RightShift";
        case Key::LeftCtrl: return "LeftCtrl";
        case Key::RightCtrl: return "RightCtrl";
        case Key::LeftAlt: return "LeftAlt";
        case Key::RightAlt: return "RightAlt";
        case Key::Tab: return "Tab";
        case Key::Backspace: return "Backspace";
        case Key::Escape: return "Escape";
        case Key::Minus: return "Minus";
        case Key::Equals: return "Equals";
        case Key::LeftBracket: return "LeftBracket";
        case Key::RightBracket: return "RightBracket";
        case Key::Backslash: return "Backslash";
        case Key::Semicolon: return "Semicolon";
        case Key::Apostrophe: return "Apostrophe";
        case Key::Grave: return "Grave";
        case Key::Comma: return "Comma";
        case Key::Period: return "Period";
        case Key::Slash: return "Slash";
        default: return "Unknown";
    }
}

const char* actionName(PlayerAction action) noexcept {
    switch (action) {
        case PlayerAction::Up: return "Up";
        case PlayerAction::Down: return "Down";
        case PlayerAction::Left: return "Left";
        case PlayerAction::Right: return "Right";
        case PlayerAction::Fire: return "Fire";
        case PlayerAction::Special: return "Special";
        default: return "Unknown";
    }
}

}  // namespace cw::input
