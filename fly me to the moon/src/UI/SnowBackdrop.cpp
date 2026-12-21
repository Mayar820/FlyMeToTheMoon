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

// The game's own art, by night
struct BackdropArt
{
	Texture mountains, ground, tree;
	bool ok = false, tried = false;
};
static BackdropArt art;

static void LoadBackdropArt()
{
	if (art.tried) return;
	art.tried = true;
	art.ok = art.mountains.loadFromFile("assets/environment/mountains.png")
		&& art.ground.loadFromFile("assets/environment/ground_strip.png")
		&& art.tree.loadFromFile("assets/environment/tree_tall.png");
	for (Texture* t : { &art.mountains, &art.ground, &art.tree })
	{
		t->setSmooth(true);
		(void)t->generateMipmap();
	}
	art.mountains.setRepeated(true);
}

static void DrawMountains(RenderTarget& target)
{
	if (!art.ok)
	{
		RectangleShape snow({ (float)WIDTH, 90 });
		snow.setPosition({ 0, HEIGHT - 90.f });
		snow.setFillColor(FROST);
		target.draw(snow);
		return;
	}
	// Two ranges: far and pale, near and dark
	Color tints[2] = { Color(112, 132, 186), Color(74, 94, 150) };
	float scales[2] = { 0.78f, 1.15f }, tops[2] = { 330, 390 };
	int shifts[2] = { 300, 1100 };
	for (int i = 0; i < 2; i++)
	{
		Sprite range(art.mountains, IntRect({ shifts[i], 0 }, { (int)(WIDTH / scales[i]) + 1, 460 }));
		range.setScale({ scales[i], scales[i] });
		range.setPosition({ 0, tops[i] });
		range.setColor(tints[i]);
		target.draw(range);
	}
	const float trees[3][3] = { { 120, 330, 1 }, { 1165, 390, -1 }, { 965, 210, 1 } };   // x, height, side
	for (const auto& t : trees)
	{
		Sprite tree(art.tree);
		float k = t[1] / art.tree.getSize().y;
		tree.setOrigin({ art.tree.getSize().x / 2.f, (float)art.tree.getSize().y });
		tree.setScale({ k * t[2], k });
		tree.setPosition({ t[0], HEIGHT - 72.f });
		tree.setColor(Color(150, 165, 215));
		target.draw(tree);
	}
	for (int i = 0; i < 2; i++)
	{
		Sprite ground(art.ground);
		ground.setScale({ i == 0 ? 1.f : -1.f, 1.f });
		ground.setPosition({ i == 0 ? 0.f : 960 * 2.f, HEIGHT - 92.f });
		ground.setColor(Color(170, 186, 232));
		target.draw(ground);
	}
}

void DrawBackdrop(RenderTarget& target, const Backdrop& backdrop)
{
	LoadBackdropArt();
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
