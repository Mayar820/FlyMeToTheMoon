#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <cmath>
#include <algorithm>
#include "../../Environment.h"   // the team's levels: the friend, the fire wall, the ships
#include "../Core/Game.h"
#include "../UI/Hud.h"
#include "../UI/SpaceScene.h"   // the stars and the moon at the very end
#include "../UI/SpeechBox.h"    // what the prince and the friend say
#include "OutroStars.h"    // the constellations, the gift lantern, the two little worlds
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
// On the way the night comes, and the stars draw their story (OutroStars.h). Before he leaves, the prince gives
// his friend a lantern. Then the ship crosses the stars and lands on the little moon: home. At night the friend
// lights the lantern on its own planet, and the two of them look at each other. THE END, credits.
// Esc skips to the credits.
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
const float QUIET_TIME = 4.2f;             // the friend comes over and speaks
const float TAKEOFF_TIME = 2.2f;
const float FLIGHT_TIME_BACK = 10.0f;       // the long flight back to the crash site
const float FLIGHT_TIME_SHORT = 6.0f;      // the loop over Level 3 to the ship at the end
const float LAND_TIME = 1.8f;
const float REPAIR_FIRST_PART = 0.6f;    // when the 1st part leaves its HUD slot
const float REPAIR_PART_FLIGHT = 0.95f;  // matches PartsMerging.wav build-up (0.0s -> 0.95s)
const float REPAIR_PART_GAP = 1.15f;     // spacing between parts so each clip finishes cleanly
const float REPAIR_COMPLETE_TIME = 4.2f; // when the ship snaps into RepairedShip after part 3 lands
const float REPAIR_TIME = 6.6f;          // (with a moment to be happy about it)
const float GOODBYE_TIME = 19.4f;
const float GIFT_WALK = 3.4f;            // when he walks up to his friend with the lantern
const float GIFT_GIVE = 7.6f;            // when he hands it over
const float GIFT_LIGHT = 8.7f;           // when it lights up
const float GIFT_HUG = 12.6f;            // one last hug
const float GOODBYE_WALK = 17.6f;        // when he walks to the ship
const float FLIGHT_STARS_AT = 5.6f;      // the night with the constellations is here in the flight
const float LIFTOFF_TIME = 4.2f;
const float SPACE_TIME = 11.0f;          // across the stars, past three planets
const float HOME_AGAIN_TIME = 6.6f;      // landing on the moon
const float NIGHT_TIME = 9.0f;           // the friend lights its lantern
const float NIGHT_LIGHT = 2.4f;
const float TOGETHER_TIME = 16.0f;       // they look at each other, THE END
const float THE_END_AT = 10.2f;

// ==========================================
// DATA
// ==========================================

enum OutroShot { SHOT_NONE, SHOT_QUIET, SHOT_JUMP_ON, SHOT_TAKEOFF, SHOT_FLIGHT, SHOT_LAND, SHOT_REPAIR, SHOT_GOODBYE, SHOT_LIFTOFF,
	SHOT_SPACE, SHOT_HOME, SHOT_NIGHT, SHOT_TOGETHER };

const int TRAIL_LENGTH = 90;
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
	bool friendLooksLeft = false;
	float princeAlpha = 1;
	float princeFacing = 0;      // -1 left, 1 right, 0 = as he was
	bool princeWalks = false;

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
	// (it flies to the left, so he sits on its head, behind the crown)
	return { friendFeet.x - 7 - PRINCE_W / 2, friendFeet.y - 40 * FRIEND_RIDE_SCALE - (PRINCE_H - 6) };
}

// The night with the constellations is only in the long flight back
static float StarsTime()
{
	return (outroEnding == ENDING_BACK_TO_CRASH_SITE) ? STARS_TIME : 0.f;
}

// How far into the night the flight is (it fades in before FLIGHT_STARS_AT and out after it), below 0 = not yet
static float StarsClock(const Outro& outro)
{
	if (outro.shot != SHOT_FLIGHT || StarsTime() <= 0) return -1;
	return outro.shotTime - (FLIGHT_STARS_AT - STARS_FADE);
}

// The flight's own clock: it stands still while the night covers the picture
static float FlightClock(const Outro& outro)
{
	if (StarsTime() <= 0) return outro.shotTime;
	float covered = StarsTime() - 2 * STARS_FADE;
	return outro.shotTime - clamp(outro.shotTime - FLIGHT_STARS_AT, 0.f, covered);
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
		if (outro.jumpPressed)
		{
			outro.princeFrom = outro.princePos;
			outro.friendFrom = outro.friendFeet;
			hud.hintTimeLeft = 0;
			StartShot(outro, SHOT_TAKEOFF);
		}
	}
	else if (outro.shot == SHOT_TAKEOFF)
	{
		// 0 - 0.45 s: the prince hops onto its back. Then it crouches, and leaps into the sky.
		outro.friendPulse = 0;
		outro.friendLooksLeft = LandingSide() > 0;   // it turns towards the way home
		if (t < 0.45f)
		{
			float h = t / 0.45f;
			outro.princePos = LerpPoint(outro.princeFrom, RiderPos(outro.friendFeet), h);
			outro.princePos.y -= sin(h * 3.14159f) * 70;
		}
		else
		{
			if (!outro.riding) StartEndSong(game.audio);   // "Fly Me To The Moon" starts as he lands on his friend's back
			outro.riding = true;
		}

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
		float k = FlightClock(outro) / outro.flightTime;
		outro.friendFeet = PathPoint(outro, Ease(k));
		outro.friendFeet.y += sin(outro.time * 2.5f) * 12;   // gentle up and down

		float zoomOut = sin(clamp(k, 0.f, 1.f) * 3.14159f);  // wide in the middle of the flight
		float height = 650 + 450 * zoomOut;
		float lead = (outro.path[outro.pathCount - 1].x < outro.path[0].x) ? -ViewWidth(height) * 0.18f : ViewWidth(height) * 0.12f;
		float below = LevelGroundY(env, outro.friendFeet.x, outro.groundY) + 240;   // how far down the view may reach here
		float centerY = min(outro.friendFeet.y + height * 0.12f, below - height / 2);   // never show below the ground
		outro.cameraCenter = { outro.friendFeet.x + lead * zoomOut, centerY };
		outro.viewHeight = height;
		if (k >= 1)
		{
			outro.friendFrom = outro.friendFeet;
			StartShot(outro, SHOT_LAND);
		}
	}
	else if (outro.shot == SHOT_LAND)
	{
		// Glide down next to the ship; the prince hops off
		Vector2f to = { outro.shipFeet.x + LandingSide() * 275, outro.shipFeet.y };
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
		if (outro.shipRepaired && t < REPAIR_COMPLETE_TIME + 1.2f)   // two happy jumps
			outro.princePos.y = PrinceByShip(outro).y - fabs(sin((t - REPAIR_COMPLETE_TIME) * 3.14159f / 0.6f)) * 34;
		if (t >= REPAIR_TIME) { outro.princePos = PrinceByShip(outro); StartShot(outro, SHOT_GOODBYE); }
	}
	else if (outro.shot == SHOT_GOODBYE)
	{
		// A close two-shot that holds still. The prince gives his friend a lantern, they hug, he walks into the ship
		Vector2f standAt = PrinceByShip(outro);
		float side = LandingSide();
		float nearX = outro.friendFeet.x - side * 92 - PRINCE_W / 2, hugX = outro.friendFeet.x - side * 68 - PRINCE_W / 2;
		float closer = Ease((t - GIFT_WALK) / 1.0f), hug = Ease((t - GIFT_HUG) / 0.6f);
		outro.princePos.x = standAt.x + (nearX - standAt.x) * closer + (hugX - nearX) * hug;
		outro.princePos.y = standAt.y;
		outro.princeFacing = (t < GOODBYE_WALK) ? side : -side;
		outro.princeWalks = (closer > 0 && closer < 1) || (hug > 0 && hug < 1) || t >= GOODBYE_WALK;

		// First wide enough for all three, then in on the two friends, then back for the ship
		Vector2f wide = { (outro.friendFeet.x + outro.shipFeet.x) / 2, outro.shipFeet.y - 82 };
		Vector2f close = { outro.friendFeet.x - side * 50, outro.shipFeet.y - 58 };
		float in = Ease((t - GIFT_WALK) / 1.6f) * (1 - Ease((t - GIFT_HUG - 1.9f) / 1.8f));
		MoveCamera(outro, wide, 430, t / 1.0f);
		outro.cameraCenter = LerpPoint(outro.cameraCenter, close, in);
		outro.viewHeight += (330 - outro.viewHeight) * in;

		if (t >= GIFT_LIGHT && t - dt < GIFT_LIGHT) PlayCheckpointSound(game.audio);   // the lantern lights up
		outro.friendPulse = 0;
		if (t > GIFT_LIGHT && t < GIFT_LIGHT + 1.6f) outro.friendPulse = 0.05f * fabs(sin(t * 8));   // it is so happy
		if (t > GIFT_HUG + 0.5f && t < GIFT_HUG + 1.9f) outro.friendPulse = -0.03f * sin((t - GIFT_HUG - 0.5f) / 1.4f * 3.14159f);   // squeezed
		if (t > 14.8f && t < 16.0f) outro.friendPulse = 0.05f * fabs(sin(t * 8));   // the friend bounces while it speaks
		if (t >= GOODBYE_WALK)
		{
			float walk = (t - GOODBYE_WALK) / (GOODBYE_TIME - GOODBYE_WALK);
			outro.princePos.x = hugX + (standAt.x - side * 90 - hugX) * walk;   // walks into the ship
			outro.princeAlpha = clamp((1 - walk) / 0.3f, 0.f, 1.f);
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
		if (t < 2.6f) outro.friendPulse = 0.06f * fabs(sin(t * 6));   // jumps to wave goodbye
		if (t >= LIFTOFF_TIME) StartShot(outro, SHOT_SPACE);
	}
	else if (outro.shot == SHOT_SPACE)
	{
		outro.fade = max(1 - t / 0.7f, 1 - (SPACE_TIME - t) / 0.5f);
		if (t >= SPACE_TIME) StartShot(outro, SHOT_HOME);
	}
	else if (outro.shot == SHOT_HOME)
	{
		outro.fade = max(1 - t / 0.6f, 1 - (HOME_AGAIN_TIME - t) / 0.7f);
		if (t >= HOME_AGAIN_TIME)
		{
			outro.fade = 1;
			StartShot(outro, SHOT_NIGHT);
		}
	}
	else if (outro.shot == SHOT_NIGHT)
	{
		outro.fade = max(1 - t / 0.9f, 1 - (NIGHT_TIME - t) / 0.7f);
		if (t >= NIGHT_LIGHT && t - dt < NIGHT_LIGHT) PlayCheckpointSound(game.audio);
		if (t >= NIGHT_TIME) StartShot(outro, SHOT_TOGETHER);
	}
	else if (outro.shot == SHOT_TOGETHER)
	{
		outro.fade = max(1 - t / 0.9f, 1 - (TOGETHER_TIME - t) / 1.4f);
		if (t >= TOGETHER_TIME)
		{
			outro.fade = 1;
			outro.shot = SHOT_NONE;
			outro.finished = true;
		}
	}
	outro.fade = clamp(outro.fade, 0.f, 1.f);

	// The animated prince rides on the friend's back: keep his box in sync with the rider seat.
	// (GameScreen draws the player sprite at princePos, so walking and riding use the same code.)
	if (outro.riding)
		outro.princePos = RiderPos(outro.friendFeet);

	// Glow trail while flying
	outro.trailTimer += dt;
	if (outro.riding && outro.trailTimer > 0.008f)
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

// The gift: first in the prince's hands, then the friend holds it (world position of its ring)
static void DrawOutroGift(RenderTarget& target, const Outro& outro)
{
	const float SIZE = 33;
	float t = outro.shotTime, side = LandingSide();
	Vector2f kept = outro.friendFeet + Vector2f(-side * 34, -56);
	if (outro.shot == SHOT_LIFTOFF) { DrawGiftLantern(target, kept, SIZE, 1, outro.time); return; }
	if (outro.shot != SHOT_GOODBYE || t < GIFT_WALK) return;

	Vector2f held = outro.princePos + Vector2f(PRINCE_W / 2 + side * 19, 4);
	float give = Ease((t - GIFT_GIVE) / 0.8f), light = Ease((t - GIFT_LIGHT) / 0.5f);
	Vector2f hook = LerpPoint(held, kept, give);
	hook.y -= sin(give * 3.14159f) * 14;
	DrawGiftLantern(target, hook, SIZE * min(1.f, (t - GIFT_WALK) / 0.3f), light, outro.time);

	float flash = (t - GIFT_LIGHT) / 1.1f;   // a ring of light as it lights up
	if (flash > 0 && flash < 1)
	{
		CircleShape ring(10 + 95 * (1 - (1 - flash) * (1 - flash)), 60);
		ring.setOrigin({ ring.getRadius(), ring.getRadius() });
		ring.setPosition(hook + Vector2f(0, SIZE * 0.5f));
		ring.setFillColor(Color::Transparent);
		ring.setOutlineThickness(2);
		ring.setOutlineColor(Color(130, 215, 255, (uint8_t)(220 * (1 - flash))));
		target.draw(ring);
	}
	for (int i = 0; i < 5; i++)   // little hearts while they hug
	{
		float u = (t - GIFT_HUG - 0.5f - i * 0.28f) / 1.7f;
		if (u <= 0 || u >= 1) continue;
		Vector2f p = { outro.friendFeet.x - side * (48 - i * 12) + sin(u * 6 + i * 2) * 6, outro.friendFeet.y - 105 - u * 62 };
		DrawHeart(target, p, 9 + (i % 3) * 3, Color(255, 120, 150, (uint8_t)(235 * min(1.f, (1 - u) * 2.5f))));
	}
}

// In the world (camera view): glow trail, the friend and ship effects.
// The prince himself is the animated sprite, drawn by GameScreen on top.
static void DrawOutroWorld(RenderTarget& target, const Outro& outro)
{
	// Warm glow trail (added light)
	for (int i = 0; i < outro.trailCount; i++)
	{
		float k = 1 - i / (float)TRAIL_LENGTH;
		CircleShape glow(34 * k + 4);
		glow.setOrigin({ glow.getRadius(), glow.getRadius() });
		glow.setPosition(outro.trail[i]);
		glow.setFillColor(Color((uint8_t)(20 * k), (uint8_t)(11 * k), (uint8_t)(3 * k)));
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
	bool flying = outro.shot == SHOT_TAKEOFF || outro.shot == SHOT_FLIGHT || outro.shot == SHOT_LAND;
	DrawFriendSprite(target, outro.friendFeet, FRIEND_RIDE_SCALE * (1 + outro.friendPulse), outro.time, flying ? 3.f : 1.3f,
		outro.friendLooksLeft);
	DrawOutroGift(target, outro);
}

// The three planets drift by, each at its own distance: the far one slowly, the near one fast (parallax)
static void DrawOutroPlanets(RenderTarget& target, float t, float time)
{
	struct Planet { const char* file; float size, y, passesAt, speed, turn; };
	const Planet PLANETS[3] = {   // far to near. passesAt = when it is in the middle of the picture
		{ "assets/environment/planet_ring.png", 330, 190, 6.3f, 150, -8 },
		{ "assets/environment/planet_red.png", 235, 560, 2.7f, 230, 14 },
		{ "assets/environment/planet_bands.png", 460, 300, 4.7f, 330, 6 },
	};
	static Texture art[3];
	static bool tried = false, ok[3] = { false, false, false };
	if (!tried)
	{
		tried = true;
		for (int i = 0; i < 3; i++)
		{
			ok[i] = art[i].loadFromFile(PLANETS[i].file);
			art[i].setSmooth(true);
			(void)art[i].generateMipmap();
		}
	}
	for (int i = 0; i < 3; i++)
	{
		if (!ok[i]) continue;
		const Planet& p = PLANETS[i];
		Vector2u size = art[i].getSize();
		float k = p.size / size.x;
		Sprite s(art[i]);
		s.setOrigin({ size.x / 2.f, size.y / 2.f });
		s.setScale({ k, k });
		s.setPosition({ WIDTH / 2.f + (p.passesAt - t) * p.speed, p.y + sin(time * 0.6f + i) * 8 });
		s.setRotation(degrees((t - p.passesAt) * p.turn * 0.35f));
		target.draw(s);
	}
}

// Across the stars, then home on the little moon (covers the whole screen)
static void DrawOutroSpace(RenderTarget& target, const Outro& outro)
{
	float t = outro.shotTime;
	if (StarsClock(outro) > 0)   // the night in the middle of the flight
		DrawStarRide(target, StarsClock(outro), outro.time, WorldToScreen(outro, outro.friendFeet), HEIGHT / outro.viewHeight);
	if (outro.shot == SHOT_SPACE)
	{
		DrawSpaceSky(target, outro.time, t * 130);
		DrawOutroPlanets(target, t, outro.time);
		const float MOON_AT = 6.4f;          // first the planets, then the moon comes into view
		float k = Ease((t - MOON_AT) / (SPACE_TIME - MOON_AT));
		DrawHomeMoon(target, { 1480 - 535 * k, 150 + 90 * k }, 50 + 62 * k, outro.time);
		// The ship flies in, crosses the picture past the planets, then heads for the moon, smaller and smaller
		float in = Ease(t / 2.2f);
		Vector2f p = LerpPoint({ -160, 640 }, { 470, 400 }, in);
		p = LerpPoint(p, { 905, 262 }, k);
		p.y += sin(outro.time * 1.7f) * 16 * (1 - k);
		DrawShipPicture(target, p, 210 - 132 * k, 16 * (1 - in) + 12 * in + sin(outro.time * 1.3f) * 4 - 18 * k, outro.time, 1);
	}
	else if (outro.shot == SHOT_HOME)
	{
		const Vector2f MOON = { 640, 660 };
		const float R = 300;
		DrawSpaceSky(target, outro.time);
		DrawHomeMoon(target, MOON, R, outro.time);

		// The ship settles on the moon, the prince hops out: here he is not tiny at all
		float land = Ease(t / 2.0f);
		Vector2f parked = { MOON.x - 128, MOON.y - R - 20 };
		Vector2f ship = LerpPoint({ -60, 40 }, parked, land);
		ship.y -= sin(land * 3.14159f) * 60;
		DrawShipPicture(target, ship, 190, 12 * (1 - land), outro.time, 1 - land);
		if (t > 2.4f)
		{
			float hop = clamp((t - 2.4f) / 0.5f, 0.f, 1.f);
			Vector2f feet = LerpPoint(parked + Vector2f(10, -10), { MOON.x + 62, MOON.y - R + 14 }, hop);
			feet.y -= sin(hop * 3.14159f) * 90;
			float joy = clamp((t - 3.4f) / 1.2f, 0.f, 1.f);
			float up = joy < 1 ? fabs(sin(joy * 3.14159f * 2)) * 42 : 0;
			feet.y -= up;
			DrawPrincePicture(target, feet, 70 + 78 * hop, outro.time, (hop > 0 && hop < 1) || up > 4, false, min(1.f, hop * 3));
		}
	}
	else if (outro.shot == SHOT_NIGHT)
		DrawFriendsNight(target, t, outro.time, NIGHT_LIGHT);
	else if (outro.shot == SHOT_TOGETHER || (outro.finished && outro.shot == SHOT_NONE))
	{
		DrawTwoWorlds(target, t, outro.time);
		float in = clamp((t - THE_END_AT) / 0.9f, 0.f, 1.f);
		if (in > 0)
		{
			Text end = MakeCenteredText(game.titleFont, "THE END", 92, { WIDTH / 2.f, 150 - 14 * (1 - in) }, Faded(SNOW, in));
			end.setOutlineThickness(6);
			end.setOutlineColor(Faded(Color(52, 86, 150), in));
			target.draw(end);
		}
	}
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
	if (outro.shot != SHOT_NONE && outro.shot != SHOT_JUMP_ON)
		target.draw(MakeCenteredText(game.uiFont, "ESC  SKIP", 16, { WIDTH - 70.f, HEIGHT - bar / 2 }, Color(200, 205, 220, 150)));
}

// Something said (with a speaker) or told (without) between two moments of the shot
static void DrawOutroLine(RenderTarget& target, const Outro& outro, const string& line, float from, float to)
{
	float t = outro.shotTime - from;
	if (t < 0 || outro.shotTime > to) return;
	float alpha = min(1.f, (to - outro.shotTime) / 0.3f);
	if (!SpeechSpeaker(line).empty())
	{
		DrawSpeechBox(target, line, t, alpha, HEIGHT - LETTERBOX_HEIGHT - 16);
		return;
	}
	Text told = MakeCenteredText(game.uiFont, line, 30, { WIDTH / 2.f, HEIGHT - 105.f }, Faded(Color(246, 240, 225), alpha * min(1.f, t / 0.5f)));
	told.setOutlineThickness(3);
	told.setOutlineColor(Faded(Color(10, 12, 25, 220), alpha * min(1.f, t / 0.5f)));
	target.draw(told);
}

// On the screen, after the HUD: the parts flying into the ship, and the fade
static void DrawOutroScreen(RenderTarget& target, const Outro& outro)
{
	// Parts flying from the HUD slots into the ship
	if (outro.shot == SHOT_REPAIR)
	{
		Vector2f shipScreen = WorldToScreen(outro, { outro.shipFeet.x, outro.shipFeet.y - 45 });
		for (int i = 0; i < PART_COUNT; i++)
		{
			float k = (outro.shotTime - (REPAIR_FIRST_PART + i * REPAIR_PART_GAP)) / REPAIR_PART_FLIGHT;
			if (k < 0) continue;
			if (k <= 1)
			{
				Vector2f p = LerpPoint(HudSlotCenter(i), shipScreen, Ease(k));
				p.y -= sin(k * 3.14159f) * 120;
				if (!game.hasPartIcon[i]) continue;
				Sprite icon(game.partIcons[i]);
				Vector2u pt = game.partIcons[i].getSize();
				float fit = 60 * (0.9f + 0.5f * sin(k * 3.14159f)) / max(pt.x, pt.y);
				icon.setOrigin({ pt.x / 2.f, pt.y / 2.f });
				icon.setScale({ fit, fit });
				icon.setRotation(degrees(k * 360));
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

	switch (outro.shot)
	{
	case SHOT_QUIET:   DrawOutroLine(target, outro, "FRIEND|You found all three parts! But your ship is far, far behind us...", 0.4f, QUIET_TIME); break;
	case SHOT_JUMP_ON:
		DrawSpeechBox(target, "FRIEND|You saved me, now I will carry you. Hop on!", outro.shotTime, 1, HEIGHT - LETTERBOX_HEIGHT - 16);
		if (outro.shotTime > 1.0f) DrawKeyHint(target, "SPACE", "JUMP ON", 128, outro.time);
		break;
	case SHOT_FLIGHT:
		DrawOutroLine(target, outro, "OVER THE GIANT MOUNTAINS THEY FLEW...", 0.8f, 4.3f);
		if (StarsTime() > 0)
		{
			const float NIGHT = FLIGHT_STARS_AT - STARS_FADE;   // the night starts here
			DrawOutroLine(target, outro, "FRIEND|Hold on tight, tiny prince... and look up!", NIGHT + 0.9f, NIGHT + 4.4f);
			DrawOutroLine(target, outro, "PRINCE|A ship! Like mine, the night I fell.", NIGHT + 5.2f, NIGHT + 8.8f);
			DrawOutroLine(target, outro, "PRINCE|And a lantern... like the ones that lit my way in the dark.", NIGHT + 11.4f, NIGHT + 15.4f);
			DrawOutroLine(target, outro, "FRIEND|And that one, tiny prince... that one is us.", NIGHT + 18.8f, NIGHT + 23.2f);
		}
		DrawOutroLine(target, outro, "...BACK TO WHERE IT ALL BEGAN.", outro.flightTime + StarsTime() - 2 * STARS_FADE - 2.7f, outro.flightTime + StarsTime() - 2 * STARS_FADE - 0.1f);
		break;
	case SHOT_REPAIR:  DrawOutroLine(target, outro, "PRINCE|It works! We fixed it!", REPAIR_COMPLETE_TIME + 0.3f, REPAIR_TIME); break;
	case SHOT_GOODBYE:
		DrawOutroLine(target, outro, "PRINCE|Thank you, my friend. I will never forget you.", 0.2f, 3.2f);
		DrawOutroLine(target, outro, "FRIEND|You were so tiny, and so brave. Now go... fly to the moon!", 14.6f, GOODBYE_WALK + 0.2f);
		DrawOutroLine(target, outro, "PRINCE|This is for you. Lanterns like this one always led me home.", GIFT_WALK + 0.4f, GIFT_GIVE);
		DrawOutroLine(target, outro, "FRIEND|I will light it every night. Then you can always find me.", GIFT_LIGHT + 0.3f, GIFT_HUG);
		break;
	case SHOT_SPACE:   DrawOutroLine(target, outro, "UP, PAST THE STORM AND PAST THE PLANETS...", 0.8f, SPACE_TIME - 1.4f); break;
	case SHOT_HOME:    DrawOutroLine(target, outro, "...TO A LITTLE MOON, WHERE THE PRINCE IS NOT SO TINY AT ALL.", 0.9f, HOME_AGAIN_TIME - 0.5f); break;
	case SHOT_NIGHT:
		DrawOutroLine(target, outro, "AND FAR AWAY, ON A WORLD OF SNOW, A LANTERN LIGHTS UP...", 0.8f, 4.8f);
		DrawOutroLine(target, outro, "FRIEND|Good night, tiny prince.", 5.2f, NIGHT_TIME - 0.6f);
		break;
	case SHOT_TOGETHER:
		DrawOutroLine(target, outro, "EVERY NIGHT THEY LOOK UP, EACH FROM THEIR OWN LITTLE WORLD...", 0.9f, 5.2f);
		DrawOutroLine(target, outro, "...AND SEE EACH OTHER SHINE.", 5.8f, 9.8f);
		break;
	default: break;
	}

	// Fade to black at the very end
	if (outro.fade > 0)
	{
		RectangleShape black({ (float)WIDTH, (float)HEIGHT });
		black.setFillColor(Color(0, 0, 0, (uint8_t)(255 * outro.fade)));
		target.draw(black);
	}
}
