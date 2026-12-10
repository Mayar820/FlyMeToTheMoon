#pragma once

#include <SFML/Graphics.hpp>
#include <string>

using namespace std;
using namespace sf;

// ==========================================
// COLORS (artists' "Frozen World" mood board + two warm accents)
// ==========================================

const Color NAVY(32, 37, 53);      // #202535
const Color SLATE(67, 89, 125);    // #43597D
const Color BLUE(69, 137, 192);    // #4589C0
const Color MAUVE(157, 139, 149);  // #9D8B95
const Color SKY(129, 182, 217);    // #81B6D9
const Color FROST(197, 209, 219);  // #C5D1DB
const Color SNOW(246, 248, 248);   // #F6F8F8
const Color AMBER(242, 160, 61);   // #F2A03D  scarf, fire, part glow
const Color RED(217, 70, 59);      // #D9463B

// ==========================================
// TEXT SIZES
// ==========================================

const unsigned TITLE_SIZE = 84;
const unsigned HEADING_SIZE = 40;
const unsigned BUTTON_SIZE = 34;
const unsigned BODY_SIZE = 26;
const unsigned SMALL_SIZE = 20;

// ==========================================
// HELPER METHODS
// ==========================================

// Rounded rectangle (SFML has none). position = top-left corner.
ConvexShape MakeRoundedRect(Vector2f position, Vector2f size, float radius, int pointsPerCorner = 6);

// Text whose middle is placed at "center"
Text MakeCenteredText(const Font& font, const string& str, unsigned size, Vector2f center, Color color);

// Wider letter spacing for a centered text. Use this instead of text.setLetterSpacing(),
// which makes the text wider to the right only (it would drift off-center).
void SetLetterSpacingCentered(Text& text, float spacing);

// Top-to-bottom color gradient filling a rectangle (skies)
VertexArray MakeVerticalGradient(Vector2f size, Color top, Color bottom);

// Same color with its alpha multiplied by alpha01 (0 = invisible, 1 = unchanged)
Color Faded(Color color, float alpha01);

// 0 -> 1 curve that starts fast and slows down at the end (for smooth animations)
float EaseOutCubic(float t);
