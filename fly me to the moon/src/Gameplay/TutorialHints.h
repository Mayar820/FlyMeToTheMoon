#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <cmath>
#include "../../Environment.h"   // the team's levels: hints find the rock, crystals, buttons... from here
#include "../UI/Hud.h"

using namespace sf;
using namespace std;

// ==========================================
// TUTORIAL HINTS: the "small text tutorial on mechanics" from the team's notebook
// ==========================================
// Each hint shows ONCE, the first time the player reaches the thing it explains.
// Positions are read from the team's level data (env), so if a rock or button moves, its hint moves with it.
// A hint waits until the hint box is free, so it never cuts another message off
// (except "back to the lantern", which shows right away).
//
// Included only by GameScreen.cpp (header-only on purpose: no project file changes needed).

// ==========================================
// THE HINTS (edit the texts here)
// ==========================================

enum TutorialHint { HINT_PUSH, HINT_FALLING_CRYSTALS, HINT_PULL_FRIEND, HINT_BUTTON, HINT_BIG_BUTTON, HINT_RESPAWN, HINT_COUNT };

const char* const TUTORIAL_TEXTS[HINT_COUNT] =
{
	"A ROCK IN THE WAY!  WALK INTO IT TO PUSH IT",
	"CRYSTALS FALL FROM THE CEILING  -  WATCH, THEN GO",
	"IT'S STUCK!  HOLD E AND WALK AWAY TO PULL THE CRYSTAL",
	"STAND ON THE BUTTON TO OPEN THE GATE",
	"NO WAY OUT...  STEP ON THE BIG BUTTON!",
	"OUCH!  BACK TO THE LAST LANTERN YOU LIT",
};

const float TUTORIAL_HINT_SECONDS = 4;
const float RESPAWN_JUMP = 120;   // the player moved this far in one step = sent back to a lantern

// ==========================================
// DATA
// ==========================================

struct TutorialHints
{
	bool shown[HINT_COUNT] = {};
	Vector2f lastPlayerPos;
	bool hasLastPlayerPos = false;
};

// ==========================================
// FUNCTIONS
// ==========================================

static void ResetTutorialHints(TutorialHints& hints)
{
	hints = TutorialHints();
}

// Is the player's centre between "fromX" and "toX"?
static bool PlayerBetween(const FloatRect& playerBox, float fromX, float toX)
{
	float x = playerBox.position.x + playerBox.size.x / 2;
	return x >= fromX && x <= toX;
}

// Which hint wants to show right now? (-1 = none). The order of the checks = priority.
static int FindDueHint(const TutorialHints& hints, const LevelEnvironment& env, const FloatRect& playerBox)
{
	// PUSH: the first rock that can only be pushed
	for (const PushableObject& obj : env.pushables)
	{
		if (obj.canPull) continue;
		if (!hints.shown[HINT_PUSH] && PlayerBetween(playerBox, obj.position.x - 170, obj.position.x + obj.size.x))
			return HINT_PUSH;
		break;
	}

	// FALLING CRYSTALS: the first one on the ceiling
	for (const Hazard& h : env.hazards)
	{
		if (!h.isFalling) continue;
		if (!hints.shown[HINT_FALLING_CRYSTALS] && PlayerBetween(playerBox, h.position.x - 260, h.position.x + 100))
			return HINT_FALLING_CRYSTALS;
		break;
	}

	// PULL: the friend pinned by the crystal
	if (!hints.shown[HINT_PULL_FRIEND] && env.friendCrystalIndex >= 0 && !env.friendFreed
		&& PlayerBetween(playerBox, env.friendPos.x - 260, env.friendPos.x))
		return HINT_PULL_FRIEND;

	// BUTTONS: the first small one (opens a gate), and the big one at the end (calls the friend)
	bool smallFound = false;
	for (const Button& b : env.buttons)
	{
		bool isBig = (b.targetId == env.fireButtonId);
		if (!isBig && smallFound) continue;
		if (!isBig) smallFound = true;

		int hint = isBig ? HINT_BIG_BUTTON : HINT_BUTTON;
		float lookAhead = isBig ? 320.f : 220.f;
		if (!hints.shown[hint] && !b.isPressed && PlayerBetween(playerBox, b.position.x - lookAhead, b.position.x))
			return hint;
	}
	return -1;
}

// Call once per fixed step, after the team's UpdatePlayer (which moves the player back to a lantern when hurt)
static void UpdateTutorialHints(TutorialHints& hints, const LevelEnvironment& env, Hud& hud, const FloatRect& playerBox)
{
	// Sent back to a lantern (caught, spikes, fell): say so the first time, right away
	Vector2f pos = playerBox.position;
	if (hints.hasLastPlayerPos)
	{
		Vector2f moved = pos - hints.lastPlayerPos;
		bool jumpedBack = sqrt(moved.x * moved.x + moved.y * moved.y) > RESPAWN_JUMP;
		if (jumpedBack && !hints.shown[HINT_RESPAWN])
		{
			// (no text any more: getting hit shows an OUCH! / BRRR text effect on the prince, see GameScreen.cpp)
			hints.shown[HINT_RESPAWN] = true;
		}
	}
	hints.lastPlayerPos = pos;
	hints.hasLastPlayerPos = true;

	// Other hints wait until the hint box is free
	if (hud.hintTimeLeft > 0)
		return;
	int due = FindDueHint(hints, env, playerBox);
	if (due < 0)
		return;
	ShowHint(hud, TUTORIAL_TEXTS[due], TUTORIAL_HINT_SECONDS);
	hints.shown[due] = true;
}
