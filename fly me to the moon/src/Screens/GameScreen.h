// Gameplay screen: runs the team's levels (through LevelSession) with the HUD and the how-to-play panel on top.

#pragma once

#include "../Core/Screen.h"
#include "../Gameplay/LevelSession.h"
#include "../UI/Hud.h"
#include "../UI/ControlsPanel.h"

namespace FlyMoon
{

/**
 * Where gameplay lives now that main() is tiny:
 *   - level / player / environment code: the team's Environment.cpp and Movement.cpp (unchanged API)
 *   - how this screen talks to it:       Gameplay/LevelSession.cpp
 *   - what the HUD shows:                TheGame.GetState() (parts, level name), plus GetHud().ShowHint(...)
 *
 * Keys: the team's debug keys still work (1 / 2 / 3 load a level, H shows hitboxes). Esc goes back to the title.
 */
class GameScreen : public Screen
{
public:
	explicit GameScreen(Game& InGame);

	void HandleEvent(const sf::Event& Event) override;
	void Update(float DeltaSeconds) override;
	void Draw(sf::RenderTarget& Target) override;

	Hud& GetHud() { return TheHud; }

private:
	void OnLevelExitReached();
	void SyncLevelName();

	LevelSession Level;
	Hud TheHud;
	ControlsPanel HowToPlay;          // shown once, the first time the player presses Start
	bool bWasShowingControls = false;
	float EndingTimer = -1.f;         // counts down after the last level, then the credits roll
};

}   // namespace FlyMoon
