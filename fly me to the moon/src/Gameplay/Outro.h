#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <cmath>
#include <algorithm>
#include "../../Environment.h"   // the team's levels: the friend, the fire wall, the ships
#include "../Core/Game.h"
#include "../UI/Hud.h"
#include "WordMoments.h"   // WHOOSH / KA-CHUNK / VROOM words
#include "LevelAnchors.h"  // the ground, the fire wall and what to fly over, read from the level (no fixed positions)

using namespace sf;
using namespace std;

// ==========================================
// OUTRO: "Ride Home", the ending cutscene (design: Wiki/90 Development/Outro Shot List)
// ==========================================
// Starts when the player has all 3 parts after the friend's fire wall (the fin pickup).
// The player jumps on the friend, it flies them to the ship, the parts go into the ship, and he flies home.
//
// TWO ENDINGS to try out (change outroEnding below and press F5):
//   ENDING_SHIP_AT_LEVEL_END   - fly to the repaired ship at the end of Level 3 (where it is now)
//   ENDING_BACK_TO_CRASH_SITE  - fly back over the whole journey to the crashed ship in Level 1
//
// Only art that already exists or is already planned is used; everything else is camera work and code.
// Esc skips to the credits. Key 4 (in GameScreen.cpp) jumps straight to the end of Level 3 to test it.
// Included only by GameScreen.cpp (header-only on purpose: no project file changes needed).

enum OutroEnding { ENDING_SHIP_AT_LEVEL_END, ENDING_BACK_TO_CRASH_SITE };

// ==========================================
// SETTINGS
// ==========================================

static OutroEnding outroEnding = ENDING_BACK_TO_CRASH_SITE;   // <- which ending to play (try both)

const float OUTRO_CLEARANCE = 300;         // the friend flies at least this high above anything solid below it
const float LETTERBOX_HEIGHT = 70;         // black cinema bars, screen pixels
const float NORMAL_VIEW_HEIGHT = 600;      // same as GameScreen's VIEW_HEIGHT

// How long each shot lasts (seconds)
const float QUIET_TIME = 3.2f;
const float TAKEOFF_TIME = 2.2f;
const float FLIGHT_TIME_BACK = 8.5f;       // the long flight back to the crash site
const float FLIGHT_TIME_SHORT = 6.0f;      // the loop over Level 3 to the ship at the end
const float LAND_TIME = 1.8f;
const float REPAIR_FIRST_PART = 0.6f;    // when the 1st part leaves its HUD slot
const float REPAIR_PART_FLIGHT = 0.95f;  // matches PartsMerging.wav build-up (0.0s -> 0.95s)
const float REPAIR_PART_GAP = 1.15f;     // spacing between parts so each clip finishes cleanly
const float REPAIR_COMPLETE_TIME = 4.2f; // when the ship snaps into RepairedShip after part 3 lands
const float REPAIR_TIME = 5.0f;
const float GOODBYE_TIME = 3.4f;
const float LIFTOFF_TIME = 4.6f;

// ==========================================
// DATA
// ==========================================

enum OutroShot { SHOT_NONE, SHOT_QUIET, SHOT_JUMP_ON, SHOT_TAKEOFF, SHOT_FLIGHT, SHOT_LAND, SHOT_REPAIR, SHOT_GOODBYE, SHOT_LIFTOFF };

const int TRAIL_LENGTH = 28;
const int MAX_PATH_POINTS = 8;

struct Outro
{
	OutroShot shot = SHOT_NONE;
	float shotTime = 0;
	float time = 0;
	bool jumpPressed = false;
	bool finished = false;

	float groundY = 460;         // the ground where the ending starts (by the fire wall), read from the level

	// The friend (its feet) and the prince (top-left of his box)
	Vector2f friendFeet;
	Vector2f friendFrom;
	float friendPulse = 0;
	Vector2f princePos;
	Vector2f princeFrom;
	bool riding = false;
	float princeAlpha = 1;

	// The ship (an entry in the level's decoration list)
	int shipIndex = -1;
	Vector2f shipFeet;
	bool shipRepaired = false;
	bool partMergePlayed[PART_COUNT] = {};
	bool launchPlayed = false;

	// The flight path
	Vector2f path[MAX_PATH_POINTS];
	int pathCount = 0;
	float flightTime = 0;

	// Camera (the outro drives GameScreen's camera while it plays)
	Vector2f cameraCenter;
	float viewHeight = NORMAL_VIEW_HEIGHT;
	Vector2f cameraFrom;
	float viewHeightFrom = NORMAL_VIEW_HEIGHT;
	float shake = 0;
	float letterbox = 0;
	float fade = 0;

	// Glow trail behind the friend while flying
	Vector2f trail[TRAIL_LENGTH];
	int trailCount = 0;
	float trailTimer = 0;
};

// ==========================================
// SMALL HELPERS
// ==========================================

static float Ease(float t)   // smooth start and stop, t in 0..1
{
	t = clamp(t, 0.f, 1.f);
	return t * t * (3 - 2 * t);
}

static Vector2f LerpPoint(Vector2f a, Vector2f b, float t)
{
	return a + (b - a) * t;
}

// A smooth curve through 4 points (Catmull-Rom): the flight goes through every path point
static Vector2f CurvePoint(Vector2f p0, Vector2f p1, Vector2f p2, Vector2f p3, float t)
{
	float t2 = t * t, t3 = t2 * t;
	return 0.5f * ((2.f * p1) + (p2 - p0) * t + (2.f * p0 - 5.f * p1 + 4.f * p2 - p3) * t2 + (3.f * p1 - p0 - 3.f * p2 + p3) * t3);
}

static Vector2f PathPoint(const Outro& outro, float t)   // t in 0..1 along the whole path
{
	int segments = outro.pathCount - 1;
	float f = clamp(t, 0.f, 0.9999f) * segments;
	int i = (int)f;
	Vector2f p0 = outro.path[max(i - 1, 0)];
	Vector2f p1 = outro.path[i];
	Vector2f p2 = outro.path[min(i + 1, outro.pathCount - 1)];
	Vector2f p3 = outro.path[min(i + 2, outro.pathCount - 1)];
	return CurvePoint(p0, p1, p2, p3, f - i);
}

// Where the prince sits when riding (on top of the friend's back)
static Vector2f RiderPos(Vector2f friendFeet)
{
	return { friendFeet.x - PRINCE_W / 2, friendFeet.y - 51 * FRIEND_RIDE_SCALE - (PRINCE_H - 8) };
}

static float ViewWidth(float viewHeight)
{
	return viewHeight * WIDTH / HEIGHT;
}

// World position -> screen pixel, with the outro's camera
static Vector2f WorldToScreen(const Outro& outro, Vector2f world)
{
	float scale = HEIGHT / outro.viewHeight;
	float centerX = max(outro.cameraCenter.x, ViewWidth(outro.viewHeight) / 2);   // same clamp as GetOutroCamera
	Vector2f topLeft = { centerX - ViewWidth(outro.viewHeight) / 2, outro.cameraCenter.y - outro.viewHeight / 2 };
	return (world - topLeft) * scale;
}

// (HudSlotCenter, the HUD's three part slots on the screen, is in WordMoments.h)

static void StartShot(Outro& outro, OutroShot shot)
{
	outro.shot = shot;
	outro.shotTime = 0;
	outro.cameraFrom = outro.cameraCenter;
	outro.viewHeightFrom = outro.viewHeight;
}

// Which side of the ship they land on: the crash site is at the world's left edge, so land on its right
static float LandingSide()
{
	return (outroEnding == ENDING_BACK_TO_CRASH_SITE) ? 1.f : -1.f;
}

// Where the prince stands next to the ship (top-left of his box)
static Vector2f PrinceByShip(const Outro& outro)
{
	return { outro.shipFeet.x + LandingSide() * 125 - PRINCE_W / 2, outro.shipFeet.y - PRINCE_H };
}

// Ease the camera from where the shot started to a target
static void MoveCamera(Outro& outro, Vector2f target, float height, float t)
{
	outro.cameraCenter = LerpPoint(outro.cameraFrom, target, Ease(t));
	outro.viewHeight = outro.viewHeightFrom + (height - outro.viewHeightFrom) * Ease(t);
}

// ==========================================
// START / END
// ==========================================

static void ResetOutro(Outro& outro, LevelEnvironment& env)
{
	outro = Outro();
	env.outroDrawsFriend = false;
}

static bool IsOutroPlaying(const Outro& outro)
{
	return outro.shot != SHOT_NONE;
}

// All 3 parts after the friend's fire wall = the story is over
static bool ShouldStartOutro(const Outro& outro, const LevelEnvironment& env)
{
	if (IsOutroPlaying(outro) || outro.finished || !env.fireWallOn || env.gameCompleted) return false;
	for (const ShipPart& p : env.parts)
		if (!p.collected) return false;
	return true;
}

// A height to fly at over x: the wanted height, or higher if anything solid nearby is in the way
static float FlightHeight(const LevelEnvironment& env, float x, float wanted)
{
	return min(wanted, LevelHighestTop(env, x - 300, x + 300) - OUTRO_CLEARANCE);
}

static void StartOutro(Outro& outro, LevelEnvironment& env, Hud& hud, Vector2f playerPos, Vector2f cameraCenter)
{
	outro = Outro();
	env.outroDrawsFriend = true;
	outro.groundY = LevelGroundY(env, playerPos.x + PRINCE_W / 2);
	outro.friendFeet = { env.fireWallX + 70, LevelGroundY(env, env.fireWallX + 70) };
	outro.friendFrom = outro.friendFeet;
	outro.princePos = { playerPos.x, outro.groundY - PRINCE_H };
	outro.cameraCenter = cameraCenter;

	// Which ship do we fly to?
	DecorType wanted = (outroEnding == ENDING_BACK_TO_CRASH_SITE) ? DecorType::CrashedShip : DecorType::RepairedShip;
	for (int i = 0; i < (int)env.decor.size(); i++)
		if (env.decor[i].type == wanted) { outro.shipIndex = i; outro.shipFeet = env.decor[i].position; break; }
	if (outro.shipIndex < 0)   // no ship at the end of Level 3 any more: fly back to the crash site
	{
		outroEnding = ENDING_BACK_TO_CRASH_SITE;
		for (int i = 0; i < (int)env.decor.size(); i++)
			if (env.decor[i].type == DecorType::CrashedShip) { outro.shipIndex = i; outro.shipFeet = env.decor[i].position; break; }
	}

	// The flight path (world points the friend flies through). It is worked out from the level itself, so it
	// still fits when the levels change: a gentle arc between the start and the ship, lifted wherever
	// something solid (mountains, cave roofs, rocks) would be in the way.
	Vector2f start = { outro.princePos.x, outro.groundY - 380 };
	if (outroEnding == ENDING_BACK_TO_CRASH_SITE)
	{
		// Back over Level 3, the giant mountains, high over the crystal cave, down to the crash site
		Vector2f end = { outro.shipFeet.x + 420, outro.shipFeet.y - 340 };
		const float stops[5] = { 0.2f, 0.42f, 0.62f, 0.8f, 0.92f };
		outro.path[0] = start;
		for (int i = 0; i < 5; i++)
		{
			float x = start.x + (end.x - start.x) * stops[i];
			float arc = start.y + (end.y - start.y) * stops[i] - sinf(stops[i] * 3.14159f) * 170;
			outro.path[i + 1] = { x, FlightHeight(env, x, arc) };
		}
		outro.path[6] = end;
		outro.pathCount = 7;
		outro.flightTime = FLIGHT_TIME_BACK;
	}
	else
	{
		// A loop up over the chase route, then down to the ship at the end of the level
		Vector2f points[] = { start, { start.x - 700, start.y - 160 }, { start.x - 1500, start.y - 220 },
			{ start.x - 1300, start.y - 100 }, { start.x - 300, start.y - 60 }, { outro.shipFeet.x - 260, outro.shipFeet.y - 320 } };
		outro.pathCount = 6;
		for (int i = 0; i < outro.pathCount; i++)
			outro.path[i] = { points[i].x, (i == 0) ? points[i].y : FlightHeight(env, points[i].x, points[i].y) };
		outro.flightTime = FLIGHT_TIME_SHORT;
	}

	// The last part was picked up this very moment. GameScreen copies parts into the HUD only while the
	// ending is NOT playing, so fill all 3 slots here, otherwise the last one would stay empty.
	for (int i = 0; i < PART_COUNT; i++)
		game.collectedParts[i] = true;

	StartShot(outro, SHOT_QUIET);
	if (outroEnding == ENDING_BACK_TO_CRASH_SITE)
		ShowHint(hud, "ALL 3 PARTS!  BUT THE SHIP IS BACK AT THE CRASH SITE...", QUIET_TIME);
	else
		ShowHint(hud, "ALL 3 PARTS!  NOW TO THE SHIP...", QUIET_TIME);
}

// ==========================================
// UPDATE (one call per fixed step while the outro plays)
// ==========================================

static void UpdateOutro(Outro& outro, LevelEnvironment& env, Hud& hud, float dt)
{
	outro.time += dt;
	outro.shotTime += dt;
	outro.shake = max(0.f, outro.shake - dt);
	outro.letterbox = min(1.f, outro.letterbox + dt / 0.6f);
	float t = outro.shotTime;
	Vector2f princeCenter = outro.princePos + Vector2f(PRINCE_W / 2, PRINCE_H / 2);

	if (outro.shot == SHOT_QUIET)
	{
		// The friend hops over to the prince; the camera pushes in on the two of them
		Vector2f to = { outro.princePos.x - 120, LevelGroundY(env, outro.princePos.x - 120) };
		float walk = Ease(t / 2.2f);
		outro.friendFeet = LerpPoint(outro.friendFrom, to, walk);
		if (walk < 1) outro.friendFeet.y -= fabs(sin(t * 9)) * 10;
		MoveCamera(outro, { (to.x + princeCenter.x) / 2, outro.groundY - 70 }, 470, t / QUIET_TIME);
		if (t >= QUIET_TIME) StartShot(outro, SHOT_JUMP_ON);
	}
	else if (outro.shot == SHOT_JUMP_ON)
	{
		// Wait for the player to jump on (the friend wiggles)
		outro.friendPulse = 0.04f * sin(outro.time * 8);
		if (hud.hintTimeLeft < 0.5f) ShowHint(hud, "JUMP ON YOUR FRIEND!  PRESS SPACE", 1.5f);
		if (outro.jumpPressed)
		{
			outro.princeFrom = outro.princePos;
			outro.friendFrom = outro.friendFeet;
			hud.hintTimeLeft = 0;
			StartEndSong(game.audio);   // EndSong only starts once the player presses Space
			StartShot(outro, SHOT_TAKEOFF);
		}
	}
	else if (outro.shot == SHOT_TAKEOFF)
	{
		// 0 - 0.45 s: the prince hops onto its back. Then it crouches, and leaps into the sky.
		outro.friendPulse = 0;
		if (t < 0.45f)
		{
			float h = t / 0.45f;
			outro.princePos = LerpPoint(outro.princeFrom, RiderPos(outro.friendFeet), h);
			outro.princePos.y -= sin(h * 3.14159f) * 70;
		}
		else outro.riding = true;

		if (t >= 0.45f && t < 0.85f) outro.friendPulse = -0.08f * sin((t - 0.45f) / 0.4f * 3.14159f);   // crouch
		if (t >= 0.85f)
		{
			if (outro.shake <= 0 && t < 0.9f) outro.shake = 0.4f;
			if (t - dt < 0.85f)
			{
				WordWhoosh(outro.friendFrom, outro.path[0]);   // the leap: WHOOSH along its curve
				PlayFriendFlightBeginSound(game.audio);
			}
			float rise = Ease((t - 0.85f) / (TAKEOFF_TIME - 0.85f));
			outro.friendFeet = LerpPoint(outro.friendFrom, outro.path[0], rise);
		}
		MoveCamera(outro, { outro.friendFeet.x, min(outro.friendFeet.y + 40, outro.groundY - 70) }, 650, t / TAKEOFF_TIME);
		if (t >= TAKEOFF_TIME) StartShot(outro, SHOT_FLIGHT);
	}
	else if (outro.shot == SHOT_FLIGHT)
	{
		// The hero shot: zoom out wide, the world passes below
		float k = t / outro.flightTime;
		outro.friendFeet = PathPoint(outro, Ease(k));
		outro.friendFeet.y += sin(outro.time * 2.5f) * 12;   // gentle up and down

		float zoomOut = sin(clamp(k, 0.f, 1.f) * 3.14159f);  // wide in the middle of the flight
		float height = 650 + 450 * zoomOut;
		float lead = (outro.path[outro.pathCount - 1].x < outro.path[0].x) ? -ViewWidth(height) * 0.18f : ViewWidth(height) * 0.12f;
		float below = LevelGroundY(env, outro.friendFeet.x, outro.groundY) + 240;   // how far down the view may reach here
		float centerY = min(outro.friendFeet.y + height * 0.12f, below - height / 2);   // never show below the ground
		outro.cameraCenter = { outro.friendFeet.x + lead * zoomOut, centerY };
		outro.viewHeight = height;
		if (t >= outro.flightTime)
		{
			outro.friendFrom = outro.friendFeet;
			StartShot(outro, SHOT_LAND);
		}
	}
	else if (outro.shot == SHOT_LAND)
	{
		// Glide down next to the ship; the prince hops off
		Vector2f to = { outro.shipFeet.x + LandingSide() * 200, outro.shipFeet.y };
		outro.friendFeet = LerpPoint(outro.friendFrom, to, Ease(t / (LAND_TIME - 0.4f)));
		if (t >= LAND_TIME - 0.4f)
		{
			if (outro.riding) { outro.riding = false; outro.princeFrom = RiderPos(outro.friendFeet); }
			float h = (t - (LAND_TIME - 0.4f)) / 0.4f;
			outro.princePos = LerpPoint(outro.princeFrom, PrinceByShip(outro), h);
			outro.princePos.y -= sin(h * 3.14159f) * 50;
		}
		MoveCamera(outro, { outro.shipFeet.x + LandingSide() * 110, outro.shipFeet.y - 110 }, 520, t / LAND_TIME);
		if (t >= LAND_TIME)
		{
			outro.princePos = PrinceByShip(outro);
			StartShot(outro, SHOT_REPAIR);
		}
	}
	else if (outro.shot == SHOT_REPAIR)
	{
		// Each of the 3 parts leaves its HUD slot, plays PartsMerging.wav, and flies into the ship
		for (int i = 0; i < PART_COUNT; i++)
		{
			if (t >= REPAIR_FIRST_PART + i * REPAIR_PART_GAP)
			{
				game.collectedParts[i] = false;   // the slot empties as the part flies out
				if (!outro.partMergePlayed[i])
				{
					PlayPartsMergingSound(game.audio);
					outro.partMergePlayed[i] = true;
				}
			}
		}
		if (t >= REPAIR_COMPLETE_TIME && !outro.shipRepaired)
		{
			outro.shipRepaired = true;
			outro.shake = 0.3f;
			if (outro.shipIndex >= 0) env.decor[outro.shipIndex].type = DecorType::RepairedShip;
			PlayShipRepairedSound(game.audio);
		}
		if (t >= REPAIR_TIME) StartShot(outro, SHOT_GOODBYE);
	}
	else if (outro.shot == SHOT_GOODBYE)
	{
		// A close two-shot that holds still; the prince jumps for joy, then walks into the ship
		Vector2f standAt = PrinceByShip(outro);
		MoveCamera(outro, { (outro.friendFeet.x + outro.shipFeet.x) / 2, outro.shipFeet.y - 100 }, 430, t / 1.0f);
		if (t < 1.2f) outro.princePos.y = standAt.y - fabs(sin(t * 3.14159f / 0.6f)) * 30;   // two happy jumps
		outro.friendPulse = 0.05f * max(0.f, sin(t * 5));
		if (t >= 2.2f)
		{
			float walk = (t - 2.2f) / (GOODBYE_TIME - 2.2f);
			outro.princePos.x = standAt.x - LandingSide() * 90 * walk;   // walks into the ship
			outro.princeAlpha = 1 - walk;
		}
		if (t >= GOODBYE_TIME) StartShot(outro, SHOT_LIFTOFF);
	}
	else if (outro.shot == SHOT_LIFTOFF)
	{
		// The engine rumbles, the ship rises into the sky, the camera tilts up with it, fade out
		outro.princeAlpha = 0;
		if (!outro.launchPlayed)
		{
			PlayLaunchSound(game.audio);
			outro.launchPlayed = true;
		}
		if (t < 0.8f) outro.shake = 0.1f;
		if (t >= 0.8f && t - dt < 0.8f) WordLiftoff(outro.shipFeet);   // VROOM hits the ground under the ship
		float rise = (t < 0.8f) ? 0 : Ease((t - 0.8f) / (LIFTOFF_TIME - 0.8f));
		Vector2f shipNow = { outro.shipFeet.x, outro.shipFeet.y - rise * 900 };
		if (outro.shipIndex >= 0) env.decor[outro.shipIndex].position = shipNow;
		MoveCamera(outro, { outro.shipFeet.x + LandingSide() * 60, shipNow.y - 120 }, 600, t / LIFTOFF_TIME);
		outro.fade = clamp((t - (LIFTOFF_TIME - 1.0f)) / 1.0f, 0.f, 1.f);
		if (t >= LIFTOFF_TIME)
		{
			outro.shot = SHOT_NONE;
			outro.finished = true;
		}
	}

	// The animated prince rides on the friend's back: keep his box in sync with the rider seat.
	// (GameScreen draws the player sprite at princePos, so walking and riding use the same code.)
	if (outro.riding)
		outro.princePos = RiderPos(outro.friendFeet);

	// Glow trail while flying
	outro.trailTimer += dt;
	if (outro.riding && outro.trailTimer > 0.03f)
	{
		outro.trailTimer = 0;
		for (int i = TRAIL_LENGTH - 1; i > 0; i--) outro.trail[i] = outro.trail[i - 1];
		outro.trail[0] = outro.friendFeet - Vector2f(0, 26 * FRIEND_RIDE_SCALE);
		outro.trailCount = min(outro.trailCount + 1, TRAIL_LENGTH);
	}
	if (!outro.riding) outro.trailCount = max(0, outro.trailCount - 1);
}

// The camera for this frame (with a little shake)
static View GetOutroCamera(const Outro& outro)
{
	Vector2f shake = { 0, 0 };
	if (outro.shake > 0) shake = { sin(outro.time * 63) * 6 * outro.shake / 0.4f, cos(outro.time * 51) * 4 * outro.shake / 0.4f };
	Vector2f center = outro.cameraCenter;
	center.x = max(center.x, ViewWidth(outro.viewHeight) / 2);   // never show past the world's left edge
	return View(center + shake, { ViewWidth(outro.viewHeight), outro.viewHeight });
}

// ==========================================
// DRAWING
// ==========================================

// In the world (camera view): glow trail, the friend and ship effects.
// The prince himself is the animated sprite, drawn by GameScreen on top.
static void DrawOutroWorld(RenderTarget& target, const Outro& outro)
{
	// Warm glow trail (added light)
	for (int i = 0; i < outro.trailCount; i++)
	{
		float k = 1 - i / (float)TRAIL_LENGTH;
		CircleShape glow(30 * k + 6);
		glow.setOrigin({ glow.getRadius(), glow.getRadius() });
		glow.setPosition(outro.trail[i]);
		glow.setFillColor(Color((uint8_t)(70 * k), (uint8_t)(38 * k), (uint8_t)(10 * k)));
		target.draw(glow, BlendAdd);
	}

	// Engine exhaust under the rising ship
	if (outro.shot == SHOT_LIFTOFF && outro.shipIndex >= 0)
	{
		float rise = outro.shotTime < 0.8f ? 0 : Ease((outro.shotTime - 0.8f) / (LIFTOFF_TIME - 0.8f));
		Vector2f base = { outro.shipFeet.x, outro.shipFeet.y - rise * 900 - 30 };
		for (int i = 0; i < 14; i++)
		{
			float u = fmod(outro.time * 2.2f + i / 14.f, 1.f);
			CircleShape puff(6 + u * 18);
			puff.setOrigin({ puff.getRadius(), puff.getRadius() });
			puff.setPosition({ base.x + sin(i * 2.3f) * 20 * u, base.y + u * 120 });
			puff.setFillColor(Color(255, 190, 110, (uint8_t)(200 * (1 - u))));
			target.draw(puff);
		}
	}

	// The friend (the animated prince is drawn on top by GameScreen)
	DrawFriendSprite(target, outro.friendFeet, FRIEND_RIDE_SCALE * (1 + outro.friendPulse), outro.time);
}

// Black cinema bars (screen pixels). Drawn before the HUD, so hints stay readable on top of them.
static void DrawOutroBars(RenderTarget& target, const Outro& outro)
{
	float bar = LETTERBOX_HEIGHT * Ease(outro.letterbox);
	RectangleShape top({ (float)WIDTH, bar });
	top.setFillColor(Color::Black);
	target.draw(top);
	RectangleShape bottom = top;
	bottom.setPosition({ 0, HEIGHT - bar });
	target.draw(bottom);
}

// On the screen, after the HUD: the parts flying into the ship, and the fade
static void DrawOutroScreen(RenderTarget& target, const Outro& outro)
{
	// Parts flying from the HUD slots into the ship
	if (outro.shot == SHOT_REPAIR && game.hasTileAtlas)
	{
		const int PART_TILES[3] = { 25, 24, 26 };   // power crystal, gear, tail fin (atlas cells)
		Vector2f shipScreen = WorldToScreen(outro, { outro.shipFeet.x, outro.shipFeet.y - 45 });
		for (int i = 0; i < PART_COUNT; i++)
		{
			float k = (outro.shotTime - (REPAIR_FIRST_PART + i * REPAIR_PART_GAP)) / REPAIR_PART_FLIGHT;
			if (k < 0) continue;
			if (k <= 1)
			{
				Vector2f p = LerpPoint(HudSlotCenter(i), shipScreen, Ease(k));
				p.y -= sin(k * 3.14159f) * 120;
				Sprite icon(game.tileAtlas, IntRect({ (PART_TILES[i] % 8) * 64, (PART_TILES[i] / 8) * 64 }, { 64, 64 }));
				icon.setOrigin({ 32, 32 });
				icon.setScale({ 0.9f + 0.4f * sin(k * 3.14159f), 0.9f + 0.4f * sin(k * 3.14159f) });
				icon.setPosition(p);
				target.draw(icon);
			}
			else if (k < 1.6f)   // flash where it went in
			{
				float f = (k - 1) / 0.6f;
				CircleShape flash(20 + f * 70);
				flash.setOrigin({ flash.getRadius(), flash.getRadius() });
				flash.setPosition(shipScreen);
				flash.setFillColor(Color(255, 220, 140, (uint8_t)(200 * (1 - f))));
				target.draw(flash, BlendAdd);
			}
		}
	}

	// Fade to black at the very end
	if (outro.fade > 0)
	{
		RectangleShape black({ (float)WIDTH, (float)HEIGHT });
		black.setFillColor(Color(0, 0, 0, (uint8_t)(255 * outro.fade)));
		target.draw(black);
	}
}
