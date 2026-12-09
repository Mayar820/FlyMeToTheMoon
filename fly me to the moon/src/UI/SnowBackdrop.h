// Animated winter background for menu screens: night sky, aurora, mountain silhouettes, falling snow.
// Drawn entirely in code so menus work before the artists' backgrounds exist.

#pragma once

#include <SFML/Graphics.hpp>
#include <vector>

namespace FlyMoon
{

class SnowBackdrop
{
public:
	explicit SnowBackdrop(sf::Vector2f InScreenSize, int SnowflakeCount = 140);

	void Update(float DeltaSeconds);
	void Draw(sf::RenderTarget& Target) const;

private:
	struct Snowflake
	{
		sf::Vector2f Position;
		float Radius = 2.f;
		float FallSpeed = 40.f;   // pixels per second
		float SwayPhase = 0.f;    // offsets the side-to-side drift so flakes don't move in sync
	};

	void DrawAurora(sf::RenderTarget& Target) const;
	void DrawMountains(sf::RenderTarget& Target) const;

	sf::Vector2f ScreenSize;
	std::vector<Snowflake> Snowflakes;
	float Time = 0.f;
};

}   // namespace FlyMoon
