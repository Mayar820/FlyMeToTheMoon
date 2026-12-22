#pragma once

#include <SFML/Graphics.hpp>
#include <string>

using namespace std;
using namespace sf;

// In-game HUD: the three ship-part slots (top-left), the level title (top-right, fades out)
// and hint messages (top center). It reads game.collectedParts and game.levelName every frame,
// so gameplay only changes those; a slot "pops" by itself when its part is found.
//
// Gameplay may also call ShowHint, e.g. for small tutorial texts:
//     ShowHint(hud, "PUSH THE ROCK INTO THE GAP", 4);

struct Hud
{
	RenderTexture layer;            // the HUD is drawn here first, then shown see-through in one go
	bool layerReady = false;

	bool previouslyCollected[3] = {};
	float popTimers[3] = {};        // counts down after a part is picked up

	string shownLevelName;
	float levelNameTime = 0;        // seconds since the level title appeared

	string hintMessage;
	float hintTimeLeft = 0;
};

void ResetHud(Hud& hud);
void ShowHint(Hud& hud, const string& message, float seconds = 3);
void UpdateHud(Hud& hud, float deltaTime);
void DrawHud(RenderTarget& target, Hud& hud);
