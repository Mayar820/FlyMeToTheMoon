#include "GameScreen.h"
#include "TitleScreen.h"
#include "../Core/Game.h"
#include "../UI/UiStyle.h"
#include <cmath>
#include <cstdlib>

// ---------------------------------------------------------------------------------------------
// Preview scene settings (64 px atlas cells, see the team's tile museum for the ID list)
// ---------------------------------------------------------------------------------------------
static const int TILE = 64;
static const int ATLAS_COLUMNS = 8;
static const int GROUND_ROWS = 2;   // snow top row + one rock fill row
enum ETileId
{
	SNOW_LEFT = 1, SNOW_A = 2, SNOW_B = 3, SNOW_RIGHT = 4, ROCK_FILL = 5,
	SNOW_PINE = 28, COVER_ROCK = 29, LANTERN = 30, YOUNG_PINE = 72, BERRY_BUSH = 73,
	AMBER_CLUSTER = 74, OUTCROP = 76, TRAIL_SIGN = 77, CRASHED_SHIP = 78
};

// Props standing on the ground: { tile id, column } (columns of a 20-column screen)
struct PropPlacement { int TileId; int Column; };
static const PropPlacement PROPS[] = {
	{ SNOW_PINE, 0 }, { CRASHED_SHIP, 2 }, { BERRY_BUSH, 4 }, { LANTERN, 6 }, { YOUNG_PINE, 8 },
	{ COVER_ROCK, 11 }, { AMBER_CLUSTER, 13 }, { SNOW_PINE, 15 }, { TRAIL_SIGN, 17 }, { OUTCROP, 18 }, { SNOW_PINE, 19 }
};


GameScreen::GameScreen(Game& InGame)
	: Screen(InGame), TheHud(InGame.GetUiFont(), InGame.GetTileAtlas(), InGame.GetSize()),
	  HowToPlay(InGame.GetUiFont(), InGame.GetTitleFont(), InGame.GetSize())
{
	if (!TheGame.HasSeenControls())
	{
		HowToPlay.Show();
		TheGame.MarkControlsSeen();
		bWasShowingControls = true;   // the goal hint appears once the panel closes (see Update)
	}
	else
		TheHud.ShowHint("FIND THE 3 LOST SHIP PARTS", 4.f);

	const sf::Vector2f ScreenSize = TheGame.GetSize();
	for (int I = 0; I < 80; I++)
		Snowflakes.push_back({ (float)(std::rand() % (int)ScreenSize.x), (float)(std::rand() % (int)ScreenSize.y), 1.2f + (std::rand() % 20) / 10.f });
}


void GameScreen::HandleEvent(const sf::Event& Event)
{
	// While "how to play" is open, any key or click closes it and nothing else reacts
	if (HowToPlay.IsVisible())
	{
		if (Event.is<sf::Event::KeyPressed>() || Event.is<sf::Event::MouseButtonPressed>())
			HowToPlay.Dismiss();
		return;
	}

	const auto* Key = Event.getIf<sf::Event::KeyPressed>();
	if (!Key)
		return;

	using K = sf::Keyboard::Key;
	GameState& State = TheGame.GetState();

	if (Key->code == K::Escape)
		TheGame.ChangeScreen(std::make_unique<TitleScreen>(TheGame));

	// --- DEBUG: remove once gameplay collects parts for real ---------------------------------
	if (Key->code == K::Num1) State.CollectedParts[(int)EShipPart::Crystal] = !State.CollectedParts[(int)EShipPart::Crystal];
	if (Key->code == K::Num2) State.CollectedParts[(int)EShipPart::Gear] = !State.CollectedParts[(int)EShipPart::Gear];
	if (Key->code == K::Num3) State.CollectedParts[(int)EShipPart::Fin] = !State.CollectedParts[(int)EShipPart::Fin];
	if (Key->code == K::H)    TheHud.ShowHint("PUSH THE ROCK INTO THE GAP", 3.f);
}


void GameScreen::Update(float DeltaSeconds)
{
	Time += DeltaSeconds;
	HowToPlay.Update(DeltaSeconds);
	if (bWasShowingControls && !HowToPlay.IsVisible())   // panel just finished closing
	{
		bWasShowingControls = false;
		TheHud.ShowHint("FIND THE 3 LOST SHIP PARTS", 4.f);
	}
	TheHud.Update(TheGame.GetState(), DeltaSeconds);

	const sf::Vector2f ScreenSize = TheGame.GetSize();
	for (sf::Vector3f& Flake : Snowflakes)
	{
		Flake.y += (20.f + Flake.z * 15.f) * DeltaSeconds;
		Flake.x += std::sin(Time + Flake.x * 0.01f) * 10.f * DeltaSeconds;
		if (Flake.y > ScreenSize.y) { Flake.y = -4.f; Flake.x = (float)(std::rand() % (int)ScreenSize.x); }
	}
}


void GameScreen::Draw(sf::RenderTarget& Target)
{
	DrawWorld(Target);
	TheHud.Draw(Target, TheGame.GetState());   // HUD on top of the world
	HowToPlay.Draw(Target);                    // panel on top of everything (draws nothing when hidden)
}


void GameScreen::DrawWorld(sf::RenderTarget& Target) const
{
	const sf::Vector2f ScreenSize = TheGame.GetSize();
	Target.draw(UiStyle::MakeVerticalGradient(ScreenSize, sf::Color(118, 172, 214), sf::Color(214, 228, 240)));
	DrawMountains(Target);
	DrawGroundAndProps(Target);

	sf::CircleShape Flake;
	Flake.setFillColor(sf::Color(255, 255, 255, 210));
	for (const sf::Vector3f& Each : Snowflakes)
	{
		Flake.setRadius(Each.z);
		Flake.setPosition({ Each.x, Each.y });
		Target.draw(Flake);
	}
}


void GameScreen::DrawMountains(sf::RenderTarget& Target) const
{
	// Three ranges, far to near; each is lighter the further away (atmospheric depth)
	const sf::Vector2f ScreenSize = TheGame.GetSize();
	const float Peaks[3][9] = {
		{ 330, 210, 300, 170, 280, 200, 320, 230, 300 },
		{ 430, 330, 400, 300, 380, 320, 420, 350, 410 },
		{ 520, 450, 500, 430, 490, 445, 515, 460, 500 } };
	const sf::Color Colors[3] = { sf::Color(196, 214, 236), sf::Color(158, 184, 218), sf::Color(120, 148, 192) };

	for (int Layer = 0; Layer < 3; Layer++)
	{
		sf::VertexArray Range(sf::PrimitiveType::TriangleStrip);
		for (int I = 0; I < 9; I++)
		{
			float X = ScreenSize.x * I / 8.f;
			Range.append(sf::Vertex{ { X, Peaks[Layer][I] }, Colors[Layer] });
			Range.append(sf::Vertex{ { X, ScreenSize.y }, Colors[Layer] });
		}
		Target.draw(Range);

		// Snow caps on the far range only (small white triangles on each peak)
		if (Layer != 0) continue;
		for (int I = 1; I < 8; I += 2)
		{
			float X = ScreenSize.x * I / 8.f, Y = Peaks[0][I];
			sf::ConvexShape Cap(3);
			Cap.setPoint(0, { X, Y });
			Cap.setPoint(1, { X - 34.f, Y + 30.f });
			Cap.setPoint(2, { X + 34.f, Y + 30.f });
			Cap.setFillColor(sf::Color(248, 250, 252));
			Target.draw(Cap);
		}
	}
}


void GameScreen::DrawGroundAndProps(sf::RenderTarget& Target) const
{
	const sf::Vector2f ScreenSize = TheGame.GetSize();
	const int Columns = (int)ScreenSize.x / TILE;
	const float GroundTop = ScreenSize.y - GROUND_ROWS * TILE;

	if (!TheGame.GetTileAtlas())   // no art yet: simple snowy ground so the screen still looks finished
	{
		sf::RectangleShape Rock({ ScreenSize.x, GROUND_ROWS * (float)TILE });
		Rock.setPosition({ 0.f, GroundTop });
		Rock.setFillColor(UiStyle::Slate);
		Target.draw(Rock);
		sf::RectangleShape Snow({ ScreenSize.x, 18.f });
		Snow.setPosition({ 0.f, GroundTop });
		Snow.setFillColor(UiStyle::Snow);
		Target.draw(Snow);
		return;
	}

	for (int Column = 0; Column < Columns; Column++)
	{
		int TopTile = Column == 0 ? SNOW_LEFT : Column == Columns - 1 ? SNOW_RIGHT : (Column % 2 ? SNOW_A : SNOW_B);
		DrawTile(Target, TopTile, { (float)Column * TILE, GroundTop });
		for (int Row = 1; Row < GROUND_ROWS; Row++)
			DrawTile(Target, ROCK_FILL, { (float)Column * TILE, GroundTop + Row * TILE });
	}

	for (const PropPlacement& Prop : PROPS)
		DrawTile(Target, Prop.TileId, { (float)Prop.Column * TILE, GroundTop - TILE });
}


void GameScreen::DrawTile(sf::RenderTarget& Target, int TileId, sf::Vector2f Position) const
{
	sf::Sprite Tile(*TheGame.GetTileAtlas(), sf::IntRect({ (TileId % ATLAS_COLUMNS) * TILE, (TileId / ATLAS_COLUMNS) * TILE }, { TILE, TILE }));
	Tile.setPosition(Position);
	Target.draw(Tile);
}
