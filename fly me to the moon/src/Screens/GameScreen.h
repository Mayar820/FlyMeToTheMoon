#pragma once

#include <SFML/Graphics.hpp>

using namespace sf;

// Gameplay screen: runs the team's levels (Environment.cpp + Movement.cpp) with our HUD and the
// "how to play" panel on top. This is the only file of ours that calls the team's level functions.
//
// Esc goes back to the title.

void StartGameScreen();
void HandleGameEvent(const Event& event);
void UpdateGameScreen(float deltaTime);
void DrawGameScreen(RenderTarget& target);
