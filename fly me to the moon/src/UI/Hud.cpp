#include "Hud.h"
#include "UiStyle.h"
#include <algorithm>
#include <cmath>

namespace FlyMoon
{

// ---------------------------------------------------------------------------------------------
// Layout (pixels at 1280x720) and timings
// ---------------------------------------------------------------------------------------------
static const float HUD_OPACITY = 0.78f;       // whole HUD; the level stays visible through it
static const float MARGIN = 18.f;             // distance from the screen edges
static const float SLOT_SIZE = 52.f;
static const float SLOT_GAP = 8.f;
static const float STRIP_PAD = 7.f;           // dark strip around the three slots
static const float POP_DURATION = 0.6f;
static const float HINT_FADE = 0.4f;
static const float LEVEL_TITLE_HOLD = 3.5f;   // the level title stays this long, then fades
static const float LEVEL_TITLE_FADE = 0.8f;

// Atlas cells (8 columns x 64 px) for each part, in EShipPart order: power crystal 25, gear 24, tail fin 26
static const int TILE = 64;
static const int ATLAS_COLUMNS = 8;
static const int PART_TILE_IDS[3] = { 25, 24, 26 };


Hud::Hud(const sf::Font& InFont, sf::Texture* InTileAtlas, sf::Vector2f InScreenSize)
	: Font(InFont), TileAtlas(InTileAtlas), ScreenSize(InScreenSize),
	  Layer({ (unsigned)InScreenSize.x, (unsigned)InScreenSize.y })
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

	if (State.LevelName != ShownLevelName)   // new level: show its title again
	{
		ShownLevelName = State.LevelName;
		LevelNameTime = 0.f;
	}
	LevelNameTime += DeltaSeconds;
	HintTimeLeft = std::max(0.f, HintTimeLeft - DeltaSeconds);
}


void Hud::Draw(sf::RenderTarget& Target, const GameState& State) const
{
	// Draw everything opaque into the layer, then show the layer once at HUD_OPACITY
	// (fading each piece separately would make overlapping pieces look patchy).
	Layer.clear(sf::Color::Transparent);
	DrawPartSlots(Layer, State);
	DrawLevelName(Layer, State);
	DrawHint(Layer);
	Layer.display();

	// The layer holds premultiplied colors, so blend with (One, OneMinusSrcAlpha) and scale all four channels
	const std::uint8_t A = (std::uint8_t)(255 * HUD_OPACITY);
	sf::Sprite Sprite(Layer.getTexture());
	Sprite.setColor(sf::Color(A, A, A, A));
	Target.draw(Sprite, sf::RenderStates(sf::BlendMode(sf::BlendMode::Factor::One, sf::BlendMode::Factor::OneMinusSrcAlpha)));
}


void Hud::DrawPartSlots(sf::RenderTarget& Target, const GameState& State) const
{
	const sf::Vector2f StripPos = { MARGIN, MARGIN };
	const sf::Vector2f StripSize = { SLOT_SIZE * 3 + SLOT_GAP * 2 + STRIP_PAD * 2, SLOT_SIZE + STRIP_PAD * 2 };
	sf::ConvexShape Strip = UiStyle::MakeRoundedRect(StripPos, StripSize, 14.f);
	Strip.setFillColor(sf::Color(32, 37, 53, 190));
	Target.draw(Strip);

	for (int I = 0; I < 3; I++)
	{
		bool bCollected = State.CollectedParts[I];
		sf::Vector2f Center = StripPos + sf::Vector2f(STRIP_PAD + I * (SLOT_SIZE + SLOT_GAP) + SLOT_SIZE / 2.f, STRIP_PAD + SLOT_SIZE / 2.f);

		// Pop: quick overshoot then settle (sin over the pop duration)
		float PopProgress = PopTimers[I] / POP_DURATION;   // 1 -> 0
		float Scale = 1.f + 0.3f * std::sin(PopProgress * 3.14159f);

		if (PopTimers[I] > 0.f)   // glow ring while popping
		{
			sf::CircleShape Glow(SLOT_SIZE * 0.72f * Scale);
			Glow.setOrigin({ Glow.getRadius(), Glow.getRadius() });
			Glow.setPosition(Center);
			Glow.setFillColor(sf::Color(242, 160, 61, (std::uint8_t)(140 * PopProgress)));
			Target.draw(Glow);
		}

		sf::Vector2f Size = { SLOT_SIZE * Scale, SLOT_SIZE * Scale };
		sf::ConvexShape Slot = UiStyle::MakeRoundedRect(Center - Size / 2.f, Size, 11.f);
		Slot.setFillColor(bCollected ? sf::Color(67, 89, 125, 235) : sf::Color(22, 26, 40, 200));
		Slot.setOutlineThickness(2.f);
		Slot.setOutlineColor(bCollected ? UiStyle::Amber : sf::Color(67, 89, 125));
		Target.draw(Slot);

		DrawPartIcon(Target, (EShipPart)I, Center, SLOT_SIZE * 0.8f * Scale, bCollected);
	}
}


void Hud::DrawPartIcon(sf::RenderTarget& Target, EShipPart Part, sf::Vector2f Center, float Size, bool bCollected) const
{
	// Missing parts are shown as a faint silhouette so the player knows what to look for
	sf::Color Tint = bCollected ? sf::Color::White : sf::Color(140, 160, 190, 70);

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
	// Appears when a level starts, holds, then fades out so it doesn't sit on screen all game
	float Alpha = 1.f - std::clamp((LevelNameTime - LEVEL_TITLE_HOLD) / LEVEL_TITLE_FADE, 0.f, 1.f);
	Alpha *= std::clamp(LevelNameTime / 0.35f, 0.f, 1.f);   // quick fade-in
	if (Alpha <= 0.f)
		return;

	sf::Text Name(Font, State.LevelName, UiStyle::SMALL_SIZE);
	sf::FloatRect Bounds = Name.getLocalBounds();
	sf::Vector2f PanelSize = { Bounds.size.x + 32.f, 40.f };
	sf::Vector2f PanelTopLeft = { ScreenSize.x - PanelSize.x - MARGIN, MARGIN };

	sf::ConvexShape Panel = UiStyle::MakeRoundedRect(PanelTopLeft, PanelSize, 14.f);
	Panel.setFillColor(sf::Color(32, 37, 53, (std::uint8_t)(190 * Alpha)));
	Target.draw(Panel);

	Name.setOrigin(Bounds.position + Bounds.size / 2.f);
	Name.setPosition(PanelTopLeft + PanelSize / 2.f);
	Name.setFillColor(sf::Color(197, 209, 219, (std::uint8_t)(255 * Alpha)));
	Target.draw(Name);
}


void Hud::DrawHint(sf::RenderTarget& Target) const
{
	if (HintTimeLeft <= 0.f)
		return;

	// Fades out during the last HINT_FADE seconds
	float Alpha = std::min(1.f, HintTimeLeft / HINT_FADE);

	sf::Text Text(Font, HintMessage, UiStyle::SMALL_SIZE + 2);
	sf::FloatRect Bounds = Text.getLocalBounds();
	sf::Vector2f PanelSize = { Bounds.size.x + 44.f, 46.f };
	sf::Vector2f PanelTopLeft = { (ScreenSize.x - PanelSize.x) / 2.f, MARGIN };   // top center: the level's ground is at the bottom

	sf::ConvexShape Panel = UiStyle::MakeRoundedRect(PanelTopLeft, PanelSize, 16.f);
	Panel.setFillColor(sf::Color(32, 37, 53, (std::uint8_t)(210 * Alpha)));
	Panel.setOutlineThickness(2.f);
	Panel.setOutlineColor(sf::Color(242, 160, 61, (std::uint8_t)(255 * Alpha)));
	Target.draw(Panel);

	Text.setOrigin(Bounds.position + Bounds.size / 2.f);
	Text.setPosition(PanelTopLeft + PanelSize / 2.f);
	Text.setFillColor(sf::Color(246, 248, 248, (std::uint8_t)(255 * Alpha)));
	Target.draw(Text);
}

}   // namespace FlyMoon
