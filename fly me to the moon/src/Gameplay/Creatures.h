#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <cmath>
#include "../../Environment.h"   // the team's levels (ice wave, beast, friend live in LevelEnvironment)
#include "../UI/Hud.h"

using namespace sf;
using namespace std;

// ==========================================
// CREATURES: how the ice beast and the small friend FEEL to play
// ==========================================
// The team's Environment.cpp moves the ice wave / beast (x += speed) and frees the friend.
// This file only adds the "presentation" on top, so nothing of theirs is replaced:
//   - the chaser never falls off the screen: it catches up to the left edge and stays right behind you,
//     so it only reaches you if you stand still or walk back (about 2 seconds)
//   - a roar (screen shake + "RUN!") when it appears, and a shake when it is stopped at the cave
//   - a small hint next to the pinned friend, and a message when it is freed
//
// Included only by GameScreen.cpp (header-only on purpose: no project file changes needed).

// ==========================================
// SETTINGS (tune in playtest)
// ==========================================

const float CHASER_SCREEN_MARGIN = 200;   // how far into the screen the beast's front stays (pixels)
const float CHASER_CATCH_UP_SPEED = 330;  // extra speed while it is behind that line
const float ROAR_SHAKE_TIME = 0.7f;
const float ROAR_SHAKE_STRENGTH = 7;
const float FRIEND_HINT_DISTANCE = 260;   // show the "pull" hint when this close to the pinned friend
const int MAX_CHASERS = 8;

// ==========================================
// DATA
// ==========================================

struct Creatures
{
	bool wasActive[MAX_CHASERS] = {};
	bool wasStopped[MAX_CHASERS] = {};
	bool runHintShown[MAX_CHASERS] = {};
	bool friendHintShown = false;
	bool friendWasFreed = false;
	float shakeTimeLeft = 0;
	float time = 0;
};

// ==========================================
// FUNCTIONS
// ==========================================

static void ResetCreatures(Creatures& creatures)
{
	creatures = Creatures();
}

static void Roar(Creatures& creatures)
{
	creatures.shakeTimeLeft = ROAR_SHAKE_TIME;
}

// Call once per fixed step, right after the team's UpdateEnvironment / UpdatePlayer / UpdateEnvironmentForPlayer.
// cameraLeft = world x of the left edge of the screen.
static void UpdateCreatures(Creatures& creatures, LevelEnvironment& env, Hud& hud, const FloatRect& playerBox,
	float cameraLeft, float deltaTime)
{
	creatures.time += deltaTime;
	if (creatures.shakeTimeLeft > 0) creatures.shakeTimeLeft -= deltaTime;

	// The ice wave (Level 1) and the beast (Level 3)
	for (int i = 0; i < (int)env.chasers.size() && i < MAX_CHASERS; i++)
	{
		ChaseWall& chaser = env.chasers[i];
		bool stopped = chaser.x >= chaser.stopX - 0.5f;

		// Just appeared: start right behind the screen edge (not far away), and roar
		if (chaser.active && !creatures.wasActive[i])
		{
			chaser.x = max(chaser.x, cameraLeft - 20);
			Roar(creatures);
			if (!creatures.runHintShown[i])
			{
				ShowHint(hud, chaser.isBeast ? "THE BEAST IS BACK - RUN!" : "RUN!", 2.5f);
				creatures.runHintShown[i] = true;
			}
		}

		// Catch up while it is (almost) off the screen, so it stays right behind the player
		float keepFrontAt = cameraLeft + CHASER_SCREEN_MARGIN;
		if (chaser.active && !stopped && chaser.x < keepFrontAt)
		{
			chaser.x = min(chaser.x + CHASER_CATCH_UP_SPEED * deltaTime, keepFrontAt);
			chaser.x = min(chaser.x, chaser.stopX);
			if (chaser.isBeast && env.fireWallOn)
				chaser.x = min(chaser.x, env.fireWallX - 10);   // the friend's fire wall still stops it
		}

		// Reached the end of its run (the cave entrance): one more roar
		if (chaser.active && stopped && !creatures.wasStopped[i])
			Roar(creatures);

		creatures.wasActive[i] = chaser.active;
		creatures.wasStopped[i] = chaser.active && stopped;
	}

	// The pinned friend: a small hint when you get close, a message when it is free
	if (env.friendCrystalIndex >= 0)
	{
		float playerX = playerBox.position.x + playerBox.size.x / 2;
		if (!env.friendFreed && !creatures.friendHintShown && fabs(playerX - env.friendPos.x) < FRIEND_HINT_DISTANCE)
		{
			ShowHint(hud, "IT'S STUCK!  HOLD E AND WALK AWAY TO PULL THE CRYSTAL", 5);
			creatures.friendHintShown = true;
		}
		if (env.friendFreed && !creatures.friendWasFreed)
		{
			ShowHint(hud, "YOU FREED THE LITTLE CREATURE!", 3);
			creatures.friendWasFreed = true;
		}
	}
}

// Screen shake for the roar (add it to the camera centre)
static Vector2f GetCreatureShake(const Creatures& creatures)
{
	if (creatures.shakeTimeLeft <= 0) return { 0, 0 };
	float strength = ROAR_SHAKE_STRENGTH * creatures.shakeTimeLeft / ROAR_SHAKE_TIME;
	return { sin(creatures.time * 61) * strength, cos(creatures.time * 47) * strength * 0.6f };
}
