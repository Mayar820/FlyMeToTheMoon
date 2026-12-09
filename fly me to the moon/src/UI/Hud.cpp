#include "Hud.h"
#include "UiStyle.h"
#include <algorithm>
#include <cmath>

namespace FlyMoon
{

// ---------------------------------------------------------------------------------------------
// Layout (pixels) and timings
// ---------------------------------------------------------------------------------------------
static const float SLOT_SIZE = 78.f;
static const float SLOT_GAP = 14.f;
static const sf::Vector2f SLOTS_TOP_LEFT = { 24.f, 22.f };
static const float POP_DURATION = 0.6f;
static const float HINT_FADE = 0.4f;

// Atlas cells (8 columns x 64 px) for each part, in EShipPart order: power crystal 25, gear 24, tail fin 26
static const int TILE = 64;
static const int ATLAS_COLUMNS = 8;
static const int PART_TILE_IDS[3] = { 25, 24, 26 };


Hud::Hud(const sf::Font& InFont, sf::Texture* InTileAtlas, sf::Vector2f InScreenSize)
	: Font(InFont), TileAtlas(InTileAtlas), ScreenSize(InScreenSize)
{
}


void Hud::ShowHint(const std::string& Message, float Seconds)
{
	HintMessage = Message;
	HintTimeLeft = Seconds;
}


void Hud::Update(const GameState& State, float DeltaSeconds)
{
	for (int I = 0; I < 3; I++)
	{
		bool bNowCollected = State.CollectedParts[I];
		if (bNowCollected && !PreviouslyCollected[I])
			PopTimers[I] = POP_DURATION;   // just picked up: start the pop
		PreviouslyCollected[I] = bNowCollected;
		PopTimers[I] = std::max(0.f, PopTimers[I] - DeltaSeconds);
	}
	HintTimeLeft = std::max(0.f, HintTimeLeft - DeltaSeconds);
}


void Hud::Draw(sf::RenderTarget& Target, const GameState& State) const
{
	DrawPartSlots(Target, State);
	DrawLevelName(Target, State);
	DrawHint(Target);
}


void Hud::DrawPartSlots(sf::RenderTarget& Target, const GameState& State) const
{
	// Dark backing strip behind the three slots
	sf::Vector2f StripSize = { SLOT_SIZE * 3 + SLOT_GAP * 4, SLOT_SIZE + SLOT_GAP * 2 };
	sf::ConvexShape Strip = UiStyle::MakeRoundedRect(SLOTS_TOP_LEFT - sf::Vector2f(SLOT_GAP, SLOT_GAP), StripSize, 22.f);
	Strip.setFillColor(sf::Color(32, 37, 53, 170));
	Target.draw(Strip);

	for (int I = 0; I < 3; I++)
	{
		bool bCollected = State.CollectedParts[I];
		sf::Vector2f Center = SLOTS_TOP_LEFT + sf::Vector2f(I * (SLOT_SIZE + SLOT_GAP) + SLOT_SIZE / 2.f, SLOT_SIZE / 2.f);

		// Pop: quick overshoot then settle (sin over the pop duration)
		float PopProgress = PopTimers[I] / POP_DURATION;   // 1 -> 0
		float Scale = 1.f + 0.35f * std::sin(PopProgress * 3.14159f);

		if (PopTimers[I] > 0.f)   // glow ring while popping
		{
			sf::CircleShape Glow(SLOT_SIZE * 0.75f * Scale);
			Glow.setOrigin({ Glow.getRadius(), Glow.getRadius() });
			Glow.setPosition(Center);
			Glow.setFillColor(sf::Color(242, 160, 61, (std::uint8_t)(140 * PopProgress)));
			Target.draw(Glow);
		}

		sf::Vector2f Size = { SLOT_SIZE * Scale, SLOT_SIZE * Scale };
		sf::ConvexShape Slot = UiStyle::MakeRoundedRect(Center - Size / 2.f, Size, 16.f);
		Slot.setFillColor(bCollected ? sf::Color(67, 89, 125, 235) : sf::Color(32, 37, 53, 200));
		Slot.setOutlineThickness(3.f);
		Slot.setOutlineColor(bCollected ? UiStyle::Amber : UiStyle::Slate);
		Target.draw(Slot);

		DrawPartIcon(Target, (EShipPart)I, Center, SLOT_SIZE * 0.78f * Scale, bCollected);
	}

	// "1/3" counter under the slots
	std::string Counter = std::to_string(State.CollectedCount()) + " / 3  PARTS";
	sf::Text CounterText(Font, Counter, UiStyle::SMALL_SIZE);
	CounterText.setFillColor(UiStyle::Snow);
	CounterText.setOutlineThickness(2.f);
	CounterText.setOutlineColor(UiStyle::Navy);
	CounterText.setPosition({ SLOTS_TOP_LEFT.x, SLOTS_TOP_LEFT.y + SLOT_SIZE + SLOT_GAP + 6.f });
	Target.draw(CounterText);
}


void Hud::DrawPartIcon(sf::RenderTarget& Target, EShipPart Part, sf::Vector2f Center, float Size, bool bCollected) const
{
	// Missing parts are shown as a dark silhouette so the player knows what to look for
	sf::Color Tint = bCollected ? sf::Color::White : sf::Color(10, 14, 30, 160);

	if (TileAtlas)
	{
		int Id = PART_TILE_IDS[(int)Part];
		sf::Sprite Icon(*TileAtlas, sf::IntRect({ (Id % ATLAS_COLUMNS) * TILE, (Id / ATLAS_COLUMNS) * TILE }, { TILE, TILE }));
		Icon.setOrigin({ TILE / 2.f, TILE / 2.f });
		Icon.setScale({ Size / TILE, Size / TILE });
		Icon.setPosition(Center);
		Icon.setColor(Tint);
		Target.draw(Icon);
		return;
	}

	// Fallback shapes (no atlas): crystal = diamond, gear = circle, fin = triangle
	sf::Color Fill = bCollected ? (Part == EShipPart::Fin ? UiStyle::Red : Part == EShipPart::Gear ? UiStyle::Amber : UiStyle::Sky) : Tint;
	sf::CircleShape Shape(Size * 0.35f, Part == EShipPart::Crystal ? 4 : Part == EShipPart::Fin ? 3 : 24);
	Shape.setOrigin({ Shape.getRadius(), Shape.getRadius() });
	Shape.setPosition(Center);
	Shape.setFillColor(Fill);
	Target.draw(Shape);
}


void Hud::DrawLevelName(sf::RenderTarget& Target, const GameState& State) const
{
	sf::Text Name(Font, State.LevelName, UiStyle::SMALL_SIZE + 2);
	sf::FloatRect Bounds = Name.getLocalBounds();
	sf::Vector2f PanelSize = { Bounds.size.x + 40.f, 48.f };
	sf::Vector2f PanelTopLeft = { ScreenSize.x - PanelSize.x - 24.f, 22.f };

	sf::ConvexShape Panel = UiStyle::MakeRoundedRect(PanelTopLeft, PanelSize, 18.f);
	Panel.setFillColor(sf::Color(32, 37, 53, 170));
	Target.draw(Panel);

	Name.setOrigin(Bounds.position + Bounds.size / 2.f);
	Name.setPosition(PanelTopLeft + PanelSize / 2.f);
	Name.setFillColor(UiStyle::Frost);
	Target.draw(Name);
}


void Hud::DrawHint(sf::RenderTarget& Target) const
{
	if (HintTimeLeft <= 0.f)
		return;

	// Fades out during the last HINT_FADE seconds
	float Alpha = std::min(1.f, HintTimeLeft / HINT_FADE);

	sf::Text Text(Font, HintMessage, UiStyle::BODY_SIZE);
	sf::FloatRect Bounds = Text.getLocalBounds();
	sf::Vector2f PanelSize = { Bounds.size.x + 56.f, 60.f };
	sf::Vector2f PanelTopLeft = { (ScreenSize.x - PanelSize.x) / 2.f, 22.f };   // top center: the level's ground is at the bottom

	sf::ConvexShape Panel = UiStyle::MakeRoundedRect(PanelTopLeft, PanelSize, 22.f);
	Panel.setFillColor(sf::Color(32, 37, 53, (std::uint8_t)(200 * Alpha)));
	Panel.setOutlineThickness(3.f);
	Panel.setOutlineColor(sf::Color(242, 160, 61, (std::uint8_t)(255 * Alpha)));
	Target.draw(Panel);

	Text.setOrigin(Bounds.position + Bounds.size / 2.f);
	Text.setPosition(PanelTopLeft + PanelSize / 2.f);
	Text.setFillColor(sf::Color(246, 248, 248, (std::uint8_t)(255 * Alpha)));
	Target.draw(Text);
}

}   // namespace FlyMoon
