// In-game HUD: three ship-part slots (top-left), level title (top-right, fades out) and hint messages (top center).

#pragma once

#include "../Core/GameState.h"
#include <SFML/Graphics.hpp>
#include <array>
#include <string>

namespace FlyMoon
{

/**
 * Reads GameState every frame; gameplay never calls the HUD to change the slots.
 * When a part becomes collected, its slot "pops" (scale bounce + glow) automatically.
 * When GameState.LevelName changes, the level title shows for a few seconds, then fades away.
 *
 * The whole HUD is drawn into one layer and shown at HUD_OPACITY, so the level stays readable behind it.
 *
 * ShowHint() is the one call gameplay may use, e.g. for the small tutorial texts:
 *     Hud.ShowHint("PUSH THE ROCK INTO THE GAP", 4.f);
 */
class Hud
{
public:
	Hud(const sf::Font& InFont, sf::Texture* InTileAtlas, sf::Vector2f InScreenSize);

	void ShowHint(const std::string& Message, float Seconds = 3.f);

	void Update(const GameState& State, float DeltaSeconds);
	void Draw(sf::RenderTarget& Target, const GameState& State) const;

private:
	void DrawPartSlots(sf::RenderTarget& Target, const GameState& State) const;
	void DrawPartIcon(sf::RenderTarget& Target, EShipPart Part, sf::Vector2f Center, float Size, bool bCollected) const;
	void DrawLevelName(sf::RenderTarget& Target, const GameState& State) const;
	void DrawHint(sf::RenderTarget& Target) const;

	const sf::Font& Font;
	sf::Texture* TileAtlas;   // the artists' 64 px atlas; null = draw simple shapes instead
	sf::Vector2f ScreenSize;
	mutable sf::RenderTexture Layer;   // the HUD is drawn here first, then shown semi-transparent in one pass

	std::array<bool, 3> PreviouslyCollected = { false, false, false };
	std::array<float, 3> PopTimers = { 0.f, 0.f, 0.f };   // counts down from POP_DURATION after a pickup

	std::string ShownLevelName;
	float LevelNameTime = 0.f;   // seconds since the level title appeared

	std::string HintMessage;
	float HintTimeLeft = 0.f;
};

}   // namespace FlyMoon
