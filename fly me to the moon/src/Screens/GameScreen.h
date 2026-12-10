#pragma once

#include <SFML/Graphics.hpp>

using namespace sf;

// Gameplay screen: runs the team's levels (Environment.cpp + Movement.cpp) with our HUD and the
// "how to play" panel on top. This is the only file of ours that calls the team's level functions.
//
// Keys: the team's debug keys still work (1 / 2 / 3 load a level, H shows hitboxes). Esc goes back to the title.

void StartGameScreen();
void HandleGameEvent(const Event& event);
void UpdateGameScreen(float deltaTime);
void DrawGameScreen(RenderTarget& target);

// Debug (screenshots): put the prince at world x, standing on whatever is under him
void DebugPlacePlayer(float worldX);
