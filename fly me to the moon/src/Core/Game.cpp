#include "Game.h"
#include "../Screens/TitleScreen.h"
#include "../Screens/CreditsScreen.h"
#include "../Screens/GameScreen.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <optional>

// Paths are relative to the project folder "fly me to the moon/" (Visual Studio's working folder on F5)
static const char* UI_FONT_PATH = "assets/fonts/Frostmoon.otf";   // our own font (tools/font/trace_specimen.py builds it)
static const char* TITLE_FONT_PATH = "assets/fonts/Frostmoon.otf";
static const char* TILE_ATLAS_PATH = "assets/tiles/tiles_atlas.png";
static const char* SETTINGS_PATH = "settings.txt";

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

// settings.txt holds three numbers: music volume (0-100), sound effects volume (0-100), fullscreen (0 or 1)
void LoadSettings()
{
	ifstream file(SETTINGS_PATH);
	int music = 100, sfx = 100, fullscreen = 0;
	if (file >> music >> sfx >> fullscreen)
	{
		SetMusicVolume(game.audio, music / 100.f);
		SetSfxVolume(game.audio, sfx / 100.f);
		game.fullscreen = (fullscreen != 0);
	}
}

void SaveSettings()
{
	ofstream file(SETTINGS_PATH);
	file << (int)round(game.audio.musicVolume * 100) << " " << (int)round(game.audio.sfxVolume * 100) << " "
		<< (game.fullscreen ? 1 : 0) << endl;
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

View UiView()
{
	return View(FloatRect({ 0, 0 }, { (float)WIDTH, (float)HEIGHT }));
}

// RenderTarget = a window OR an off-screen image, so the same drawing code works for screenshots
static void DrawScreen(RenderTarget& target)
{
	target.setView(UiView());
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


// ==========================================
// MAIN LOOP
// ==========================================

// The biggest 16:9 picture that fits in the window, in the middle of it. The canvas gets exactly that size.
static FloatRect FitPicture(RenderWindow& window, RenderTexture& canvas)
{
	Vector2f win(window.getSize());
	if (win.x < 1 || win.y < 1) win = { (float)WIDTH, (float)HEIGHT };   // minimized
	float scale = min(win.x / WIDTH, win.y / HEIGHT);
	Vector2u size(max(1u, (unsigned)(WIDTH * scale + 0.5f)), max(1u, (unsigned)(HEIGHT * scale + 0.5f)));
	if (canvas.getSize() != size && !canvas.resize(size))
		cout << "Could not make a " << size.x << " x " << size.y << " picture" << endl;
	canvas.setSmooth(true);
	window.setView(View(FloatRect({ 0, 0 }, win)));   // one unit = one window pixel
	return FloatRect({ floor((win.x - size.x) / 2), floor((win.y - size.y) / 2) }, Vector2f(size));
}

// Mouse positions arrive in window pixels; the screens expect them in the 1280 x 720 picture
static Event MouseInPicture(const Event& event, const FloatRect& shown)
{
	auto toPicture = [&](Vector2i p)
	{
		return Vector2i((int)((p.x - shown.position.x) * WIDTH / shown.size.x), (int)((p.y - shown.position.y) * HEIGHT / shown.size.y));
	};
	if (const auto* move = event.getIf<Event::MouseMoved>())
		return Event::MouseMoved{ toPicture(move->position) };
	if (const auto* click = event.getIf<Event::MouseButtonPressed>())
		return Event::MouseButtonPressed{ click->button, toPicture(click->position) };
	if (const auto* release = event.getIf<Event::MouseButtonReleased>())
		return Event::MouseButtonReleased{ release->button, toPicture(release->position) };
	return event;
}

// Windowed (resizable, 1280 x 720 to start) or fullscreen at the screen's own size
static void CreateGameWindow(RenderWindow& window)
{
	if (game.fullscreen)
		window.create(VideoMode::getDesktopMode(), "Fly Me To The Moon", Style::Default, State::Fullscreen);
	else
	{
		window.create(VideoMode({ WIDTH, HEIGHT }), "Fly Me To The Moon", Style::Default);
		window.setMinimumSize(Vector2u(640, 360));
	}
	window.setFramerateLimit(60);
}

int RunGame()
{
	LoadAssets();

	InitAudio(game.audio);   // loads all music + SFX and starts the menu song
	LoadSettings();

	// The window can be resized and maximized. The game keeps its 16:9 shape: the picture is drawn as big as
	// fits (sharp at every size), with black bars where the window has another shape.
	// (Or fullscreen, if that was chosen in Settings.)
	RenderWindow window;
	CreateGameWindow(window);
	RenderTexture canvas;
	FloatRect shown = FitPicture(window, canvas);

	StartScreen(TITLE_SCREEN);
	Clock clock;

	while (window.isOpen() && !game.quitRequested)
	{
		while (const optional event = window.pollEvent())
		{
			if (event->is<Event::Closed>())
				window.close();
			else if (event->is<Event::Resized>())
				shown = FitPicture(window, canvas);
			else
				HandleScreenEvent(MouseInPicture(*event, shown));
		}

		float deltaTime = clock.restart().asSeconds();
		UpdateScreen(deltaTime);

		canvas.clear(Color::Black);
		DrawScreen(canvas);
		canvas.display();
		window.clear(Color::Black);
		Sprite picture(canvas.getTexture());
		picture.setPosition(shown.position);
		window.draw(picture);
		window.display();

		ApplyScreenChange();

		if (game.windowModeChanged)   // fullscreen was switched on or off in Settings
		{
			game.windowModeChanged = false;
			CreateGameWindow(window);
			shown = FitPicture(window, canvas);
		}
	}

	SaveSettings();
	return 0;
}
