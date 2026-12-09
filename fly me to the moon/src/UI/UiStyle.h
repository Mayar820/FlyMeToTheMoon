// Shared colors, sizes and small drawing helpers for every UI element.
// Palette comes from the artists' "Frozen World" mood board, plus two warm accents.

#pragma once

#include <SFML/Graphics.hpp>
#include <string>

namespace FlyMoon
{

namespace UiStyle
{
	// --- Mood board palette -------------------------------------------------------------------
	const sf::Color Navy(32, 37, 53);      // #202535
	const sf::Color Slate(67, 89, 125);    // #43597D
	const sf::Color Blue(69, 137, 192);    // #4589C0
	const sf::Color Mauve(157, 139, 149);  // #9D8B95
	const sf::Color Sky(129, 182, 217);    // #81B6D9
	const sf::Color Frost(197, 209, 219);  // #C5D1DB
	const sf::Color Snow(246, 248, 248);   // #F6F8F8

	// --- Warm accents (scarf, fire, part glow) ------------------------------------------------
	const sf::Color Amber(242, 160, 61);   // #F2A03D
	const sf::Color Red(217, 70, 59);      // #D9463B

	// --- Credits card (matches the team's credits mock-up) -------------------------------------
	const sf::Color CardPeach(240, 178, 122);
	const sf::Color CreditsBlue(61, 127, 201);

	// --- Text sizes ---------------------------------------------------------------------------
	const unsigned TITLE_SIZE = 84;
	const unsigned HEADING_SIZE = 40;
	const unsigned BUTTON_SIZE = 34;
	const unsigned BODY_SIZE = 26;
	const unsigned SMALL_SIZE = 20;

	/** Rounded rectangle (SFML has no built-in one). Position is the top-left corner. */
	sf::ConvexShape MakeRoundedRect(sf::Vector2f Position, sf::Vector2f Size, float Radius, int PointsPerCorner = 6);

	/** Text whose origin is its center, so setPosition() places the middle of the text. */
	sf::Text MakeCenteredText(const sf::Font& Font, const std::string& String, unsigned Size, sf::Vector2f Center, sf::Color Fill);

	/** Vertical gradient filling a rectangle (used for skies). */
	sf::VertexArray MakeVerticalGradient(sf::Vector2f Size, sf::Color Top, sf::Color Bottom);
}

}   // namespace FlyMoon
