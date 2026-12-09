// Credits: two frosted-glass panels (one per team group) under a big moon, names fading in one by one.

#pragma once

#include "../Core/Screen.h"
#include "../UI/SnowBackdrop.h"
#include <string>
#include <vector>

namespace FlyMoon
{

/**
 * Names and group titles live in the CREDIT_GROUPS table in CreditsScreen.cpp; edit only that table.
 * Esc / Enter / Backspace / Space / click returns to the title screen.
 */
class CreditsScreen : public Screen
{
public:
	explicit CreditsScreen(Game& InGame);

	void HandleEvent(const sf::Event& Event) override;
	void Update(float DeltaSeconds) override;
	void Draw(sf::RenderTarget& Target) override;

private:
	struct Star
	{
		sf::Vector2f Position;
		float Size = 1.5f;
		float TwinklePhase = 0.f;
	};

	void GoBack();
	void DrawMoonAndStars(sf::RenderTarget& Target) const;
	void DrawHeader(sf::RenderTarget& Target) const;
	void DrawGroupPanel(sf::RenderTarget& Target, int GroupIndex, sf::Vector2f TopLeft, sf::Vector2f Size, int FirstNameIndex) const;
	void DrawGroupIcon(sf::RenderTarget& Target, int GroupIndex, sf::Vector2f Center) const;
	void DrawFooter(sf::RenderTarget& Target) const;

	SnowBackdrop Backdrop;
	std::vector<Star> Stars;
	float Time = 0.f;   // drives the fade-ins, the twinkle and the moon glow
};

}   // namespace FlyMoon
