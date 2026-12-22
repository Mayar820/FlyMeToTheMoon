#pragma once

#include <SFML/Graphics.hpp>

using namespace sf;

// Start screen: game title over the animated winter backdrop, and the menu (Start / Credits / Quit).
// Keys: Up/Down or W/S choose, Enter/Space press, Esc quits. The mouse works too.

void StartTitleScreen();
void HandleTitleEvent(const Event& event);
void UpdateTitleScreen(float deltaTime);
void DrawTitleScreen(RenderTarget& target);
