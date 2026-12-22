#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include "../../Environment.h"   // the team's levels: parts, hazards, gates, pushables, fire wall
#include "../../Movement.h"      // the team's player (read only: grounded, velocity, hp, dying)
#include "../Core/Game.h"
#include "LevelAnchors.h"   // the cave and the fire wall's ground, read from the level

using namespace sf;
using namespace std;

// ==========================================
// JUICE: the game answers every action with a little punch
// ==========================================
// Nothing here changes the rules. It only watches what happens and answers with feedback:
//   - a hit: the world stops for a blink (hit-stop), a flash, a shake, ice shards from the prince
//   - a ship part: a tiny stop, slow motion, golden rays, a ring and sparkles, a warm flash, a zoom punch
//   - feet: snow puffs on landing (bigger from higher), on jumping, and little kicks while running
//   - the world: falling crystals shatter into shards, a sinking gate rumbles and throws up snow,
//     the pushed rock leaves a trail of snow, the friend's fire wall bursts up with embers,
//     a button puffs, the prince sparkles back in after a respawn
//
// Use (GameScreen.cpp): JuiceTimeScale for the world's clock; WatchPlayerForJuice + WatchWorldForJuice every
// fixed step during play; UpdateJuice every frame; DrawJuiceWorld after the world, DrawJuiceScreen over it.
// Included only by GameScreen.cpp (header-only on purpose: no project file changes needed).

// ==========================================
// SETTINGS (tune freely)
// ==========================================

const float HIT_STOP = 0.09f;              // seconds the world stops when the prince is hit
const float PICKUP_STOP = 0.06f;           // ...when he grabs a ship part
const float PICKUP_SLOW_TIME = 0.5f;       // then slow motion for this long...
const float PICKUP_SLOW_SCALE = 0.35f;     // ...at this speed, easing back to normal
const float LAND_PUFF_SPEED = 260;         // falling faster than this makes a landing puff
const float BIG_LANDING_SPEED = 700;       // ...and faster than this also shakes the camera a little
const float RUN_PUFF_EVERY = 0.14f;        // seconds between two snow kicks while running
const float ZOOM_PUNCH = 0.05f;            // how much the camera zooms in on a pickup (0.05 = 5%)
const int JUICE_PARTICLES_MAX = 600;

// ==========================================
// DATA
// ==========================================

enum JuiceShape { JUICE_PUFF, JUICE_SHARD, JUICE_SPARK, JUICE_RAY };

struct JuiceParticle
{
	Vector2f position;
	Vector2f velocity;
	float gravity = 0;
	float drag = 0;          // how fast it slows down (per second)
	float age = 0;
	float life = 0.5f;
	float size = 4;
	float sizeEnd = 4;
	float rotation = 0;
	float spin = 0;
	Color color = Color::White;
	JuiceShape shape = JUICE_PUFF;
	bool additive = false;
};

struct JuiceRing { Vector2f position; float age = 0; float life = 0.5f; float radius = 60; Color color; };

struct Juice
{
	vector<JuiceParticle> particles;
	vector<JuiceRing> rings;

	float freeze = 0;          // hit-stop: seconds the world stays still
	float slowLeft = 0;        // slow motion: seconds left
	float slowTime = 1;
	float shakeLeft = 0, shakeTime = 1, shakeStrength = 0;
	float flash = 0;           // 0..1 full-screen flash
	Color flashColor = Color::White;
	float zoom = 0;            // 0..1 zoom punch
	float time = 0;

	// What the player and the world were like a step ago (to notice changes)
	bool watching = false;
	bool wasGrounded = true;
	float lastFallSpeed = 0;
	int lastHp = 3;
	bool wasDying = false;
	Vector2f lastPosition;
	float runWait = 0;
	vector<bool> partWasTaken;
	vector<float> crystalLastY;
	vector<float> gateLastOpen;
	vector<float> pushLastX;
	vector<bool> buttonWasDown;
	bool fireWasOn = false;
	float gateDustWait = 0;
	float rockDustWait = 0;
};

static Juice juice;

// ==========================================
// HELPERS
// ==========================================

static float JuiceRandom(float lo, float hi)
{
	return lo + (hi - lo) * (rand() / (float)RAND_MAX);
}

static bool JuiceInCave(const LevelEnvironment& env, float x)
{
	return LevelInCave(env, x);
}

// Snow outside, cold blue dust in the cave
static Color PuffColor(const LevelEnvironment& env, float x)
{
	return JuiceInCave(env, x) ? Color(150, 172, 205) : Color(222, 234, 250);   // a cool tint so it shows on white snow
}

static void AddParticle(Juice& j, const JuiceParticle& p)
{
	if ((int)j.particles.size() < JUICE_PARTICLES_MAX) j.particles.push_back(p);
}

static void Shake(Juice& j, float seconds, float strength)
{
	if (strength >= j.shakeStrength * (j.shakeLeft / max(0.001f, j.shakeTime)))   // a stronger shake wins
	{
		j.shakeLeft = seconds;
		j.shakeTime = seconds;
		j.shakeStrength = strength;
	}
}

static void Flash(Juice& j, float amount, Color color)
{
	if (amount >= j.flash)
	{
		j.flash = amount;
		j.flashColor = color;
	}
}

static void AddRing(Juice& j, Vector2f position, float radius, float life, Color color)
{
	JuiceRing r;
	r.position = position;
	r.radius = radius;
	r.life = life;
	r.color = color;
	j.rings.push_back(r);
}

// A burst of snow puffs: count puffs from "at", thrown "up" (pixels/s) and spread sideways
static void SnowBurst(Juice& j, Vector2f at, int count, float spread, float up, Color color, float size = 4)
{
	for (int i = 0; i < count; i++)
	{
		JuiceParticle p;
		p.position = at + Vector2f(JuiceRandom(-6, 6), JuiceRandom(-2, 2));
		p.velocity = { JuiceRandom(-spread, spread), -JuiceRandom(up * 0.3f, up) };
		p.gravity = 380;
		p.drag = 3.5f;
		p.life = JuiceRandom(0.35f, 0.7f);
		p.size = size * 1.4f * JuiceRandom(0.6f, 1.1f);
		p.sizeEnd = p.size * 2.2f;
		p.color = color;
		AddParticle(j, p);
	}
}

// Sharp ice shards flying out of "at"
static void IceShards(Juice& j, Vector2f at, int count, float speed, Color color)
{
	for (int i = 0; i < count; i++)
	{
		float a = JuiceRandom(-3.14159f, 0.2f);   // mostly upwards
		JuiceParticle p;
		p.position = at;
		p.velocity = Vector2f(cosf(a), sinf(a)) * JuiceRandom(speed * 0.4f, speed);
		p.gravity = 900;
		p.drag = 1;
		p.life = JuiceRandom(0.4f, 0.8f);
		p.size = JuiceRandom(3, 6);
		p.sizeEnd = p.size * 0.6f;
		p.rotation = JuiceRandom(0, 360);
		p.spin = JuiceRandom(-720, 720);
		p.color = color;
		p.shape = JUICE_SHARD;
		AddParticle(j, p);
	}
}

// Glowing sparks (additive): "rise" > 0 makes them float up like embers
static void Sparks(Juice& j, Vector2f at, int count, float speed, Color color, float rise = 0, float life = 0.6f)
{
	for (int i = 0; i < count; i++)
	{
		float a = JuiceRandom(0, 6.2831853f);
		JuiceParticle p;
		p.position = at;
		p.velocity = Vector2f(cosf(a), sinf(a)) * JuiceRandom(speed * 0.3f, speed) + Vector2f(0, -rise);
		p.gravity = rise > 0 ? -40.f : 200.f;
		p.drag = 2.5f;
		p.life = JuiceRandom(life * 0.6f, life);
		p.size = JuiceRandom(1.5f, 3.2f);
		p.sizeEnd = 0.5f;
		p.color = color;
		p.shape = JUICE_SPARK;
		p.additive = true;
		AddParticle(j, p);
	}
}

// Light rays bursting out of "at" (the ship part)
static void Rays(Juice& j, Vector2f at, int count, float length, Color color)
{
	for (int i = 0; i < count; i++)
	{
		JuiceParticle p;
		p.position = at;
		p.rotation = i * 360.f / count + JuiceRandom(-8, 8);
		p.life = JuiceRandom(0.35f, 0.55f);
		p.size = length * JuiceRandom(0.7f, 1.2f);
		p.sizeEnd = p.size * 1.6f;
		p.color = color;
		p.shape = JUICE_RAY;
		p.additive = true;
		AddParticle(j, p);
	}
}

// ==========================================
// THE WORLD'S CLOCK
// ==========================================

// Multiply the game's frame time by this: 0 during a hit-stop, below 1 in slow motion, else 1
static float JuiceTimeScale(const Juice& j)
{
	if (j.freeze > 0) return 0;
	if (j.slowLeft > 0)
	{
		float k = 1 - j.slowLeft / j.slowTime;           // 0 at the start of the slow motion -> 1 at its end
		return PICKUP_SLOW_SCALE + (1 - PICKUP_SLOW_SCALE) * k * k;
	}
	return 1;
}

// The camera shake to add this frame
static Vector2f GetJuiceShake(const Juice& j)
{
	if (j.shakeLeft <= 0) return { 0, 0 };
	float s = j.shakeStrength * (j.shakeLeft / j.shakeTime);
	return { sinf(j.time * 83) * s, cosf(j.time * 67) * s * 0.7f };
}

// The camera zoom for the pickup punch (1 = normal, smaller = closer)
static float GetJuiceZoom(const Juice& j)
{
	return 1 - ZOOM_PUNCH * j.zoom;
}

static void ResetJuice(Juice& j)
{
	j.particles.clear();
	j.rings.clear();
	j.freeze = 0;
	j.slowLeft = 0;
	j.shakeLeft = 0;
	j.flash = 0;
	j.zoom = 0;
	j.watching = false;
	j.partWasTaken.clear();
	j.crystalLastY.clear();
	j.gateLastOpen.clear();
	j.pushLastX.clear();
	j.buttonWasDown.clear();
}

// ==========================================
// WATCHING (every fixed step during play)
// ==========================================

static void WatchPlayerForJuice(Juice& j, const Player& player, const LevelEnvironment& env, float dt)
{
	FloatRect box = player.shape.getGlobalBounds();
	Vector2f feet = { box.position.x + box.size.x / 2, box.position.y + box.size.y };
	Vector2f center = box.position + box.size / 2.f;
	Color puff = PuffColor(env, feet.x);
	if (!j.watching)
	{
		j.watching = true;
		j.wasGrounded = player.isGrounded;
		j.lastHp = player.hp;
		j.wasDying = player.isDying;
		j.lastPosition = feet;
	}

	// Respawned at a lantern (a big jump in position, not dying any more): he sparkles back in.
	// (Not when the igloo door moves him into the cave: doorStage is set then.)
	float jumped = fabsf(feet.x - j.lastPosition.x) + fabsf(feet.y - j.lastPosition.y);
	if (jumped > 250 && !player.isDying && env.doorStage == 0)
	{
		Sparks(j, center, 26, 140, Color(200, 235, 255), 30, 0.8f);
		AddRing(j, center, 70, 0.5f, Color(210, 240, 255));
		SnowBurst(j, feet, 8, 90, 120, puff);
	}

	// Landing: a puff from the feet, bigger from higher; a hard landing also shakes the camera a little
	if (player.isGrounded && !j.wasGrounded && j.lastFallSpeed > LAND_PUFF_SPEED)
	{
		float k = min(1.f, (j.lastFallSpeed - LAND_PUFF_SPEED) / 700);
		SnowBurst(j, feet, 6 + (int)(10 * k), 70 + 90 * k, 60 + 90 * k, puff, 3.5f + 2 * k);
		if (j.lastFallSpeed > BIG_LANDING_SPEED) Shake(j, 0.15f, 3 + 3 * k);
	}

	// Jumping: a small push of snow from the feet
	if (!player.isGrounded && j.wasGrounded && player.velocity.y < -200)
		SnowBurst(j, feet, 6, 60, 40, puff, 3);

	// Running: little kicks of snow behind the feet
	j.runWait -= dt;
	if (player.isGrounded && fabsf(player.velocity.x) > 60 && j.runWait <= 0)
	{
		j.runWait = RUN_PUFF_EVERY;
		JuiceParticle p;
		p.position = feet + Vector2f(-player.facing * 6, -1);
		p.velocity = { -player.facing * JuiceRandom(30, 70), -JuiceRandom(20, 55) };
		p.gravity = 300;
		p.drag = 3;
		p.life = JuiceRandom(0.3f, 0.45f);
		p.size = JuiceRandom(2, 3.2f);
		p.sizeEnd = p.size * 2;
		p.color = puff;
		AddParticle(j, p);
	}

	// Hit: the world stops for a blink, a flash, a shake, and shards burst out of him
	if (player.hp < j.lastHp)
	{
		j.freeze = HIT_STOP;
		Flash(j, 0.45f, Color(255, 255, 255));
		Shake(j, 0.28f, 7);
		IceShards(j, center, 12, 320, Color(205, 235, 255));
		Sparks(j, center, 10, 200, Color(255, 255, 255));
		AddRing(j, center, 55, 0.3f, Color(255, 255, 255));
	}

	// Death: a bigger cold burst
	if (player.isDying && !j.wasDying)
	{
		Flash(j, 0.55f, Color(210, 240, 255));
		Shake(j, 0.4f, 9);
		IceShards(j, center, 22, 380, Color(220, 242, 255));
		AddRing(j, center, 110, 0.5f, Color(200, 235, 255));
	}

	j.wasGrounded = player.isGrounded;
	j.lastFallSpeed = player.velocity.y;
	j.lastHp = player.hp;
	j.wasDying = player.isDying;
	j.lastPosition = feet;
}

static void WatchWorldForJuice(Juice& j, const LevelEnvironment& env, const FloatRect& prince, float cameraLeft,
	float cameraRight, float dt)
{
	if (j.partWasTaken.size() != env.parts.size())
	{
		j.partWasTaken.clear();
		for (const ShipPart& p : env.parts) j.partWasTaken.push_back(p.collected);
	}
	if (j.crystalLastY.size() != env.hazards.size())
	{
		j.crystalLastY.clear();
		for (const Hazard& h : env.hazards) j.crystalLastY.push_back(h.position.y);
	}
	if (j.gateLastOpen.size() != env.gates.size())
	{
		j.gateLastOpen.clear();
		for (const Gate& g : env.gates) j.gateLastOpen.push_back(g.openAmount);
	}
	if (j.pushLastX.size() != env.pushables.size())
	{
		j.pushLastX.clear();
		for (const PushableObject& o : env.pushables) j.pushLastX.push_back(o.position.x);
	}
	if (j.buttonWasDown.size() != env.buttons.size())
	{
		j.buttonWasDown.clear();
		for (const Button& b : env.buttons) j.buttonWasDown.push_back(b.isPressed);
	}
	float princeX = prince.position.x + prince.size.x / 2;

	// A ship part: a tiny stop, then slow motion, golden rays, a ring, sparkles, a warm flash and a zoom punch
	for (int i = 0; i < (int)env.parts.size(); i++)
	{
		if (env.parts[i].collected && !j.partWasTaken[i])
		{
			Vector2f at = env.parts[i].position;
			j.freeze = max(j.freeze, PICKUP_STOP);
			j.slowLeft = PICKUP_SLOW_TIME;
			j.slowTime = PICKUP_SLOW_TIME;
			j.zoom = 1;
			Flash(j, 0.3f, Color(255, 225, 150));
			Rays(j, at, 14, 70, Color(255, 220, 140));
			AddRing(j, at, 90, 0.6f, Color(255, 225, 150));
			Sparks(j, at, 34, 260, Color(255, 215, 120), 20, 0.9f);
		}
		j.partWasTaken[i] = env.parts[i].collected;
	}

	// Falling crystals that smash on the floor near the screen: shards and a puff of ice dust
	for (int i = 0; i < (int)env.hazards.size(); i++)
	{
		const Hazard& h = env.hazards[i];
		if (!h.isFalling) continue;
		float x = h.position.x + h.size.x / 2;
		bool landed = j.crystalLastY[i] > h.startY + 60 && h.position.y <= h.startY + 1;   // it just hit the floor
		if (landed && x > cameraLeft - 50 && x < cameraRight + 50)
		{
			Vector2f floor = { x, h.maxY + h.size.y };
			IceShards(j, floor, 10, 260, Color(190, 228, 255));
			SnowBurst(j, floor, 6, 80, 60, Color(200, 225, 250), 3);
			if (fabsf(x - princeX) < 260) Shake(j, 0.12f, 3.5f);
		}
		j.crystalLastY[i] = h.position.y;
	}

	// A sinking gate: rumbles and throws up snow at its base while it moves
	j.gateDustWait -= dt;
	for (int i = 0; i < (int)env.gates.size(); i++)
	{
		const Gate& g = env.gates[i];
		bool moving = g.openAmount > j.gateLastOpen[i] + 0.0001f;
		if (moving)
		{
			Shake(j, 0.1f, 2.5f);
			if (j.gateDustWait <= 0)
				SnowBurst(j, { g.position.x + g.size.x / 2, g.position.y + g.size.y }, 3, 70, 70, Color(235, 244, 252), 3.5f);
		}
		j.gateLastOpen[i] = g.openAmount;
	}
	if (j.gateDustWait <= 0) j.gateDustWait = 0.06f;

	// The pushed rock: a trail of snow at its base
	j.rockDustWait -= dt;
	for (int i = 0; i < (int)env.pushables.size(); i++)
	{
		const PushableObject& o = env.pushables[i];
		float moved = o.position.x - j.pushLastX[i];
		if (fabsf(moved) > 0.2f && fabsf(moved) < 20 && j.rockDustWait <= 0)
		{
			float side = moved > 0 ? o.position.x : o.position.x + o.size.x;   // the back edge
			Vector2f base = { side, o.position.y + o.size.y };
			SnowBurst(j, base, 2, 40, 45, PuffColor(env, base.x), 3);
			SnowBurst(j, { o.position.x + o.size.x / 2, base.y }, 1, 30, 25, PuffColor(env, base.x), 2.5f);
			j.rockDustWait = 0.08f;
		}
		j.pushLastX[i] = o.position.x;
	}

	// A button goes down: a ring of snow
	for (int i = 0; i < (int)env.buttons.size(); i++)
	{
		const Button& b = env.buttons[i];
		if (b.isPressed && !j.buttonWasDown[i])
		{
			Vector2f top = { b.position.x + b.size.x / 2, b.position.y };
			SnowBurst(j, top, 10, 110, 50, Color(240, 247, 255), 3);
			AddRing(j, top, 40, 0.3f, Color(255, 255, 255));
		}
		j.buttonWasDown[i] = b.isPressed;
	}

	// The friend's fire wall bursts up: a big shake, a warm flash, embers rising
	if (env.fireWallOn && !j.fireWasOn)
	{
		Shake(j, 0.5f, 9);
		Flash(j, 0.35f, Color(255, 170, 80));
		for (int k = 0; k < 4; k++)
			Sparks(j, { env.fireWallX + JuiceRandom(-60, 60), FireWallGroundY(env) - k * 90.f }, 14, 120, Color(255, 170, 70), 90, 1.4f);
	}
	j.fireWasOn = env.fireWallOn;
}

// ==========================================
// UPDATE (every frame)
// ==========================================

// realDt = the real frame time; the particles move on the world's clock (they stop in a hit-stop too)
static void UpdateJuice(Juice& j, float realDt)
{
	j.time += realDt;
	j.freeze = max(0.f, j.freeze - realDt);
	float dt = realDt * JuiceTimeScale(j);
	if (j.freeze <= 0) j.slowLeft = max(0.f, j.slowLeft - realDt);
	j.shakeLeft = max(0.f, j.shakeLeft - realDt);
	j.flash = max(0.f, j.flash - realDt * 3.5f);
	j.zoom = max(0.f, j.zoom - realDt * 2.2f);

	for (int i = (int)j.particles.size() - 1; i >= 0; i--)
	{
		JuiceParticle& p = j.particles[i];
		p.age += dt;
		if (p.age >= p.life)
		{
			j.particles.erase(j.particles.begin() + i);
			continue;
		}
		p.velocity.y += p.gravity * dt;
		p.velocity *= max(0.f, 1 - p.drag * dt);
		p.position += p.velocity * dt;
		p.rotation += p.spin * dt;
	}
	for (int i = (int)j.rings.size() - 1; i >= 0; i--)
		if ((j.rings[i].age += dt) >= j.rings[i].life) j.rings.erase(j.rings.begin() + i);
}

// ==========================================
// DRAWING
// ==========================================

static void DrawJuiceParticle(RenderTarget& target, const JuiceParticle& p)
{
	float k = p.age / p.life;
	float size = p.size + (p.sizeEnd - p.size) * k;
	Color c = p.color;
	float fade = (p.shape == JUICE_PUFF) ? (1 - k) * (1 - k) : 1 - k;
	c.a = (uint8_t)(c.a * fade * (p.shape == JUICE_PUFF ? 0.85f : 1.f));
	RenderStates states = p.additive ? RenderStates(BlendAdd) : RenderStates::Default;

	if (p.shape == JUICE_SHARD)
	{
		ConvexShape shard(3);
		shard.setPoint(0, { 0, -size });
		shard.setPoint(1, { size * 0.45f, size * 0.6f });
		shard.setPoint(2, { -size * 0.45f, size * 0.6f });
		shard.setPosition(p.position);
		shard.setRotation(degrees(p.rotation));
		shard.setFillColor(c);
		target.draw(shard, states);
	}
	else if (p.shape == JUICE_RAY)
	{
		// A thin wedge of light from the centre outwards, growing and fading
		float a = p.rotation * 3.14159f / 180;
		Vector2f dir = { cosf(a), sinf(a) }, side = { -dir.y, dir.x };
		float start = 14 + size * 0.2f * k;
		VertexArray ray(PrimitiveType::Triangles, 3);
		Color tip = c;
		tip.a = 0;
		ray[0] = Vertex{ p.position + dir * start + side * 4.f, c };
		ray[1] = Vertex{ p.position + dir * start - side * 4.f, c };
		ray[2] = Vertex{ p.position + dir * (start + size), tip };
		target.draw(ray, states);
	}
	else
	{
		CircleShape dot(size);
		dot.setOrigin({ size, size });
		dot.setPosition(p.position);
		dot.setFillColor(c);
		target.draw(dot, states);
	}
}

// In the world (camera view), after the world
static void DrawJuiceWorld(RenderTarget& target, const Juice& j)
{
	for (const JuiceParticle& p : j.particles) DrawJuiceParticle(target, p);
	for (const JuiceRing& r : j.rings)
	{
		float k = r.age / r.life;
		float radius = r.radius * (0.3f + 0.7f * (1 - (1 - k) * (1 - k)));
		CircleShape ring(radius);
		ring.setOrigin({ radius, radius });
		ring.setPosition(r.position);
		ring.setFillColor(Color::Transparent);
		ring.setOutlineThickness(3 * (1 - k) + 0.5f);
		Color c = r.color;
		c.a = (uint8_t)(220 * (1 - k));
		ring.setOutlineColor(c);
		target.draw(ring, BlendAdd);
	}
}

// Over the screen: the flash
static void DrawJuiceScreen(RenderTarget& target, const Juice& j)
{
	if (j.flash <= 0.01f) return;
	RectangleShape flash({ (float)WIDTH, (float)HEIGHT });
	Color c = j.flashColor;
	c.a = (uint8_t)(255 * min(1.f, j.flash) * 0.6f);
	flash.setFillColor(c);
	target.draw(flash, BlendAdd);
}
