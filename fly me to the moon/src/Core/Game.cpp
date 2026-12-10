#include "Game.h"
#include "../Screens/TitleScreen.h"
#include "../Screens/CreditsScreen.h"
#include "../Screens/GameScreen.h"
#include <iostream>
#include <optional>

// Paths are relative to the project folder "fly me to the moon/" (Visual Studio's working folder on F5)
static const char* UI_FONT_PATH = "assets/fonts/Frostmoon.otf";   // our own font (tools/font/trace_specimen.py builds it)
static const char* TITLE_FONT_PATH = "assets/fonts/Frostmoon.otf";
static const char* TILE_ATLAS_PATH = "assets/tiles/tiles_atlas.png";

GameData game;


void ChangeScreen(ScreenType screen)
{
	game.nextScreen = screen;
	game.screenChangeRequested = true;
}

void ResetParts()
{
	for (int i = 0; i < PART_COUNT; i++)
		game.collectedParts[i] = false;
	game.levelName = "LEVEL 1 - CRASH SITE";
}


// ==========================================
// SCREENS
// ==========================================

// "static" = only this file can call it
static void StartScreen(ScreenType screen)
{
	game.screen = screen;
	if (screen == TITLE_SCREEN)
	{
		StartMenuMusic(game.audio);   // menu song resumes when coming back from the game / credits
		StartTitleScreen();
	}
	if (screen == GAME_SCREEN)
	{
		StartGameplayMusic(game.audio);
		StartGameScreen();
	}
	if (screen == CREDITS_SCREEN) StartCreditsScreen();
}

static void ApplyScreenChange()
{
	if (!game.screenChangeRequested)
		return;
	game.screenChangeRequested = false;
	StartScreen(game.nextScreen);
}

static void HandleScreenEvent(const Event& event)
{
	if (game.screen == TITLE_SCREEN) HandleTitleEvent(event);
	if (game.screen == GAME_SCREEN) HandleGameEvent(event);
	if (game.screen == CREDITS_SCREEN) HandleCreditsEvent(event);
}

static void UpdateScreen(float deltaTime)
{
	if (game.screen == TITLE_SCREEN) UpdateTitleScreen(deltaTime);
	if (game.screen == GAME_SCREEN) UpdateGameScreen(deltaTime);
	if (game.screen == CREDITS_SCREEN) UpdateCreditsScreen(deltaTime);
}

// RenderTarget = a window OR an off-screen image, so the same drawing code works for screenshots
static void DrawScreen(RenderTarget& target)
{
	if (game.screen == TITLE_SCREEN) DrawTitleScreen(target);
	if (game.screen == GAME_SCREEN) DrawGameScreen(target);
	if (game.screen == CREDITS_SCREEN) DrawCreditsScreen(target);
}


// ==========================================
// SETUP
// ==========================================

static void LoadAssets()
{
	if (!game.uiFont.openFromFile(UI_FONT_PATH))
		cout << "Missing font: " << UI_FONT_PATH << endl;
	if (!game.titleFont.openFromFile(TITLE_FONT_PATH))
		cout << "Missing font: " << TITLE_FONT_PATH << endl;

	game.hasTileAtlas = game.tileAtlas.loadFromFile(TILE_ATLAS_PATH);
	if (game.hasTileAtlas)
		game.tileAtlas.setSmooth(true);
	else
		cout << "Missing tile atlas (HUD will draw simple icons): " << TILE_ATLAS_PATH << endl;

	const char* partPaths[3] = { "assets/environment/part_crystal.png", "assets/environment/part_gear.png", "assets/environment/part_fin.png" };
	for (int i = 0; i < 3; i++)
	{
		game.hasPartIcon[i] = game.partIcons[i].loadFromFile(partPaths[i]);
		if (game.hasPartIcon[i])
			game.partIcons[i].setSmooth(true);
	}
	game.hasMoonArt = game.moonArt.loadFromFile("assets/environment/moon.png");
	if (game.hasMoonArt)
		game.moonArt.setSmooth(true);
}


// Debug helper: "fly me to the moon.exe" --screenshot <title|credits|controls|game|hud> out.png
// Renders 1.5 s of one screen off-screen (no window) and saves a PNG.
static bool SaveScreenshot(const string& name, const string& path)
{
	game.skipIntro = true;   // show the screen itself, not the opening cutscene
	if (name == "title") StartScreen(TITLE_SCREEN);
	else if (name == "credits") StartScreen(CREDITS_SCREEN);
	else if (name == "controls") StartScreen(GAME_SCREEN);   // first time in the game: "how to play" is open
	else if (name == "game")
	{
		game.controlsSeen = true;
		StartScreen(GAME_SCREEN);
	}
	else if (name == "hud")   // game screen with two parts already found, to preview the HUD slots
	{
		game.controlsSeen = true;
		ResetParts();
		game.collectedParts[PART_CRYSTAL] = true;
		game.collectedParts[PART_GEAR] = true;
		StartScreen(GAME_SCREEN);
	}
	else if (name.rfind("at:", 0) == 0)   // at:<world x>  the game screen with the prince placed at that x
	{
		game.controlsSeen = true;
		StartScreen(GAME_SCREEN);
		DebugPlacePlayer(stof(name.substr(3)));
	}
	else return false;

	RenderTexture canvas({ WIDTH, HEIGHT });
	for (int frame = 0; frame < 90; frame++)   // 1.5 s of simulated time so animations settle
	{
		UpdateScreen(1.f / 60.f);
		ApplyScreenChange();
	}

	canvas.clear(Color::Black);
	DrawScreen(canvas);
	canvas.display();
	return canvas.getTexture().copyToImage().saveToFile(path);
}


// ==========================================
// MAIN LOOP
// ==========================================

int RunGame(int argc, char** argv)
{
	LoadAssets();

	if (argc == 4 && string(argv[1]) == "--screenshot")
		return SaveScreenshot(argv[2], argv[3]) ? 0 : 1;

	InitAudio(game.audio);   // loads all music + SFX and starts the menu song

	RenderWindow window(VideoMode({ WIDTH, HEIGHT }), "Fly Me To The Moon", Style::Titlebar | Style::Close);
	window.setFramerateLimit(60);

	StartScreen(TITLE_SCREEN);
	Clock clock;

	while (window.isOpen() && !game.quitRequested)
	{
		while (const optional event = window.pollEvent())
		{
			if (event->is<Event::Closed>())
				window.close();
			else
				HandleScreenEvent(*event);
		}

		float deltaTime = clock.restart().asSeconds();
		UpdateScreen(deltaTime);

		window.clear(Color::Black);
		DrawScreen(window);
		window.display();

		ApplyScreenChange();
	}

	return 0;
}
