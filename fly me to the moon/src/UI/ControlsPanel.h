#pragma once

#include <SFML/Graphics.hpp>

using namespace sf;

// "How to play" panel shown the first time the player presses Start: drawn keys next to each action.
// While it is visible the game ignores gameplay keys; any key or click closes it (with a short fade).

struct ControlsPanel
{
	bool visible = false;
	bool closing = false;
	float time = 0;          // time since it opened (open animation + pulsing prompt)
	float closeAmount = 0;   // 0 -> 1 while closing
};

void ShowControlsPanel(ControlsPanel& panel);
void CloseControlsPanel(ControlsPanel& panel);
void UpdateControlsPanel(ControlsPanel& panel, float deltaTime);
void DrawControlsPanel(RenderTarget& target, const ControlsPanel& panel, const Font& uiFont, const Font& titleFont);
