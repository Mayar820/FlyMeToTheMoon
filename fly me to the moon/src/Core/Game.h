#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include "../../Audio.h"

using namespace std;
using namespace sf;

// ==========================================
// GAME SETTINGS
// ==========================================

const unsigned WIDTH = 1280;
const unsigned HEIGHT = 720;

// Ship parts, in the order the HUD shows them
const int PART_COUNT = 3;
const int PART_CRYSTAL = 0;   // level 1
const int PART_GEAR = 1;      // level 2
const int PART_FIN = 2;       // level 3

enum ScreenType { TITLE_SCREEN, GAME_SCREEN, CREDITS_SCREEN };

// ==========================================
// SHARED GAME DATA
// ==========================================

struct GameData
{
	Font uiFont;              // buttons, HUD, body text
	Font titleFont;           // big headings
	Texture tileAtlas;        // the artists' 64 px tiles (HUD part icons)
	bool hasTileAtlas = false;
	Texture partIcons[3];     // the artists' ship-part art (crystal capsule, gear, compass), from Tools.png
	bool hasPartIcon[3] = { false, false, false };
	Texture moonArt;          // the artists' moon, drawn on the title screen
	bool hasMoonArt = false;

	GameAudio audio;          // menu / gameplay / ending music + sound effects (Audio.cpp)

	ScreenType screen = TITLE_SCREEN;
	ScreenType nextScreen = TITLE_SCREEN;
	bool screenChangeRequested = false;   // the switch happens at the end of the frame
	bool quitRequested = false;
	bool controlsSeen = false;            // "how to play" shows only the first time Start is pressed

	// Settings (main menu > SETTINGS). Saved in settings.txt so they are kept for next time.
	bool fullscreen = false;
	bool windowModeChanged = false;       // the window is re-made at the end of the frame

	// Gameplay writes these, the HUD only reads them
	bool collectedParts[PART_COUNT] = {};
	string levelName = "LEVEL 1 - CRASH SITE";
};

extern GameData game;   // the one shared copy is in Game.cpp

// ==========================================
// HELPER METHODS
// ==========================================

int RunGame();
View UiView();   // the 1280 x 720 picture that menus, HUD and cutscenes are drawn in, whatever the window's size
void ChangeScreen(ScreenType screen);
void ResetParts();
void LoadSettings();   // music, sound effects and fullscreen from settings.txt (if it exists)
void SaveSettings();
