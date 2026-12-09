// Bridge between the screen system and the team's level code (Environment.h / Movement.h).
// This is the ONLY file of ours that uses their functions, so if their API changes, only LevelSession.cpp changes.

#pragma once

#include <SFML/Graphics.hpp>
#include <memory>

namespace FlyMoon
{

/**
 * Runs one play-through of the team's levels: loads a level, steps the player and the environment
 * on a fixed timestep, follows the player with the camera, and draws the world.
 *
 * Their types (LevelEnvironment, Player, ...) stay hidden inside LevelSession.cpp, so their headers
 * (which contain "using namespace sf/std") never leak into our other files.
 */
class LevelSession
{
public:
	explicit LevelSession(sf::Vector2f ScreenSize);
	~LevelSession();

	/** The team's debug keys: 1 / 2 / 3 load a level, H toggles hitboxes. Returns true if the level changed. */
	bool HandleDebugKey(sf::Keyboard::Key Key);

	/** Steps the world. Returns true on the frame the player reaches the level's exit zone. */
	bool Update(float DeltaSeconds);

	/** Loads the next level. Returns false when the last level is already done (game complete). */
	bool AdvanceToNextLevel();

	/** Draws sky, parallax, level and player. Leaves the target's view on the default (screen) view. */
	void Draw(sf::RenderTarget& Target) const;

	int GetLevelNumber() const;

private:
	struct Impl;                 // holds the team's LevelEnvironment, Player, textures and camera
	std::unique_ptr<Impl> Data;
};

}   // namespace FlyMoon
