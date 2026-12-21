#pragma once

#include <SFML/Graphics.hpp>
#include <cmath>
#include <algorithm>
#include "../../Environment.h"
#include "../Core/Game.h"
#include "../UI/SpaceScene.h"

using namespace sf;
using namespace std;

// ==========================================
// OUTRO PICTURES: the constellations, the gift lantern and the friend's own planet
// ==========================================
// Only drawing (screen pixels); Outro.h decides when each picture is shown.
// (header-only on purpose: no project file changes needed)

struct OutroArt
{
	Texture glow, cloud[2], planet, lanternOff, lanternOn;
	bool tried = false, hasGlow = false, hasClouds = false, hasPlanet = false, hasLantern = false;
};
inline OutroArt outroArt;

inline void LoadOutroArt()
{
	if (outroArt.tried) return;
	outroArt.tried = true;
	const string folder = "assets/environment/";
	outroArt.hasGlow = outroArt.glow.loadFromFile(folder + "glow.png");
	outroArt.hasClouds = outroArt.cloud[0].loadFromFile(folder + "cloud1.png") && outroArt.cloud[1].loadFromFile(folder + "cloud2.png");
	outroArt.hasPlanet = outroArt.planet.loadFromFile(folder + "planet_ice.png");
	outroArt.hasLantern = outroArt.lanternOff.loadFromFile(folder + "gift_lantern_off.png") && outroArt.lanternOn.loadFromFile(folder + "gift_lantern_on.png");
	for (Texture* t : { &outroArt.glow, &outroArt.cloud[0], &outroArt.cloud[1], &outroArt.planet, &outroArt.lanternOff, &outroArt.lanternOn })
	{
		t->setSmooth(true);
		(void)t->generateMipmap();
	}
}

inline float SmoothStep(float t)   // smooth start and stop, 0..1
{
	t = clamp(t, 0.f, 1.f);
	return t * t * (3 - 2 * t);
}

inline void DrawOutroGlow(RenderTarget& target, Vector2f center, float radius, Color color, bool added = true)
{
	LoadOutroArt();
	if (!outroArt.hasGlow || color.a == 0) return;
	Sprite s(outroArt.glow);
	Vector2u t = outroArt.glow.getSize();
	s.setOrigin({ t.x / 2.f, t.y / 2.f });
	s.setScale({ radius * 2 / t.x, radius * 2 / t.y });
	s.setPosition(center);
	s.setColor(color);
	if (added) target.draw(s, BlendAdd);
	else target.draw(s);
}

// A small heart (its middle at "center")
inline void DrawHeart(RenderTarget& target, Vector2f center, float size, Color color)
{
	const int N = 32;
	VertexArray heart(PrimitiveType::TriangleFan, N + 2);
	heart[0] = Vertex{ center, color };
	for (int i = 0; i <= N; i++)
	{
		float a = i * 2 * 3.14159f / N, s = sin(a);
		heart[i + 1] = Vertex{ center + Vector2f(16 * s * s * s, -(13 * cos(a) - 5 * cos(2 * a) - 2 * cos(3 * a) - cos(4 * a))) * (size / 32), color };
	}
	target.draw(heart);
}

// The lantern the prince gives to his friend. "hook" is the ring it hangs from.
inline void DrawGiftLantern(RenderTarget& target, Vector2f hook, float height, float light, float time, float alpha = 1, float swing = 5)
{
	LoadOutroArt();
	if (!outroArt.hasLantern) return;
	float flicker = 0.92f + 0.08f * sin(time * 8);
	Vector2f lamp = hook + Vector2f(0, height * 0.55f);
	if (light > 0)
	{
		DrawOutroGlow(target, lamp, height * 2.6f * flicker, Faded(Color(0, 110, 255, 170), light * alpha), false);
		DrawOutroGlow(target, lamp, height * 1.3f * flicker, Faded(Color(60, 160, 255, 170), light * alpha));
	}
	for (int lit = 0; lit < 2; lit++)
	{
		if (lit == 1 && light <= 0) break;
		const Texture& art = lit ? outroArt.lanternOn : outroArt.lanternOff;
		Vector2u t = art.getSize();
		Sprite s(art);
		s.setOrigin({ t.x / 2.f, 8.f });
		s.setScale({ height / t.y, height / t.y });
		s.setRotation(degrees(sin(time * 2.1f) * swing));
		s.setPosition(hook);
		s.setColor(Faded(Color::White, alpha * (lit ? light : 1.f)));
		target.draw(s);
	}
	if (light > 0) DrawOutroGlow(target, lamp, height * 0.6f * flicker, Faded(Color(150, 220, 255, 150), light * alpha));
}

// The friend's little world of snow and ice
inline void DrawIcePlanet(RenderTarget& target, Vector2f center, float radius, float time)
{
	LoadOutroArt();
	DrawOutroGlow(target, center, radius * 1.5f * (1 + 0.01f * sin(time)), Color(90, 150, 255, 90), false);
	if (!outroArt.hasPlanet) return;
	const float ART_RADIUS = 400;   // the ball in planet_ice.png
	Sprite s(outroArt.planet);
	Vector2u t = outroArt.planet.getSize();
	s.setOrigin({ t.x / 2.f, t.y / 2.f });
	s.setScale({ radius / ART_RADIUS, radius / ART_RADIUS });
	s.setPosition(center);
	target.draw(s);
}

// ==========================================
// CONSTELLATIONS
// ==========================================
// Stars (x right, y down, about -1..1) and the lines between them, drawn one after the other.

const int MAX_CON_STARS = 40, MAX_CON_LINES = 44;

struct Constellation
{
	int starCount;
	Vector2f stars[MAX_CON_STARS];
	int lineCount;
	int lines[MAX_CON_LINES][2];
};

// The little ship that fell from the sky
inline const Constellation CON_SHIP = {
	12, { { -1.05f, 0.08f }, { -0.45f, -0.16f }, { -0.36f, -0.52f }, { 0, -0.70f }, { 0.36f, -0.52f }, { 0.45f, -0.16f },
	      { 1.05f, 0.08f }, { 0.55f, 0.36f }, { -0.55f, 0.36f }, { -0.24f, 0.62f }, { 0, 0.92f }, { 0.24f, 0.62f } },
	13, { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 4 }, { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 8 }, { 8, 0 }, { 1, 5 }, { 9, 10 }, { 10, 11 }, { 11, 9 } }
};

// A lantern with its flame
inline const Constellation CON_LANTERN = {
	14, { { 0, -1.05f }, { 0.17f, -0.90f }, { 0, -0.74f }, { -0.17f, -0.90f }, { -0.66f, -0.48f }, { 0.66f, -0.48f }, { 0.40f, 0.62f }, { -0.40f, 0.62f },
	      { 0.26f, 0.84f }, { -0.26f, 0.84f }, { 0, -0.26f }, { 0.17f, 0.12f }, { 0, 0.34f }, { -0.17f, 0.12f } },
	17, { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 }, { 2, 4 }, { 2, 5 }, { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 4 }, { 6, 8 }, { 8, 9 }, { 9, 7 },
	      { 10, 11 }, { 11, 12 }, { 12, 13 }, { 13, 10 } }
};

// The friend (round head, crown, wing) and the tiny prince (cape), hand in hand
inline const Constellation CON_US = {
	32, { { -1.02f, -0.12f }, { -0.88f, -0.46f }, { -0.60f, -0.60f }, { -0.30f, -0.48f }, { -0.14f, -0.14f }, { -0.26f, 0.20f }, { -0.58f, 0.34f }, { -0.90f, 0.22f },   // 0-7 head
	      { -0.82f, -0.86f }, { -0.66f, -0.70f }, { -0.55f, -0.98f }, { -0.44f, -0.70f }, { -0.30f, -0.82f },                                                       // 8-12 crown
	      { -0.44f, -0.12f }, { -0.24f, -0.10f },                                                                                                                  // 13-14 eyes
	      { -1.28f, -0.10f }, { -1.44f, 0.24f }, { -1.14f, 0.36f },                                                                                                // 15-17 wing
	      { -0.34f, 0.56f }, { -0.46f, 0.88f }, { -0.76f, 0.88f }, { -0.84f, 0.54f },                                                                              // 18-21 body
	      { 0.30f, 0.52f },                                                                                                                                        // 22 their hands
	      { 0.72f, 0.02f }, { 0.60f, 0.16f }, { 0.72f, 0.31f }, { 0.84f, 0.16f },                                                                                  // 23-26 his head
	      { 0.72f, 0.58f }, { 0.58f, 0.88f }, { 0.80f, 0.88f }, { 1.08f, 0.80f }, { 0.72f, 0.42f } },                                                              // 27-31 him and his cape
	34, { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 4 }, { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 0 }, { 1, 8 }, { 8, 9 }, { 9, 10 }, { 10, 11 }, { 11, 12 }, { 12, 3 },
	      { 0, 15 }, { 15, 16 }, { 16, 17 }, { 17, 7 }, { 5, 18 }, { 18, 19 }, { 19, 20 }, { 20, 21 }, { 21, 7 }, { 18, 22 }, { 22, 31 },
	      { 23, 24 }, { 24, 25 }, { 25, 26 }, { 26, 23 }, { 25, 27 }, { 27, 28 }, { 27, 29 }, { 31, 30 }, { 30, 29 } }
};

inline const Constellation CON_HEART = {
	10, { { 0, -0.42f }, { 0.34f, -0.82f }, { 0.78f, -0.76f }, { 0.98f, -0.32f }, { 0.62f, 0.28f }, { 0, 0.88f }, { -0.62f, 0.28f }, { -0.98f, -0.32f }, { -0.78f, -0.76f }, { -0.34f, -0.82f } },
	10, { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 4 }, { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 8 }, { 8, 9 }, { 9, 0 } }
};

inline void DrawConStar(RenderTarget& target, Vector2f p, float size, float time, int seed, Color tint, float alpha)
{
	float twinkle = 0.8f + 0.2f * sin(time * 3 + seed * 1.7f);
	DrawOutroGlow(target, p, size * 5.5f * twinkle, Faded(Color(tint.r, tint.g, tint.b, 190), alpha));
	for (int i = 0; i < 2; i++)   // a small four-pointed star
	{
		float l = size * 2.6f * twinkle, w = size * 0.55f;
		ConvexShape ray(4);
		Vector2f along = i ? Vector2f(l, 0) : Vector2f(0, l), across = i ? Vector2f(0, w) : Vector2f(w, 0);
		ray.setPoint(0, p - along); ray.setPoint(1, p + across); ray.setPoint(2, p + along); ray.setPoint(3, p - across);
		ray.setFillColor(Faded(Color(255, 255, 255), alpha));
		target.draw(ray);
	}
	CircleShape core(size);
	core.setOrigin({ size, size });
	core.setPosition(p);
	core.setFillColor(Faded(Color(255, 255, 255), alpha));
	target.draw(core);
}

// drawn 0..1 = how much of it is there: a line grows from star to star, and each star lights up as it is reached
inline void DrawConstellation(RenderTarget& target, const Constellation& c, Vector2f center, float size, float time, float drawn, float alpha,
	Color tint = Color(120, 185, 255))
{
	if (drawn <= 0 || alpha <= 0) return;
	float pen = drawn * c.lineCount;
	float lit[MAX_CON_STARS] = {};
	DrawOutroGlow(target, center, size * 1.7f, Faded(Color(tint.r, tint.g, tint.b, 34), alpha * drawn));
	for (int i = 0; i < c.lineCount; i++)
	{
		float k = clamp(pen - i, 0.f, 1.f);
		if (k <= 0) break;
		Vector2f a = center + c.stars[c.lines[i][0]] * size, b = center + c.stars[c.lines[i][1]] * size;
		lit[c.lines[i][0]] = max(lit[c.lines[i][0]], min(1.f, k * 3));
		if (k > 0.8f) lit[c.lines[i][1]] = max(lit[c.lines[i][1]], (k - 0.8f) / 0.2f);
		Vector2f d = b - a;
		float length = sqrt(d.x * d.x + d.y * d.y);
		RectangleShape line({ length * k, 2.2f });
		line.setOrigin({ 0, 1.1f });
		line.setPosition(a);
		line.setRotation(radians(atan2(d.y, d.x)));
		line.setFillColor(Faded(Color(tint.r, tint.g, tint.b, 165), alpha));
		target.draw(line);
	}
	for (int i = 0; i < c.starCount; i++)
	{
		if (c.lineCount && drawn >= 1) lit[i] = 1;   // (stars without a line, like the eyes, come last)
		if (lit[i] > 0) DrawConStar(target, center + c.stars[i] * size, 2.2f + 1.3f * SpaceHash(i * 13 + c.starCount), time, i, tint, alpha * lit[i]);
	}
}

// ==========================================
// THE RIDE THROUGH THE STARS (in the middle of the flight)
// ==========================================

const float STARS_FADE = 1.7f;       // the night comes and goes this slowly
const float STARS_TIME = 25.0f;      // the whole night

struct StarMoment { const Constellation* shape; float from, drawTime, until; Vector2f at; float size; };

// feet and scale: the friend in the world's camera, so he does not jump when the night fades in
inline void DrawStarRide(RenderTarget& target, float t, float time, Vector2f feet, float scale)
{
	LoadOutroArt();
	float alpha = min(SmoothStep(t / STARS_FADE), SmoothStep((STARS_TIME - t) / STARS_FADE));
	if (alpha <= 0) return;

	DrawSpaceSky(target, time, (STARS_TIME + 5 - t) * 26, alpha);
	DrawOutroGlow(target, { 380, 250 }, 620, Faded(Color(70, 80, 190, 70), alpha));    // the milky way
	DrawOutroGlow(target, { 980, 130 }, 520, Faded(Color(120, 70, 170, 55), alpha));

	const StarMoment MOMENTS[] = {
		{ &CON_SHIP,    2.6f,  2.8f, 9.0f,  { 330, 250 }, 150 },
		{ &CON_LANTERN, 9.4f,  2.8f, 15.6f, { 350, 262 }, 145 },
		{ &CON_US,      15.8f, 3.8f, 25.0f, { 385, 282 }, 172 },
	};
	for (const StarMoment& m : MOMENTS)
	{
		if (t < m.from || t > m.until) continue;
		float a = alpha * min(1.f, (m.until - t) / 1.0f);
		DrawConstellation(target, *m.shape, m.at + Vector2f((t - m.from) * 9, 0), m.size, time, SmoothStep((t - m.from) / m.drawTime), a);
	}
	// the heart above the two of them comes last
	float beat = 1 + 0.05f * sin(time * 4);
	DrawConstellation(target, CON_HEART, Vector2f(385 + 0.33f * 172, 282 - 0.52f * 172) + Vector2f((t - 15.8f) * 9, 0), 40 * beat, time,
		SmoothStep((t - 19.8f) / 1.6f), alpha, Color(255, 140, 170));

	// a shooting star now and then
	float shoot = fmod(t + 2.5f, 6.5f);
	if (shoot < 0.7f)
	{
		Vector2f head = { 200 + shoot * 900, 90 + shoot * 190 };
		Vertex tail[2] = { Vertex{ head, Faded(Color(255, 255, 255, 230), alpha * (1 - shoot / 0.7f)) }, Vertex{ head - Vector2f(130, 28), Color(255, 255, 255, 0) } };
		target.draw(tail, 2, PrimitiveType::Lines);
	}

	// They fly above a sea of clouds
	for (int row = 0; row < 3 && outroArt.hasClouds; row++)
	{
		const float SPAN = WIDTH + 1100;
		for (int i = 0; i < 6; i++)
		{
			const Texture& art = outroArt.cloud[(i + row) % 2];
			float k = 1.7f + row * 0.5f;
			float x = fmod(i * SPAN / 6 + row * 170 + t * (28 + row * 34), SPAN) - 900;
			Sprite s(art);
			s.setScale({ k, k });
			s.setPosition({ x, 490.f + row * 42 + (i % 2) * 22 + sin(time * 0.5f + i + row) * 5 });
			s.setColor(Faded(row == 0 ? Color(64, 80, 150) : row == 1 ? Color(86, 106, 182) : Color(112, 136, 212), alpha * 0.8f));
			target.draw(s);
		}
	}

	// The friend with the prince on its head
	float near = min(SmoothStep((t - STARS_FADE) / 2.6f), SmoothStep((STARS_TIME - STARS_FADE - t) / 2.6f));
	Vector2f p = feet + (Vector2f(930, 455 + sin(time * 1.6f) * 14) - feet) * near;
	float s = scale + (1.3f - scale) * near;   // screen pixels per world pixel
	for (int i = 12; i > 0; i--)   // warm star dust behind them
		DrawOutroGlow(target, p + Vector2f(i * 30.f * s, -26 * FRIEND_RIDE_SCALE * s + sin(time * 2.2f - i * 0.35f) * 7), (62 - i * 4.f) * s, Faded(Color(255, 150, 70, 34), alpha));
	DrawFriendSprite(target, p, FRIEND_RIDE_SCALE * s, time, 2.4f, true, (uint8_t)(255 * alpha));
	DrawPrincePicture(target, p + Vector2f(-7, -40 * FRIEND_RIDE_SCALE + 6) * s, PRINCE_DRAW_HEIGHT * s, time, false, true, alpha);
}

// ==========================================
// TWO LITTLE WORLDS (after the prince is home)
// ==========================================

// A point standing on a ball, "angle" degrees from its top
inline Vector2f OnPlanet(Vector2f center, float radius, float angle)
{
	float a = angle * 3.14159f / 180;
	return center + Vector2f(sin(a), -cos(a)) * radius;
}

// The friend on its own planet at night: it lights the lantern, and far away the moon answers
inline void DrawFriendsNight(RenderTarget& target, float t, float time, float lightAt)
{
	const Vector2f PLANET = { 520, 760 };
	const float R = 400;
	DrawSpaceSky(target, time);
	const Vector2f MOON = { 1070, 205 };
	DrawHomeMoon(target, MOON, 62, time);
	float light = SmoothStep((t - lightAt) / 0.7f);
	DrawIcePlanet(target, PLANET, R, time);
	Vector2f feet = OnPlanet(PLANET, R - 10, 6);
	DrawOutroGlow(target, feet + Vector2f(70, -4), 170, Faded(Color(40, 130, 255, 110), light), false);   // blue light on the snow
	DrawFriendSprite(target, feet, 3.2f * (1 + 0.03f * light * fabs(sin(max(0.f, t - lightAt) * 5)) * max(0.f, 1 - (t - lightAt) / 2)), time, 1.2f);
	DrawGiftLantern(target, feet + Vector2f(76, -84), 72, light, time);

	// The answer: a small blue light on the moon
	float answer = SmoothStep((t - lightAt - 1.8f) / 0.6f) * (0.7f + 0.3f * sin(time * 5));
	if (answer > 0) DrawConStar(target, MOON + Vector2f(-22, -64), 2.6f, time, 3, Color(90, 170, 255), answer);
}

// Both worlds in one picture: they look at each other, and the stars draw a bridge between them
inline void DrawTwoWorlds(RenderTarget& target, float t, float time)
{
	const Vector2f ICE = { 225, 745 }, MOON = { 1070, 745 };
	const float ICE_R = 310, MOON_R = 275;
	DrawSpaceSky(target, time);
	DrawOutroGlow(target, { 650, 260 }, 520, Color(70, 80, 190, 60));
	DrawIcePlanet(target, ICE, ICE_R, time);
	DrawHomeMoon(target, MOON, MOON_R, time);

	Vector2f friendFeet = OnPlanet(ICE, ICE_R - 8, 16), princeFeet = OnPlanet(MOON, MOON_R - 9, -20);
	float wave = (t > 4.4f && t < 6.2f) ? fabs(sin((t - 4.4f) * 3.14159f / 0.6f)) : 0;      // he jumps to say hello...
	float answer = (t > 5.6f && t < 7.6f) ? fabs(sin((t - 5.6f) * 3.14159f / 0.66f)) : 0;   // ...and it bounces back
	Vector2f lantern = friendFeet + Vector2f(62, -66 - answer * 8);

	// The bridge of stars: from the lantern up to the heart, and down to the prince
	const Vector2f TOP = { 648, 300 };
	const int EACH = 7;
	for (int side = 0; side < 2; side++)
	{
		Vector2f a = side == 0 ? lantern + Vector2f(34, -6) : TOP + Vector2f(78, 14);
		Vector2f b = side == 0 ? TOP + Vector2f(-78, 14) : princeFeet + Vector2f(-34, -92);
		Vector2f bend = (a + b) / 2.f + Vector2f(0, -46);
		for (int i = 0; i < EACH; i++)
		{
			float u = i / (float)(EACH - 1), on = SmoothStep((t - 1.6f - (side * EACH + i) * 0.22f) / 0.5f);
			Vector2f p = a * ((1 - u) * (1 - u)) + bend * (2 * u * (1 - u)) + b * (u * u);
			if (on > 0) DrawConStar(target, p, 1.7f + SpaceHash(i + side * 9), time, i + side * 7, Color(110, 180, 255), on);
		}
	}
	DrawConstellation(target, CON_HEART, TOP, 52 * (1 + 0.05f * sin(time * 3.2f)), time, SmoothStep((t - 4.0f) / 2.2f), 1, Color(255, 140, 170));

	DrawOutroGlow(target, friendFeet + Vector2f(55, 0), 130, Color(40, 130, 255, 110), false);
	DrawFriendSprite(target, friendFeet - Vector2f(0, answer * 8), 2.5f, time, 1.2f + answer);
	DrawGiftLantern(target, lantern, 58, 1, time);
	DrawPrincePicture(target, princeFeet - Vector2f(0, wave * 26), 104, time, wave > 0.15f, true);
}
