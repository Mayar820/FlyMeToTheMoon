#pragma once

#include <SFML/Graphics.hpp>
#include <vector>

using namespace std;
using namespace sf;

// Animated winter background for the menus: night sky, aurora, mountains, falling snow (all drawn in code).

struct Snowflake
{
	Vector2f position;
	float radius = 2;
	float fallSpeed = 40;   // pixels per second
	float swayPhase = 0;    // so the flakes don't all drift in sync
};

struct Backdrop
{
	vector<Snowflake> snowflakes;
	float time = 0;
};

void CreateBackdrop(Backdrop& backdrop, int snowflakeCount);
void UpdateBackdrop(Backdrop& backdrop, float deltaTime);
void DrawBackdrop(RenderTarget& target, const Backdrop& backdrop);
