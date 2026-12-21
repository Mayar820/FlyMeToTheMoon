#pragma once

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include "../Core/Game.h"
#include "UiStyle.h"

using namespace std;
using namespace sf;

// ==========================================
// SPACE SCENE: the prince's home among the stars (screen pixels)
// ==========================================
// Shared by the main menu, the opening and the ending, so home always looks the same:
// a night sky with stars, the artists' moon, and the prince on top of it (big on his tiny moon).
// (header-only on purpose: no project file changes needed)

struct SpaceArt
{
	Texture idle, jump, wreck, ship;
	bool hasIdle = false, hasJump = false, hasShip = false;
	bool tried = false;
};
inline SpaceArt spaceArt;

inline void LoadSpaceArt()
{
	if (spaceArt.tried) return;
	spaceArt.tried = true;
	spaceArt.hasIdle = spaceArt.idle.loadFromFile("assets/player/idle/idle_01.png");
	spaceArt.hasJump = spaceArt.jump.loadFromFile("assets/player/jump/jump_01.png");
	spaceArt.hasShip = spaceArt.ship.loadFromFile("assets/environment/ship_repaired.png");
	for (Texture* t : { &spaceArt.idle, &spaceArt.jump, &spaceArt.ship })
	{
		t->setSmooth(true);
		(void)t->generateMipmap();
	}
}

inline float SpaceHash(int n)
{
	float s = sin(n * 12.9898f) * 43758.5453f;
	return s - floor(s);
}

inline Color SpaceColor(Color c, float alpha) { return Faded(c, alpha); }

// Night sky and twinkling stars. scroll = how far the stars have rushed by.
inline void DrawSpaceSky(RenderTarget& target, float time, float scroll = 0, float alpha = 1)
{
	target.draw(MakeVerticalGradient({ (float)WIDTH, (float)HEIGHT }, Faded(Color(8, 10, 26), alpha), Faded(Color(38, 50, 92), alpha)));
	for (int i = 0; i < 170; i++)
	{
		float speed = 0.4f + SpaceHash(i * 7) * 0.8f;
		float x = fmod(SpaceHash(i) * WIDTH + scroll * speed, (float)WIDTH);
		float twinkle = 0.55f + 0.45f * sin(time * (1.5f + SpaceHash(i * 11) * 2.5f) + i);
		float r = 0.8f + SpaceHash(i * 5) * 1.7f;
		CircleShape star(r);
		star.setOrigin({ r, r });
		star.setPosition({ WIDTH - x, SpaceHash(i * 3) * HEIGHT });
		star.setFillColor(Color(255, 252, 240, (uint8_t)(230 * twinkle * alpha)));
		target.draw(star);
	}
}

// The artists' moon with a soft halo
inline void DrawHomeMoon(RenderTarget& target, Vector2f center, float radius, float time)
{
	for (int i = 0; i < 9; i++)
	{
		float r = radius * (1.02f + i * 0.085f) * (1 + 0.012f * sin(time * 1.3f));
		CircleShape halo(r, 80);
		halo.setOrigin({ r, r });
		halo.setPosition(center);
		halo.setFillColor(Color(196, 214, 255, (uint8_t)(15 - i)));
		target.draw(halo);
	}
	if (game.hasMoonArt)
	{
		Sprite moon(game.moonArt);
		Vector2u t = game.moonArt.getSize();
		float k = radius * 2 / t.x;
		moon.setOrigin({ t.x / 2.f, t.y / 2.f });
		moon.setScale({ k, k });
		moon.setPosition(center);
		moon.setColor(Color(250, 246, 232));
		target.draw(moon);
		return;
	}
	CircleShape body(radius, 80);
	body.setOrigin({ radius, radius });
	body.setPosition(center);
	body.setFillColor(Color(250, 236, 205));
	target.draw(body);
}

// The prince, feet at "feet", "height" pixels tall
inline void DrawPrincePicture(RenderTarget& target, Vector2f feet, float height, float time, bool jumping = false, bool faceLeft = false, float alpha = 1)
{
	LoadSpaceArt();
	const Texture& art = (jumping && spaceArt.hasJump) ? spaceArt.jump : spaceArt.idle;
	if (!spaceArt.hasIdle) return;
	Sprite s(art);
	Vector2u t = art.getSize();
	float k = height / 279;   // he is 279 of the picture's 326 pixels tall, 47 are empty under his feet
	float breathe = jumping ? 0 : 0.012f * sin(time * 2.4f);
	s.setOrigin({ t.x / 2.f, t.y - 47.f });
	s.setScale({ faceLeft ? -k : k, k * (1 + breathe) });
	s.setPosition(feet);
	s.setColor(Color(255, 255, 255, (uint8_t)(255 * alpha)));
	target.draw(s);
}

// The repaired ship (its centre at "center"), with fire under it when thrust > 0
inline void DrawShipPicture(RenderTarget& target, Vector2f center, float width, float angle, float time, float thrust = 0)
{
	LoadSpaceArt();
	if (!spaceArt.hasShip) return;
	Vector2u t = spaceArt.ship.getSize();
	float k = width / t.x;
	Transform turn;
	turn.translate(center).rotate(degrees(angle));
	for (int i = 0; i < 10 && thrust > 0; i++)
	{
		float u = fmod(time * 2.6f + i / 10.f, 1.f);
		float r = width * (0.05f + 0.07f * u);
		CircleShape puff(r);
		puff.setOrigin({ r, r });
		puff.setPosition({ sin(i * 2.3f + time * 6) * width * 0.08f * u, width * (0.28f + 0.55f * u) });
		puff.setFillColor(Color(255, (uint8_t)(215 - 80 * u), (uint8_t)(140 - 60 * u), (uint8_t)(210 * (1 - u) * thrust)));
		target.draw(puff, RenderStates(turn));
	}
	Sprite s(spaceArt.ship);
	s.setOrigin({ t.x / 2.f, t.y / 2.f });
	s.setScale({ k, k });
	target.draw(s, RenderStates(turn));
}
