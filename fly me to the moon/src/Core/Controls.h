#pragma once

#include <SFML/Window/Keyboard.hpp>

// The game's keys in ONE place. If you change one, also change its label in ROWS in UI/ControlsPanel.cpp.

const sf::Keyboard::Key KEY_MOVE_LEFT = sf::Keyboard::Key::Left;     // arrow keys only (A and D do nothing)
const sf::Keyboard::Key KEY_MOVE_RIGHT = sf::Keyboard::Key::Right;
const sf::Keyboard::Key KEY_JUMP = sf::Keyboard::Key::Space;
const sf::Keyboard::Key KEY_PUSH_PULL = sf::Keyboard::Key::E;   // hold next to a block, then walk
const sf::Keyboard::Key KEY_MENU = sf::Keyboard::Key::Escape;
