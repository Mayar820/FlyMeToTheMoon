// Owns the window, the main loop, shared resources and the active screen.

#pragma once

#include "Screen.h"
#include "GameState.h"
#include <SFML/Graphics.hpp>
#include <memory>
#include <optional>
#include <string>

namespace FlyMoon
{

/**
 * The whole program. main() only creates a Game and calls Run().
 *
 * Screens never delete themselves: they ask for a change with ChangeScreen(), and the switch
 * happens at the end of the frame, so the old screen finishes its frame safely.
 */
class Game
{
public:
	static constexpr unsigned WIDTH = 1280;
	static constexpr unsigned HEIGHT = 720;

	Game();

	/** Normal play: opens the window and loops until it is closed. */
	void Run();

	/** Debug helper: renders a few frames of one screen and saves a PNG ("title", "credits", "game"). */
	bool SaveScreenshot(const std::string& ScreenName, const std::string& OutputPath);

	void ChangeScreen(std::unique_ptr<Screen> NewScreen);
	void Quit() { bQuitRequested = true; }

	sf::Vector2f GetSize() const { return { (float)WIDTH, (float)HEIGHT }; }
	const sf::Font& GetUiFont() const { return UiFont; }         // buttons, HUD, body text
	const sf::Font& GetTitleFont() const { return TitleFont; }   // big decorative headings only
	bool HasSeenControls() const { return bHasSeenControls; }
	void MarkControlsSeen() { bHasSeenControls = true; }
	sf::Texture* GetTileAtlas() { return bHasTileAtlas ? &TileAtlas : nullptr; }   // null if the art is missing
	GameState& GetState() { return State; }

private:
	void ApplyPendingScreen();
	std::unique_ptr<Screen> MakeScreenByName(const std::string& ScreenName);

	sf::RenderWindow Window;
	sf::Font UiFont;
	sf::Font TitleFont;
	bool bHasSeenControls = false;   // the controls panel shows once, the first time the player presses Start
	sf::Texture TileAtlas;
	bool bHasTileAtlas = false;
	GameState State;

	std::unique_ptr<Screen> CurrentScreen;
	std::unique_ptr<Screen> PendingScreen;   // applied at the end of the frame
	bool bQuitRequested = false;
};

}   // namespace FlyMoon
