// The game's key bindings in ONE place. Gameplay code should read these instead of hard-coding keys.
// If you change a key here, also update its label in the ROWS table in UI/ControlsPanel.cpp.

#pragma once

#include <SFML/Window/Keyboard.hpp>

namespace FlyMoon
{

namespace Controls
{
	using Key = sf::Keyboard::Key;

	const Key MOVE_LEFT = Key::A;
	const Key MOVE_LEFT_ALT = Key::Left;
	const Key MOVE_RIGHT = Key::D;
	const Key MOVE_RIGHT_ALT = Key::Right;
	const Key JUMP = Key::Space;
	const Key PUSH_PULL = Key::E;        // hold next to a block, then walk to push or pull it
	const Key MENU = Key::Escape;
}

}   // namespace FlyMoon
