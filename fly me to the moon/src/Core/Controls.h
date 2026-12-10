#pragma once

#include <SFML/Window/Keyboard.hpp>

// The game's keys in ONE place. If you change one, also change its label in ROWS in UI/ControlsPanel.cpp.

const sf::Keyboard::Key KEY_MOVE_LEFT = sf::Keyboard::Key::A;
const sf::Keyboard::Key KEY_MOVE_LEFT_ALT = sf::Keyboard::Key::Left;
const sf::Keyboard::Key KEY_MOVE_RIGHT = sf::Keyboard::Key::D;
const sf::Keyboard::Key KEY_MOVE_RIGHT_ALT = sf::Keyboard::Key::Right;
const sf::Keyboard::Key KEY_JUMP = sf::Keyboard::Key::Space;
const sf::Keyboard::Key KEY_PUSH_PULL = sf::Keyboard::Key::E;   // hold next to a block, then walk
const sf::Keyboard::Key KEY_MENU = sf::Keyboard::Key::Escape;
const sf::Keyboard::Key KEY_NEXT_NARRATOR = sf::Keyboard::Key::N;   // during the intro: next narrator voice + restart the intro
