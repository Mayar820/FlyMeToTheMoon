// Data shared between gameplay and the UI. Gameplay writes it, the HUD only reads it.

#pragma once

#include <array>
#include <string>

namespace FlyMoon
{

/** The three ship parts, in the order the HUD shows them. */
enum class EShipPart
{
	Crystal = 0,   // Level 1
	Gear = 1,      // Level 2
	Fin = 2,       // Level 3
	Count = 3
};

/**
 * Everything the HUD needs to know. Gameplay code changes these values;
 * it never needs to touch any UI code (see Hud::Update for how changes are animated).
 */
struct GameState
{
	std::array<bool, static_cast<int>(EShipPart::Count)> CollectedParts = { false, false, false };
	std::string LevelName = "LEVEL 1 - CRASH SITE";

	int CollectedCount() const
	{
		int Count = 0;
		for (bool bCollected : CollectedParts)
			if (bCollected) Count++;
		return Count;
	}

	void Reset()
	{
		CollectedParts = { false, false, false };
		LevelName = "LEVEL 1 - CRASH SITE";
	}
};

}   // namespace FlyMoon
