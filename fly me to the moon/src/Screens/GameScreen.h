// Gameplay screen. PLACEHOLDER for the gameplay devs: right now it only shows a sky, a ground strip and the HUD.

#pragma once

#include "../Core/Screen.h"
#include "../UI/Hud.h"

/**
 * Gameplay code goes in HandleEvent / Update / DrawWorld.
 * The HUD is already wired: change TheGame.GetState() (e.g. CollectedParts) and the HUD reacts.
 *
 * Debug keys (remove when real gameplay exists):
 *   1 / 2 / 3  toggle the crystal / gear / fin     H  show a sample hint     Esc  back to title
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
	void DrawWorld(sf::RenderTarget& Target) const;   // gameplay devs: replace with the level

	Hud TheHud;
};
