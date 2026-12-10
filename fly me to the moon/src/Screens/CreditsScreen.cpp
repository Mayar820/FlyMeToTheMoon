#include "CreditsScreen.h"
#include "../Core/Game.h"
#include "../UI/SnowBackdrop.h"
#include "../UI/UiStyle.h"
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

// ==========================================
// THE NAMES (the only place to edit them; group titles are a guess, please confirm with the team)
// ==========================================

struct CreditGroup
{
	const char* title;
	vector<string> names;
};

static const vector<CreditGroup> CREDIT_GROUPS = {
	{ "PROGRAMMING", { "Ahmed Gobba", "Aseel Reda", "Mohamed Khoudeir", "Mayar Mohamed" } },
	{ "ART",         { "Maryam Abodabash", "Nada Hassan", "Nayera Mohamed" } },
};

// Layout and animation timings
static const Vector2f PANEL_SIZE = { 430, 330 };
static const float PANEL_GAP = 60;
static const float PANELS_TOP = 220;
static const float NAME_SPACING = 52;
static const float FIRST_NAME_DELAY = 0.35f;   // seconds before the first name appears
static const float NAME_STAGGER = 0.12f;       // delay between names
static const float NAME_FADE_TIME = 0.45f;

struct Star
{
	Vector2f position;
	float size = 1.5f;
	float twinklePhase = 0;
};

// This screen's data
static Backdrop backdrop;
static vector<Star> stars;
static float creditsTime = 0;   // drives the fade-ins, the twinkle and the moon glow


static float RandomRange(float minValue, float maxValue)
{
	return minValue + (maxValue - minValue) * (rand() / (float)RAND_MAX);
}

void StartCreditsScreen()
{
	CreateBackdrop(backdrop, 90);
	creditsTime = 0;

	stars.clear();
	for (int i = 0; i < 70; i++)
	{
		Star star;
		star.position = { RandomRange(0, WIDTH), RandomRange(0, 260) };
		star.size = RandomRange(0.8f, 2.2f);
		star.twinklePhase = RandomRange(0, 6.28f);
		stars.push_back(star);
	}
}

void HandleCreditsEvent(const Event& event)
{
	if (const auto* key = event.getIf<Event::KeyPressed>())
	{
		Keyboard::Key code = key->code;
		if (code == Keyboard::Key::Escape || code == Keyboard::Key::Enter || code == Keyboard::Key::Backspace || code == Keyboard::Key::Space)
			ChangeScreen(TITLE_SCREEN);
	}
	else if (event.is<Event::MouseButtonPressed>())
	{
		ChangeScreen(TITLE_SCREEN);
	}
}

void UpdateCreditsScreen(float deltaTime)
{
	creditsTime += deltaTime;
	UpdateBackdrop(backdrop, deltaTime);

	// Keep the ending song rolling through the credits (or the menu song if opened from the title).
	UpdateAudio(game.audio, deltaTime, false, false, false, false);
}


// ==========================================
// DRAWING
// ==========================================

static void DrawMoonAndStars(RenderTarget& target)
{
	CircleShape dot;
	for (const Star& star : stars)
	{
		float twinkle = 0.55f + 0.45f * sin(creditsTime * 2.2f + star.twinklePhase);
		dot.setRadius(star.size);
		dot.setPosition(star.position);
		dot.setFillColor(Color(255, 250, 235, (uint8_t)(220 * twinkle)));
		target.draw(dot);
	}

	// Big moon on the right, with a soft pulsing halo (three fading rings)
	Vector2f moonCenter = { WIDTH - 170.f, 150 };
	const float MOON_RADIUS = 92;
	float pulse = 1 + 0.03f * sin(creditsTime * 1.2f);
	for (int ring = 3; ring >= 1; ring--)
	{
		float radius = MOON_RADIUS * (1 + 0.22f * ring) * pulse;
		CircleShape halo(radius, 60);
		halo.setOrigin({ radius, radius });
		halo.setPosition(moonCenter);
		halo.setFillColor(Color(255, 226, 170, (uint8_t)(9 * (4 - ring))));
		target.draw(halo);
	}

	CircleShape moon(MOON_RADIUS, 60);
	moon.setOrigin({ MOON_RADIUS, MOON_RADIUS });
	moon.setPosition(moonCenter);
	moon.setFillColor(Color(250, 236, 200));
	target.draw(moon);

	// A few soft craters so it reads as the moon, not a lamp: { x offset, y offset, radius }
	float craters[4][3] = { { -28, -20, 16 }, { 22, 18, 22 }, { 30, -34, 9 }, { -18, 40, 11 } };
	for (int i = 0; i < 4; i++)
	{
		CircleShape crater(craters[i][2]);
		crater.setOrigin({ craters[i][2], craters[i][2] });
		crater.setPosition(moonCenter + Vector2f(craters[i][0], craters[i][1]));
		crater.setFillColor(Color(226, 206, 168));
		target.draw(crater);
	}
}

static void DrawHeader(RenderTarget& target)
{
	float appear = EaseOutCubic(creditsTime / 0.6f);
	float drop = (1 - appear) * -30;   // the header settles down from above

	Text small = MakeCenteredText(game.uiFont, "FLY ME TO THE MOON", SMALL_SIZE, { WIDTH / 2.f, 58 + drop }, Faded(AMBER, appear));
	SetLetterSpacingCentered(small, 3);
	target.draw(small);

	Text title = MakeCenteredText(game.titleFont, "MADE  BY", TITLE_SIZE - 16, { WIDTH / 2.f, 135 + drop }, Faded(SNOW, appear));
	title.setOutlineThickness(5);
	title.setOutlineColor(Faded(NAVY, appear));
	target.draw(title);

	// Thin line with a small diamond in the middle, like a book's chapter divider
	float lineHalf = 150 * appear;
	RectangleShape line({ lineHalf * 2, 2 });
	line.setOrigin({ lineHalf, 1 });
	line.setPosition({ WIDTH / 2.f, 182 });
	line.setFillColor(Faded(FROST, 0.7f * appear));
	target.draw(line);

	CircleShape diamond(7, 4);
	diamond.setOrigin({ 7, 7 });
	diamond.setPosition({ WIDTH / 2.f, 182 });
	diamond.setFillColor(Faded(AMBER, appear));
	target.draw(diamond);
}

// Amber badge: programming = a gear, art = a brush tip
static void DrawGroupIcon(RenderTarget& target, int groupIndex, Vector2f center)
{
	CircleShape badge(24, 40);
	badge.setOrigin({ 24, 24 });
	badge.setPosition(center);
	badge.setFillColor(Color(242, 160, 61, 40));
	badge.setOutlineThickness(2);
	badge.setOutlineColor(AMBER);
	target.draw(badge);

	if (groupIndex == 0)
	{
		RectangleShape tooth({ 7, 32 });
		tooth.setOrigin({ 3.5f, 16 });
		tooth.setPosition(center);
		tooth.setFillColor(AMBER);
		for (int angle = 0; angle < 180; angle += 45)
		{
			tooth.setRotation(degrees((float)angle));
			target.draw(tooth);
		}

		CircleShape ring(11);
		ring.setOrigin({ 11, 11 });
		ring.setPosition(center);
		ring.setFillColor(AMBER);
		target.draw(ring);

		CircleShape hole(4.5f);
		hole.setOrigin({ 4.5f, 4.5f });
		hole.setPosition(center);
		hole.setFillColor(NAVY);
		target.draw(hole);
	}
	else
	{
		ConvexShape brush(5);
		brush.setPoint(0, { 0, -14 });
		brush.setPoint(1, { 5, -4 });
		brush.setPoint(2, { 4, 8 });
		brush.setPoint(3, { -4, 8 });
		brush.setPoint(4, { -5, -4 });
		brush.setFillColor(AMBER);
		brush.setPosition(center);
		brush.setRotation(degrees(35));
		target.draw(brush);

		RectangleShape handle({ 4, 12 });
		handle.setOrigin({ 2, -8 });
		handle.setPosition(center);
		handle.setRotation(degrees(35));
		handle.setFillColor(FROST);
		target.draw(handle);
	}
}

static void DrawGroupPanel(RenderTarget& target, int groupIndex, Vector2f topLeft, int firstNameIndex)
{
	const CreditGroup& group = CREDIT_GROUPS[groupIndex];

	// Panels rise in a little after the header, one after the other
	float appear = EaseOutCubic((creditsTime - 0.15f - groupIndex * 0.12f) / 0.6f);
	topLeft.y += (1 - appear) * 40;

	// Frosted glass: see-through navy body, frost rim, lighter band along the top
	ConvexShape glass = MakeRoundedRect(topLeft, PANEL_SIZE, 26);
	glass.setFillColor(Color(32, 37, 53, (uint8_t)(205 * appear)));
	glass.setOutlineThickness(2);
	glass.setOutlineColor(Faded(Color(197, 209, 219, 150), appear));
	target.draw(glass);

	ConvexShape shine = MakeRoundedRect(topLeft + Vector2f(10, 8), { PANEL_SIZE.x - 20, 10 }, 5);
	shine.setFillColor(Color(255, 255, 255, (uint8_t)(22 * appear)));
	target.draw(shine);

	// Icon + group title + short underline
	float centerX = topLeft.x + PANEL_SIZE.x / 2;
	DrawGroupIcon(target, groupIndex, { centerX, topLeft.y + 46 });

	Text groupTitle = MakeCenteredText(game.uiFont, group.title, SMALL_SIZE + 2, { centerX, topLeft.y + 90 }, Faded(AMBER, appear));
	SetLetterSpacingCentered(groupTitle, 2.5f);
	target.draw(groupTitle);

	RectangleShape underline({ 60 * appear, 2 });
	underline.setOrigin({ 30 * appear, 1 });
	underline.setPosition({ centerX, topLeft.y + 110 });
	underline.setFillColor(Faded(AMBER, 0.8f * appear));
	target.draw(underline);

	// Names fade and slide in one by one
	for (int i = 0; i < (int)group.names.size(); i++)
	{
		float delay = FIRST_NAME_DELAY + (firstNameIndex + i) * NAME_STAGGER;
		float nameAppear = EaseOutCubic((creditsTime - delay) / NAME_FADE_TIME);
		float y = topLeft.y + 148 + i * NAME_SPACING + (1 - nameAppear) * 14;

		Text name = MakeCenteredText(game.uiFont, group.names[i], BODY_SIZE + 4, { centerX, y }, Faded(SNOW, nameAppear));
		name.setOrigin({ name.getOrigin().x, (BODY_SIZE + 4) * 0.62f });   // same baseline for every name ("y" would shift it)
		target.draw(name);
	}
}

static void DrawFooter(RenderTarget& target)
{
	float appear = EaseOutCubic((creditsTime - 1.2f) / 0.8f);   // comes after all the names

	Text thanks = MakeCenteredText(game.uiFont, "THANKS FOR PLAYING", BODY_SIZE, { WIDTH / 2.f, 598 }, Faded(FROST, appear));
	thanks.setOutlineThickness(3);
	thanks.setOutlineColor(Faded(NAVY, appear));
	SetLetterSpacingCentered(thanks, 2);
	target.draw(thanks);
}

void DrawCreditsScreen(RenderTarget& target)
{
	DrawBackdrop(target, backdrop);
	DrawMoonAndStars(target);
	DrawHeader(target);

	// Panels side by side in the middle; names are counted across groups so they fade in as one sequence
	int groupCount = (int)CREDIT_GROUPS.size();
	float rowWidth = groupCount * PANEL_SIZE.x + (groupCount - 1) * PANEL_GAP;
	float x = (WIDTH - rowWidth) / 2;
	int nameIndex = 0;
	for (int g = 0; g < groupCount; g++)
	{
		DrawGroupPanel(target, g, { x, PANELS_TOP }, nameIndex);
		nameIndex += (int)CREDIT_GROUPS[g].names.size();
		x += PANEL_SIZE.x + PANEL_GAP;
	}

	DrawFooter(target);
}
