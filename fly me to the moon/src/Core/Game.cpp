#include "Game.h"
#include "../Screens/TitleScreen.h"
#include "../Screens/CreditsScreen.h"
#include "../Screens/GameScreen.h"
#include <iostream>

namespace FlyMoon
{

// ---------------------------------------------------------------------------------------------
// Paths are relative to the working directory, which is the project folder "fly me to the moon/"
// (Visual Studio's default when you press F5).
// ---------------------------------------------------------------------------------------------
static const char* UI_FONT_PATH = "assets/fonts/Frostmoon.otf";      // our own font (tools/font/trace_specimen.py builds it)
static const char* TITLE_FONT_PATH = "assets/fonts/Frostmoon.otf";   // same face for titles, just drawn bigger
static const char* TILE_ATLAS_PATH = "assets/tiles/tiles_atlas.png";

Game::Game()
{
	if (!UiFont.openFromFile(UI_FONT_PATH))
		std::cerr << "Missing font: " << UI_FONT_PATH << "\n";
	if (!TitleFont.openFromFile(TITLE_FONT_PATH))
		std::cerr << "Missing font: " << TITLE_FONT_PATH << "\n";

	bHasTileAtlas = TileAtlas.loadFromFile(TILE_ATLAS_PATH);
	if (bHasTileAtlas)
		TileAtlas.setSmooth(true);
	else
		std::cerr << "Missing tile atlas (HUD will draw simple icons): " << TILE_ATLAS_PATH << "\n";
}


void Game::Run()
{
	Window.create(sf::VideoMode({ WIDTH, HEIGHT }), "Fly Me To The Moon", sf::Style::Titlebar | sf::Style::Close);
	Window.setFramerateLimit(60);

	CurrentScreen = std::make_unique<TitleScreen>(*this);
	sf::Clock FrameClock;

	while (Window.isOpen() && !bQuitRequested)
	{
		while (const std::optional Event = Window.pollEvent())
		{
			if (Event->is<sf::Event::Closed>())
				Window.close();
			else
				CurrentScreen->HandleEvent(*Event);
		}

		float DeltaSeconds = FrameClock.restart().asSeconds();
		CurrentScreen->Update(DeltaSeconds);

		Window.clear(sf::Color::Black);
		CurrentScreen->Draw(Window);
		Window.display();

		ApplyPendingScreen();
	}
}


void Game::ChangeScreen(std::unique_ptr<Screen> NewScreen)
{
	PendingScreen = std::move(NewScreen);
}


void Game::ApplyPendingScreen()
{
	if (PendingScreen)
		CurrentScreen = std::move(PendingScreen);
}


std::unique_ptr<Screen> Game::MakeScreenByName(const std::string& ScreenName)
{
	if (ScreenName == "title")   return std::make_unique<TitleScreen>(*this);
	if (ScreenName == "credits") return std::make_unique<CreditsScreen>(*this);
	if (ScreenName == "controls") return std::make_unique<GameScreen>(*this);   // first entry shows "how to play"
	if (ScreenName == "game")    { bHasSeenControls = true; return std::make_unique<GameScreen>(*this); }
	if (ScreenName == "hud")     // gameplay screen with two parts already collected, to preview the HUD slots
	{
		bHasSeenControls = true;
		State.Reset();
		State.CollectedParts[(int)EShipPart::Crystal] = true;
		State.CollectedParts[(int)EShipPart::Gear] = true;
		return std::make_unique<GameScreen>(*this);
	}
	return nullptr;
}


bool Game::SaveScreenshot(const std::string& ScreenName, const std::string& OutputPath)
{
	CurrentScreen = MakeScreenByName(ScreenName);
	if (!CurrentScreen)
		return false;

	// Off-screen target: no window pops up
	sf::RenderTexture Canvas({ WIDTH, HEIGHT });
	for (int Frame = 0; Frame < 90; Frame++)   // 1.5 s of simulated time so animations settle
	{
		CurrentScreen->Update(1.f / 60.f);
		ApplyPendingScreen();
	}

	Canvas.clear(sf::Color::Black);
	CurrentScreen->Draw(Canvas);
	Canvas.display();
	return Canvas.getTexture().copyToImage().saveToFile(OutputPath);
}

}   // namespace FlyMoon
