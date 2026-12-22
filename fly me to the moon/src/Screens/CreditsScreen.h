#pragma once

#include <SFML/Graphics.hpp>

using namespace sf;

// Credits: one frosted-glass panel per team group under a big moon, names fading in one by one.
// Names live in CREDIT_GROUPS in CreditsScreen.cpp (edit only that table).
// Esc / Enter / Backspace / Space / click goes back to the title screen.

void StartCreditsScreen();
void HandleCreditsEvent(const Event& event);
void UpdateCreditsScreen(float deltaTime);
void DrawCreditsScreen(RenderTarget& target);
