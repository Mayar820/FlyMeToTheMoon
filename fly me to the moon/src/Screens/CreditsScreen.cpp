#include "CreditsScreen.h"
#include "TitleScreen.h"
#include "../Core/Game.h"
#include "../UI/UiStyle.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

// ---------------------------------------------------------------------------------------------
// The only place to edit names. Each group gets its own panel, left to right.
// (Group titles are a guess: please confirm with the team.)
// ---------------------------------------------------------------------------------------------
struct CreditGroup
{
	const char* Title;
	std::vector<std::string> Names;
};

static const std::vector<CreditGroup> CREDIT_GROUPS = {
	{ "PROGRAMMING", { "Ahmed Gobba", "Aseel Reda", "Mohamed Khoudeir", "Mayar Mohamed" } },
	{ "ART",         { "Maryam Abodabash", "Nada Hassan", "Nayera Mohamed" } },
};

// ---------------------------------------------------------------------------------------------
// Layout and animation timings
// ---------------------------------------------------------------------------------------------
static const sf::Vector2f PANEL_SIZE = { 430.f, 330.f };
static const float PANEL_GAP = 60.f;
static const float PANELS_TOP = 220.f;
static const float NAME_SPACING = 52.f;
static const float FIRST_NAME_DELAY = 0.35f;   // seconds before the first name appears
static const float NAME_STAGGER = 0.12f;       // delay between consecutive names
static const float NAME_FADE_TIME = 0.45f;

static float RandomRange(float Min, float Max)
{
	return Min + (Max - Min) * (std::rand() / (float)RAND_MAX);
}

static float EaseOutCubic(float T)
{
	T = std::clamp(T, 0.f, 1.f);
	return 1.f - std::pow(1.f - T, 3.f);
}

static sf::Color WithAlpha(sf::Color Color, float Alpha01)
{
	Color.a = (std::uint8_t)(Color.a * std::clamp(Alpha01, 0.f, 1.f));
	return Color;
}


CreditsScreen::CreditsScreen(Game& InGame)
	: Screen(InGame), Backdrop(InGame.GetSize(), 90)
{
	const sf::Vector2f ScreenSize = TheGame.GetSize();
	Stars.resize(70);
	for (Star& Each : Stars)
	{
		Each.Position = { RandomRange(0.f, ScreenSize.x), RandomRange(0.f, 260.f) };
		Each.Size = RandomRange(0.8f, 2.2f);
		Each.TwinklePhase = RandomRange(0.f, 6.28f);
	}
}


void CreditsScreen::GoBack()
{
	TheGame.ChangeScreen(std::make_unique<TitleScreen>(TheGame));
}


void CreditsScreen::HandleEvent(const sf::Event& Event)
{
	if (const auto* Key = Event.getIf<sf::Event::KeyPressed>())
	{
		using K = sf::Keyboard::Key;
		if (Key->code == K::Escape || Key->code == K::Enter || Key->code == K::Backspace || Key->code == K::Space)
			GoBack();
	}
	else if (Event.is<sf::Event::MouseButtonPressed>())
		GoBack();
}


void CreditsScreen::Update(float DeltaSeconds)
{
	Time += DeltaSeconds;
	Backdrop.Update(DeltaSeconds);
}


void CreditsScreen::Draw(sf::RenderTarget& Target)
{
	Backdrop.Draw(Target);
	DrawMoonAndStars(Target);
	DrawHeader(Target);

	// Panels centered as a row; names are numbered across groups so they fade in as one sequence
	const sf::Vector2f ScreenSize = TheGame.GetSize();
	float RowWidth = CREDIT_GROUPS.size() * PANEL_SIZE.x + (CREDIT_GROUPS.size() - 1) * PANEL_GAP;
	float X = (ScreenSize.x - RowWidth) / 2.f;
	int NameIndex = 0;
	for (int G = 0; G < (int)CREDIT_GROUPS.size(); G++)
	{
		DrawGroupPanel(Target, G, { X, PANELS_TOP }, PANEL_SIZE, NameIndex);
		NameIndex += (int)CREDIT_GROUPS[G].Names.size();
		X += PANEL_SIZE.x + PANEL_GAP;
	}

	DrawFooter(Target);
}


void CreditsScreen::DrawMoonAndStars(sf::RenderTarget& Target) const
{
	sf::CircleShape Dot;
	for (const Star& Each : Stars)
	{
		float Twinkle = 0.55f + 0.45f * std::sin(Time * 2.2f + Each.TwinklePhase);
		Dot.setRadius(Each.Size);
		Dot.setPosition(Each.Position);
		Dot.setFillColor(sf::Color(255, 250, 235, (std::uint8_t)(220 * Twinkle)));
		Target.draw(Dot);
	}

	// Big moon low on the right, with a soft pulsing halo (three fading rings)
	const sf::Vector2f MoonCenter = { TheGame.GetSize().x - 170.f, 150.f };
	const float MOON_RADIUS = 92.f;
	float Pulse = 1.f + 0.03f * std::sin(Time * 1.2f);
	for (int Ring = 3; Ring >= 1; Ring--)
	{
		float Radius = MOON_RADIUS * (1.f + 0.22f * Ring) * Pulse;
		sf::CircleShape Halo(Radius, 60);
		Halo.setOrigin({ Radius, Radius });
		Halo.setPosition(MoonCenter);
		Halo.setFillColor(sf::Color(255, 226, 170, (std::uint8_t)(9 * (4 - Ring))));
		Target.draw(Halo);
	}

	sf::CircleShape Moon(MOON_RADIUS, 60);
	Moon.setOrigin({ MOON_RADIUS, MOON_RADIUS });
	Moon.setPosition(MoonCenter);
	Moon.setFillColor(sf::Color(250, 236, 200));
	Target.draw(Moon);

	// A few soft craters so it reads as the moon, not a lamp
	const sf::Vector3f Craters[] = { { -28.f, -20.f, 16.f }, { 22.f, 18.f, 22.f }, { 30.f, -34.f, 9.f }, { -18.f, 40.f, 11.f } };
	for (const sf::Vector3f& C : Craters)
	{
		sf::CircleShape Crater(C.z);
		Crater.setOrigin({ C.z, C.z });
		Crater.setPosition(MoonCenter + sf::Vector2f(C.x, C.y));
		Crater.setFillColor(sf::Color(226, 206, 168));
		Target.draw(Crater);
	}
}


void CreditsScreen::DrawHeader(sf::RenderTarget& Target) const
{
	const sf::Vector2f ScreenSize = TheGame.GetSize();
	const sf::Font& Font = TheGame.GetUiFont();
	float Appear = EaseOutCubic(Time / 0.6f);
	float Drop = (1.f - Appear) * -30.f;   // header settles down from above

	sf::Text Small = UiStyle::MakeCenteredText(Font, "FLY ME TO THE MOON", UiStyle::SMALL_SIZE, { ScreenSize.x / 2.f, 82.f + Drop }, WithAlpha(UiStyle::Amber, Appear));
	Small.setLetterSpacing(3.f);
	Target.draw(Small);

	sf::Text Title = UiStyle::MakeCenteredText(Font, "MADE  BY", UiStyle::TITLE_SIZE - 12, { ScreenSize.x / 2.f, 135.f + Drop }, WithAlpha(UiStyle::Snow, Appear));
	Title.setOutlineThickness(5.f);
	Title.setOutlineColor(WithAlpha(UiStyle::Navy, Appear));
	Target.draw(Title);

	// Thin line with a small diamond in the middle, like a book's chapter divider
	float LineHalf = 150.f * Appear;
	sf::RectangleShape Line({ LineHalf * 2.f, 2.f });
	Line.setOrigin({ LineHalf, 1.f });
	Line.setPosition({ ScreenSize.x / 2.f, 182.f });
	Line.setFillColor(WithAlpha(UiStyle::Frost, 0.7f * Appear));
	Target.draw(Line);

	sf::CircleShape Diamond(7.f, 4);
	Diamond.setOrigin({ 7.f, 7.f });
	Diamond.setPosition({ ScreenSize.x / 2.f, 182.f });
	Diamond.setFillColor(WithAlpha(UiStyle::Amber, Appear));
	Target.draw(Diamond);
}


void CreditsScreen::DrawGroupPanel(sf::RenderTarget& Target, int GroupIndex, sf::Vector2f TopLeft, sf::Vector2f Size, int FirstNameIndex) const
{
	const CreditGroup& Group = CREDIT_GROUPS[GroupIndex];
	const sf::Font& Font = TheGame.GetUiFont();

	// Panel rises in slightly after the header; the second panel follows the first
	float Appear = EaseOutCubic((Time - 0.15f - GroupIndex * 0.12f) / 0.6f);
	TopLeft.y += (1.f - Appear) * 40.f;

	// Frosted glass: translucent navy body, frost rim, lighter band along the top edge
	sf::ConvexShape Glass = UiStyle::MakeRoundedRect(TopLeft, Size, 26.f);
	Glass.setFillColor(sf::Color(32, 37, 53, (std::uint8_t)(205 * Appear)));
	Glass.setOutlineThickness(2.f);
	Glass.setOutlineColor(WithAlpha(sf::Color(197, 209, 219, 150), Appear));
	Target.draw(Glass);

	sf::ConvexShape Shine = UiStyle::MakeRoundedRect(TopLeft + sf::Vector2f(10.f, 8.f), { Size.x - 20.f, 10.f }, 5.f);
	Shine.setFillColor(sf::Color(255, 255, 255, (std::uint8_t)(22 * Appear)));
	Target.draw(Shine);

	// Icon + group title
	float CenterX = TopLeft.x + Size.x / 2.f;
	DrawGroupIcon(Target, GroupIndex, { CenterX, TopLeft.y + 46.f });

	sf::Text GroupTitle = UiStyle::MakeCenteredText(Font, Group.Title, UiStyle::SMALL_SIZE + 2, { CenterX, TopLeft.y + 90.f }, WithAlpha(UiStyle::Amber, Appear));
	GroupTitle.setLetterSpacing(2.5f);
	Target.draw(GroupTitle);

	sf::RectangleShape Underline({ 60.f * Appear, 2.f });
	Underline.setOrigin({ 30.f * Appear, 1.f });
	Underline.setPosition({ CenterX, TopLeft.y + 110.f });
	Underline.setFillColor(WithAlpha(UiStyle::Amber, 0.8f * Appear));
	Target.draw(Underline);

	// Names fade and slide in one by one
	for (int I = 0; I < (int)Group.Names.size(); I++)
	{
		float Delay = FIRST_NAME_DELAY + (FirstNameIndex + I) * NAME_STAGGER;
		float NameAppear = EaseOutCubic((Time - Delay) / NAME_FADE_TIME);
		float Y = TopLeft.y + 148.f + I * NAME_SPACING + (1.f - NameAppear) * 14.f;

		sf::Text Name = UiStyle::MakeCenteredText(Font, Group.Names[I], UiStyle::BODY_SIZE + 4, { CenterX, Y }, WithAlpha(UiStyle::Snow, NameAppear));
		Name.setOrigin({ Name.getOrigin().x, (UiStyle::BODY_SIZE + 4) * 0.62f });   // same baseline for every name (letters like "y" would shift it)
		Target.draw(Name);
	}
}


void CreditsScreen::DrawGroupIcon(sf::RenderTarget& Target, int GroupIndex, sf::Vector2f Center) const
{
	// Amber badge; programming = a gear (circle + teeth), art = a brush tip (tilted teardrop)
	sf::CircleShape Badge(24.f, 40);
	Badge.setOrigin({ 24.f, 24.f });
	Badge.setPosition(Center);
	Badge.setFillColor(sf::Color(242, 160, 61, 40));
	Badge.setOutlineThickness(2.f);
	Badge.setOutlineColor(UiStyle::Amber);
	Target.draw(Badge);

	if (GroupIndex == 0)
	{
		sf::RectangleShape Tooth({ 7.f, 32.f });
		Tooth.setOrigin({ 3.5f, 16.f });
		Tooth.setPosition(Center);
		Tooth.setFillColor(UiStyle::Amber);
		for (int Angle = 0; Angle < 180; Angle += 45)
		{
			Tooth.setRotation(sf::degrees((float)Angle));
			Target.draw(Tooth);
		}
		sf::CircleShape Ring(11.f);
		Ring.setOrigin({ 11.f, 11.f });
		Ring.setPosition(Center);
		Ring.setFillColor(UiStyle::Amber);
		Target.draw(Ring);

		sf::CircleShape Hole(4.5f);
		Hole.setOrigin({ 4.5f, 4.5f });
		Hole.setPosition(Center);
		Hole.setFillColor(sf::Color(32, 37, 53));
		Target.draw(Hole);
	}
	else
	{
		sf::ConvexShape Brush(5);
		Brush.setPoint(0, { 0.f, -14.f });
		Brush.setPoint(1, { 5.f, -4.f });
		Brush.setPoint(2, { 4.f, 8.f });
		Brush.setPoint(3, { -4.f, 8.f });
		Brush.setPoint(4, { -5.f, -4.f });
		Brush.setFillColor(UiStyle::Amber);
		Brush.setPosition(Center);
		Brush.setRotation(sf::degrees(35.f));
		Target.draw(Brush);

		sf::RectangleShape Handle({ 4.f, 12.f });
		Handle.setOrigin({ 2.f, -8.f });
		Handle.setPosition(Center);
		Handle.setRotation(sf::degrees(35.f));
		Handle.setFillColor(UiStyle::Frost);
		Target.draw(Handle);
	}
}


void CreditsScreen::DrawFooter(sf::RenderTarget& Target) const
{
	const sf::Vector2f ScreenSize = TheGame.GetSize();
	const sf::Font& Font = TheGame.GetUiFont();
	float Appear = EaseOutCubic((Time - 1.2f) / 0.8f);   // arrives after all names

	sf::Text Thanks = UiStyle::MakeCenteredText(Font, "THANKS FOR PLAYING", UiStyle::BODY_SIZE, { ScreenSize.x / 2.f, 598.f }, WithAlpha(UiStyle::Frost, Appear));
	Thanks.setOutlineThickness(3.f);
	Thanks.setOutlineColor(WithAlpha(UiStyle::Navy, Appear));
	Thanks.setLetterSpacing(2.f);
	Target.draw(Thanks);

	sf::Text Back = UiStyle::MakeCenteredText(Font, "ESC  -  BACK", UiStyle::SMALL_SIZE - 2, { ScreenSize.x / 2.f, ScreenSize.y - 36.f }, WithAlpha(UiStyle::Slate, Appear));
	Target.draw(Back);
}
