#include "SnowBackdrop.h"
#include "UiStyle.h"
#include "../Core/Game.h"
#include <cmath>
#include <cstdlib>

static float RandomRange(float minValue, float maxValue)
{
	return minValue + (maxValue - minValue) * (rand() / (float)RAND_MAX);
}

void CreateBackdrop(Backdrop& backdrop, int snowflakeCount)
{
	backdrop.time = 0;
	backdrop.snowflakes.clear();
	for (int i = 0; i < snowflakeCount; i++)
	{
		Snowflake flake;
		flake.position = { RandomRange(0, WIDTH), RandomRange(0, HEIGHT) };
		flake.radius = RandomRange(1.2f, 3.6f);
		flake.fallSpeed = 25 + flake.radius * 18;   // bigger flakes look closer, so they fall faster
		flake.swayPhase = RandomRange(0, 6.28f);
		backdrop.snowflakes.push_back(flake);
	}
}

void UpdateBackdrop(Backdrop& backdrop, float deltaTime)
{
	backdrop.time += deltaTime;
	for (Snowflake& flake : backdrop.snowflakes)
	{
		flake.position.y += flake.fallSpeed * deltaTime;
		flake.position.x += sin(backdrop.time * 1.3f + flake.swayPhase) * 12 * deltaTime;
		if (flake.position.y > HEIGHT + 5)   // fell off the bottom: start again at the top
		{
			flake.position.y = -5;
			flake.position.x = RandomRange(0, WIDTH);
		}
	}
}

static void DrawAurora(RenderTarget& target, float time)
{
	// Two soft wavy ribbons glowing from transparent to color
	Color glow[2] = { Color(60, 220, 190), Color(120, 110, 230) };
	for (int ribbon = 0; ribbon < 2; ribbon++)
	{
		VertexArray strip(PrimitiveType::TriangleStrip);
		for (float x = 0; x <= WIDTH; x += 20)
		{
			float wave = sin(x * 0.006f + time * 0.4f + ribbon * 2) * 40;
			float baseY = 90 + ribbon * 70 + wave;
			Color top = glow[ribbon];
			top.a = 0;
			Color bottom = glow[ribbon];
			bottom.a = (uint8_t)(70 + 40 * sin(x * 0.01f + time));
			strip.append(Vertex{ { x, baseY - 60 }, top });
			strip.append(Vertex{ { x, baseY + 30 }, bottom });
		}
		target.draw(strip, BlendAdd);
	}
}

static void DrawMountains(RenderTarget& target)
{
	// Far range (lighter) then near range (darker). Fixed peaks, so screenshots always match.
	float farPeaks[9] = { 430, 300, 380, 250, 360, 290, 400, 320, 430 };
	float nearPeaks[9] = { 560, 470, 520, 440, 500, 460, 540, 480, 560 };
	Color colors[2] = { Color(96, 118, 160), Color(52, 68, 100) };

	for (int layer = 0; layer < 2; layer++)
	{
		VertexArray range(PrimitiveType::TriangleStrip);
		for (int i = 0; i < 9; i++)
		{
			float x = WIDTH * i / 8.f;
			float peak = (layer == 0) ? farPeaks[i] : nearPeaks[i];
			range.append(Vertex{ { x, peak }, colors[layer] });
			range.append(Vertex{ { x, (float)HEIGHT }, colors[layer] });
		}
		target.draw(range);
	}

	// Snowy ground strip
	RectangleShape ground({ (float)WIDTH, 90 });
	ground.setPosition({ 0, HEIGHT - 90.f });
	ground.setFillColor(FROST);
	target.draw(ground);
}

void DrawBackdrop(RenderTarget& target, const Backdrop& backdrop)
{
	target.draw(MakeVerticalGradient({ (float)WIDTH, (float)HEIGHT }, Color(14, 18, 40), SLATE));
	DrawAurora(target, backdrop.time);
	DrawMountains(target);

	CircleShape flakeShape;
	flakeShape.setFillColor(Color(246, 248, 248, 200));
	for (const Snowflake& flake : backdrop.snowflakes)
	{
		flakeShape.setRadius(flake.radius);
		flakeShape.setPosition(flake.position);
		target.draw(flakeShape);
	}
}
