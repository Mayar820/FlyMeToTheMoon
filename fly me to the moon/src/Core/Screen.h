// Base class for every screen in the game (title, credits, gameplay, ...).

#pragma once

#include <SFML/Graphics.hpp>

namespace FlyMoon
{

class Game;

/**
 * One full-window state of the game. Game owns exactly one active Screen at a time
 * and calls these three functions every frame, in this order: HandleEvent (once per event), Update, Draw.
 *
 * To add a new screen: derive from Screen, then switch to it with Game::ChangeScreen(std::make_unique<YourScreen>(game)).
 */
class Screen
{
public:
	explicit Screen(Game& InGame) : TheGame(InGame) {}
	virtual ~Screen() = default;

	virtual void HandleEvent(const sf::Event& Event) = 0;
	virtual void Update(float DeltaSeconds) = 0;
	virtual void Draw(sf::RenderTarget& Target) = 0;

protected:
	Game& TheGame;   // access to the window size, shared font, game state and screen switching
};

}   // namespace FlyMoon
