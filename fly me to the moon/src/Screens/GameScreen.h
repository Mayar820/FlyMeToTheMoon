// Gameplay screen. PLACEHOLDER for the gameplay devs: shows a still snowy scene built from the tile atlas + the HUD.

#pragma once

#include "../Core/Screen.h"
#include "../UI/Hud.h"
#include "../UI/ControlsPanel.h"
#include <vector>

/**
 * Gameplay code goes in HandleEvent / Update / DrawWorld (replace the preview scene with the real level).
 * The HUD is already wired: change TheGame.GetState() (e.g. CollectedParts) and the HUD reacts.
 *
 * Debug keys (not shown on screen; remove when real gameplay exists):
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
	void DrawWorld(sf::RenderTarget& Target) const;        // gameplay devs: replace with the level
	void DrawMountains(sf::RenderTarget& Target) const;
	void DrawGroundAndProps(sf::RenderTarget& Target) const;
	void DrawTile(sf::RenderTarget& Target, int TileId, sf::Vector2f Position) const;

	Hud TheHud;
	ControlsPanel HowToPlay;        // shown once, the first time the player presses Start
	bool bWasShowingControls = false;
	std::vector<sf::Vector3f> Snowflakes;   // x, y, radius (light snowfall over the preview scene)
	float Time = 0.f;
};
