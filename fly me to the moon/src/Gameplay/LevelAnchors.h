#pragma once

#include <SFML/Graphics.hpp>
#include <cmath>
#include <algorithm>
#include "../../Environment.h"   // the team's levels

using namespace sf;
using namespace std;

// ==========================================
// LEVEL ANCHORS: the one place where our presentation code reads the level layout
// ==========================================
// The intro, the ending, the words, the atmosphere and the juice never use fixed world positions for the
// level. They ask these functions instead (where is the ground here, where is the fire wall standing, is this
// inside the cave...). So when the team redesigns the levels, our effects follow the new layout by themselves,
// and if a level field is renamed, only this file needs fixing.
//
// What we read from LevelEnvironment: solidBlocks (and their BlockType), caveStartX / caveEndX, fireWallX,
// fireWallOn, checkpoints, parts, hazards, gates, buttons, pushables, chasers, decor (CrashedShip /
// RepairedShip), friendPos, and the LEVEL2_START / LEVEL3_START constants.
// Included by our headers (header-only on purpose: no project file changes needed).

const float ANCHOR_FALLBACK_GROUND = 460;   // used only if no ground is found at all

// ---- Art anchors: where things sit inside the team's current drawings (change here when the art changes) ----
const Vector2f LANTERN_FLAME_OFFSET = { 0, -92 };    // the flame, from a lantern's base (DrawCheckpoint)
const float FRIEND_DRAWN_ABOVE = 30 * FRIEND_SCALE;   // the friend's body centre is this far above friendPos (FRIEND_SCALE: Environment.h)
const float YETI_MOUTH_BEHIND_FRONT = 25;             // the giant's mouth: this far behind its front edge (beast art, DrawBeast, BEAST_HEIGHT 400)
const float YETI_MOUTH_HEIGHT = 222;                  // ...and this high above the ground

// True for blocks you can stand on (the floor, rocks, ice platforms)
static bool IsWalkable(const SolidBlock& b)
{
	return b.type == BlockType::SnowGround || b.type == BlockType::HeavyRock || b.type == BlockType::IcePlatform;
}

// The top of the floor at x: the highest snow ground / rock there (falls back to the nearest one, then a default)
static float LevelGroundY(const LevelEnvironment& env, float x, float fallback = ANCHOR_FALLBACK_GROUND)
{
	float best = 1e9f;
	float nearestDistance = 1e9f, nearestY = fallback;
	for (const SolidBlock& b : env.solidBlocks)
	{
		if (b.type != BlockType::SnowGround && b.type != BlockType::HeavyRock) continue;
		if (x >= b.position.x && x <= b.position.x + b.size.x)
			best = min(best, b.position.y);
		else
		{
			float d = min(fabs(x - b.position.x), fabs(x - (b.position.x + b.size.x)));
			if (d < nearestDistance) { nearestDistance = d; nearestY = b.position.y; }
		}
	}
	if (best < 1e8f) return best;
	return nearestDistance < 400 ? nearestY : fallback;
}

// The highest top of anything solid between two x (floors, rocks, cave walls and ceilings, gates):
// something flying over this stretch must stay above it
static float LevelHighestTop(const LevelEnvironment& env, float fromX, float toX, float fallback = ANCHOR_FALLBACK_GROUND)
{
	if (fromX > toX) swap(fromX, toX);
	float top = 1e9f;
	for (const SolidBlock& b : env.solidBlocks)
		if (b.position.x + b.size.x >= fromX && b.position.x <= toX) top = min(top, b.position.y);
	for (const Gate& g : env.gates)
		if (g.position.x + g.size.x >= fromX && g.position.x <= toX) top = min(top, g.position.y);
	return top < 1e8f ? top : fallback;
}

// The ground the friend's fire wall stands on
static float FireWallGroundY(const LevelEnvironment& env)
{
	return LevelGroundY(env, env.fireWallX);
}

static bool LevelHasCave(const LevelEnvironment& env)
{
	return env.caveEndX > env.caveStartX;
}

static bool LevelInCave(const LevelEnvironment& env, float x)
{
	return LevelHasCave(env) && x > env.caveStartX && x < env.caveEndX;
}

// Where a level begins along the one continuous world (1, 2 or 3)
static float LevelStartX(int level)
{
	if (level >= 3) return LEVEL3_START;
	if (level == 2) return LEVEL2_START;
	return 0;
}

static Vector2f LanternFlame(const Checkpoint& c)
{
	return c.position + LANTERN_FLAME_OFFSET;
}

static Vector2f FriendCenter(const LevelEnvironment& env)
{
	return env.friendPos - Vector2f(0, FRIEND_DRAWN_ABOVE);
}

// The first decor piece of this type (the crashed ship, the repaired ship...), or -1
static int FindDecor(const LevelEnvironment& env, DecorType type)
{
	for (int i = 0; i < (int)env.decor.size(); i++)
		if (env.decor[i].type == type) return i;
	return -1;
}
