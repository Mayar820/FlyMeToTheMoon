#include "SnowBackdrop.h"
#include "UiStyle.h"
#include <cmath>
#include <cstdlib>

namespace FlyMoon
{

static float RandomRange(float Min, float Max)
{
	return Min + (Max - Min) * (std::rand() / (float)RAND_MAX);
}


SnowBackdrop::SnowBackdrop(sf::Vector2f InScreenSize, int SnowflakeCount)
	: ScreenSize(InScreenSize)
{
	Snowflakes.resize(SnowflakeCount);
	for (Snowflake& Flake : Snowflakes)
	{
		Flake.Position = { RandomRange(0.f, ScreenSize.x), RandomRange(0.f, ScreenSize.y) };
		Flake.Radius = RandomRange(1.2f, 3.6f);
		Flake.FallSpeed = 25.f + Flake.Radius * 18.f;   // bigger flakes look closer, so they fall faster
		Flake.SwayPhase = RandomRange(0.f, 6.28f);
	}
}


void SnowBackdrop::Update(float DeltaSeconds)
{
	Time += DeltaSeconds;
	for (Snowflake& Flake : Snowflakes)
	{
		Flake.Position.y += Flake.FallSpeed * DeltaSeconds;
		Flake.Position.x += std::sin(Time * 1.3f + Flake.SwayPhase) * 12.f * DeltaSeconds;
		if (Flake.Position.y > ScreenSize.y + 5.f)   // recycle at the top
		{
			Flake.Position.y = -5.f;
			Flake.Position.x = RandomRange(0.f, ScreenSize.x);
		}
	}
}


void SnowBackdrop::Draw(sf::RenderTarget& Target) const
{
	Target.draw(UiStyle::MakeVerticalGradient(ScreenSize, sf::Color(14, 18, 40), UiStyle::Slate));
	DrawAurora(Target);
	DrawMountains(Target);

	sf::CircleShape FlakeShape;
	FlakeShape.setFillColor(sf::Color(246, 248, 248, 200));
	for (const Snowflake& Flake : Snowflakes)
	{
		FlakeShape.setRadius(Flake.Radius);
		FlakeShape.setPosition(Flake.Position);
		Target.draw(FlakeShape);
	}
}


void SnowBackdrop::DrawAurora(sf::RenderTarget& Target) const
{
	// Two soft wavy ribbons; each column fades from transparent to a teal glow and back
	const sf::Color Glow[2] = { sf::Color(60, 220, 190), sf::Color(120, 110, 230) };
	for (int Ribbon = 0; Ribbon < 2; Ribbon++)
	{
		sf::VertexArray Strip(sf::PrimitiveType::TriangleStrip);
		for (float X = 0.f; X <= ScreenSize.x; X += 20.f)
		{
			float Wave = std::sin(X * 0.006f + Time * 0.4f + Ribbon * 2.f) * 40.f;
			float BaseY = 90.f + Ribbon * 70.f + Wave;
			sf::Color Top = Glow[Ribbon];
			Top.a = 0;
			sf::Color Bottom = Glow[Ribbon];
			Bottom.a = (std::uint8_t)(70 + 40 * std::sin(X * 0.01f + Time));
			Strip.append(sf::Vertex{ { X, BaseY - 60.f }, Top });
			Strip.append(sf::Vertex{ { X, BaseY + 30.f }, Bottom });
		}
		Target.draw(Strip, sf::BlendAdd);
	}
}


void SnowBackdrop::DrawMountains(sf::RenderTarget& Target) const
{
	// Far range (lighter) then near range (darker): fixed peaks, no randomness, so screenshots are stable
	const float FarPeaks[] = { 430, 300, 380, 250, 360, 290, 400, 320, 430 };
	const float NearPeaks[] = { 560, 470, 520, 440, 500, 460, 540, 480, 560 };
	const sf::Color Colors[2] = { sf::Color(96, 118, 160), sf::Color(52, 68, 100) };

	for (int Layer = 0; Layer < 2; Layer++)
	{
		const float* Peaks = Layer == 0 ? FarPeaks : NearPeaks;
		sf::VertexArray Range(sf::PrimitiveType::TriangleStrip);
		for (int I = 0; I < 9; I++)
		{
			float X = ScreenSize.x * I / 8.f;
			Range.append(sf::Vertex{ { X, Peaks[I] }, Colors[Layer] });
			Range.append(sf::Vertex{ { X, ScreenSize.y }, Colors[Layer] });
		}
		Target.draw(Range);
	}

	// Snow ground strip
	sf::RectangleShape Ground({ ScreenSize.x, 90.f });
	Ground.setPosition({ 0.f, ScreenSize.y - 90.f });
	Ground.setFillColor(UiStyle::Frost);
	Target.draw(Ground);
}

}   // namespace FlyMoon
