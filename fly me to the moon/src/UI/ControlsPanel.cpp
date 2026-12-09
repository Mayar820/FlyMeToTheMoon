#include "ControlsPanel.h"
#include "UiStyle.h"
#include <algorithm>
#include <cmath>

namespace FlyMoon
{

// ---------------------------------------------------------------------------------------------
// What the panel lists, top to bottom. Key labels must match Core/Controls.h.
// ---------------------------------------------------------------------------------------------
struct ControlRow
{
	const char* Keys[3];   // up to three keycaps, null = unused
	const char* Action;
	const char* Note;      // small grey text under the action, may be null
};

static const ControlRow ROWS[] = {
	{ { "A", "D", nullptr },         "MOVE",        "or the arrow keys" },
	{ { "SPACE", nullptr, nullptr }, "JUMP",        nullptr },
	{ { "E", nullptr, nullptr },     "PUSH / PULL", "hold next to a block, then walk" },
	{ { "ESC", nullptr, nullptr },   "MENU",        nullptr },
};

static const sf::Vector2f PANEL_SIZE = { 680.f, 480.f };
static const float KEY_HEIGHT = 54.f;
static const float ROW_SPACING = 78.f;
static const float OPEN_TIME = 0.45f;
static const float CLOSE_TIME = 0.3f;

static float EaseOutBack(float T)   // slight overshoot, so the panel "lands"
{
	T = std::clamp(T, 0.f, 1.f);
	const float C = 1.4f;
	return 1.f + (C + 1.f) * std::pow(T - 1.f, 3.f) + C * std::pow(T - 1.f, 2.f);
}

static sf::Color Faded(sf::Color Color, float Alpha01)
{
	Color.a = (std::uint8_t)(Color.a * std::clamp(Alpha01, 0.f, 1.f));
	return Color;
}


ControlsPanel::ControlsPanel(const sf::Font& InUiFont, const sf::Font& InTitleFont, sf::Vector2f InScreenSize)
	: UiFont(InUiFont), TitleFont(InTitleFont), ScreenSize(InScreenSize)
{
}


void ControlsPanel::Update(float DeltaSeconds)
{
	if (!bVisible)
		return;

	Time += DeltaSeconds;
	if (bClosing)
	{
		CloseAmount += DeltaSeconds / CLOSE_TIME;
		if (CloseAmount >= 1.f)
		{
			bVisible = false;
			bClosing = false;
			CloseAmount = 0.f;
		}
	}
}


float ControlsPanel::DrawKeycap(sf::RenderTarget& Target, const char* Label, sf::Vector2f TopLeft, float Alpha) const
{
	sf::Text Text(UiFont, Label, UiStyle::SMALL_SIZE + 2);
	float Width = std::max(KEY_HEIGHT, Text.getLocalBounds().size.x + 34.f);

	// Darker base gives the key depth; the face sits 5 px higher
	sf::ConvexShape Base = UiStyle::MakeRoundedRect(TopLeft + sf::Vector2f(0.f, 5.f), { Width, KEY_HEIGHT }, 10.f);
	Base.setFillColor(Faded(sf::Color(150, 166, 186), Alpha));
	Target.draw(Base);

	sf::ConvexShape Face = UiStyle::MakeRoundedRect(TopLeft, { Width, KEY_HEIGHT }, 10.f);
	Face.setFillColor(Faded(UiStyle::Snow, Alpha));
	Face.setOutlineThickness(2.f);
	Face.setOutlineColor(Faded(UiStyle::Frost, Alpha));
	Target.draw(Face);

	sf::Text Centered = UiStyle::MakeCenteredText(UiFont, Label, UiStyle::SMALL_SIZE + 2, TopLeft + sf::Vector2f(Width, KEY_HEIGHT) / 2.f, Faded(UiStyle::Navy, Alpha));
	Target.draw(Centered);
	return Width;
}


void ControlsPanel::Draw(sf::RenderTarget& Target) const
{
	if (!bVisible)
		return;

	float Open = EaseOutBack(Time / OPEN_TIME);
	float Alpha = std::clamp(Time / OPEN_TIME, 0.f, 1.f) * (1.f - CloseAmount);

	// Dim the world behind the panel
	sf::RectangleShape Dim(ScreenSize);
	Dim.setFillColor(sf::Color(14, 18, 40, (std::uint8_t)(150 * Alpha)));
	Target.draw(Dim);

	// Panel scales up from 90% with a small overshoot
	float Scale = 0.9f + 0.1f * Open;
	sf::Vector2f Size = PANEL_SIZE * Scale;
	sf::Vector2f TopLeft = (ScreenSize - Size) / 2.f;

	sf::ConvexShape Panel = UiStyle::MakeRoundedRect(TopLeft, Size, 28.f);
	Panel.setFillColor(sf::Color(32, 37, 53, (std::uint8_t)(235 * Alpha)));
	Panel.setOutlineThickness(3.f);
	Panel.setOutlineColor(Faded(UiStyle::Amber, Alpha));
	Target.draw(Panel);

	const float CenterX = ScreenSize.x / 2.f;
	sf::Text Title = UiStyle::MakeCenteredText(TitleFont, "HOW TO PLAY", UiStyle::HEADING_SIZE, { CenterX, TopLeft.y + 52.f }, Faded(UiStyle::Snow, Alpha));
	Target.draw(Title);

	sf::RectangleShape Divider({ 220.f, 2.f });
	Divider.setOrigin({ 110.f, 1.f });
	Divider.setPosition({ CenterX, TopLeft.y + 88.f });
	Divider.setFillColor(Faded(UiStyle::Amber, Alpha));
	Target.draw(Divider);

	// Rows: keycaps right-aligned to the middle column, action text left-aligned after it
	const float KEYS_RIGHT = CenterX - 70.f;
	const float ACTION_LEFT = CenterX - 40.f;
	float RowY = TopLeft.y + 120.f;
	for (const ControlRow& Row : ROWS)
	{
		// Measure total key width first so the keys end exactly at KEYS_RIGHT
		float TotalWidth = 0.f;
		int KeyCount = 0;
		for (const char* Key : Row.Keys)
		{
			if (!Key) break;
			sf::Text Measure(UiFont, Key, UiStyle::SMALL_SIZE + 2);
			TotalWidth += std::max(KEY_HEIGHT, Measure.getLocalBounds().size.x + 34.f);
			KeyCount++;
		}
		TotalWidth += (KeyCount - 1) * 12.f;

		float X = KEYS_RIGHT - TotalWidth;
		for (int K = 0; K < KeyCount; K++)
			X += DrawKeycap(Target, Row.Keys[K], { X, RowY }, Alpha) + 12.f;

		sf::Text Action(UiFont, Row.Action, UiStyle::BODY_SIZE);
		Action.setFillColor(Faded(UiStyle::Snow, Alpha));
		float ActionY = Row.Note ? RowY + 2.f : RowY + 12.f;
		Action.setPosition({ ACTION_LEFT, ActionY });
		Target.draw(Action);

		if (Row.Note)
		{
			sf::Text Note(UiFont, Row.Note, UiStyle::SMALL_SIZE - 4);
			Note.setFillColor(Faded(UiStyle::Sky, Alpha));
			Note.setPosition({ ACTION_LEFT, RowY + 34.f });
			Target.draw(Note);
		}
		RowY += ROW_SPACING;
	}

	// Pulsing prompt
	float Pulse = 0.7f + 0.3f * std::sin(Time * 3.f);
	sf::Text Prompt = UiStyle::MakeCenteredText(UiFont, "PRESS ANY KEY TO BEGIN", UiStyle::SMALL_SIZE,
		{ CenterX, TopLeft.y + Size.y - 34.f }, Faded(UiStyle::Amber, Alpha * Pulse));
	Target.draw(Prompt);
}

}   // namespace FlyMoon
