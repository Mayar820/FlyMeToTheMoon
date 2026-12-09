#include "GameScreen.h"
#include "TitleScreen.h"
#include "../Core/Game.h"
#include "../UI/UiStyle.h"

GameScreen::GameScreen(Game& InGame)
	: Screen(InGame), TheHud(InGame.GetUiFont(), InGame.GetTileAtlas(), InGame.GetSize())
{
	TheHud.ShowHint("FIND THE 3 LOST SHIP PARTS", 4.f);
}


void GameScreen::HandleEvent(const sf::Event& Event)
{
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
	TheHud.Update(TheGame.GetState(), DeltaSeconds);
}


void GameScreen::Draw(sf::RenderTarget& Target)
{
	DrawWorld(Target);
	TheHud.Draw(Target, TheGame.GetState());   // HUD always last, on top of the world
}


void GameScreen::DrawWorld(sf::RenderTarget& Target) const
{
	const sf::Vector2f ScreenSize = TheGame.GetSize();
	Target.draw(UiStyle::MakeVerticalGradient(ScreenSize, UiStyle::Sky, UiStyle::Frost));

	sf::RectangleShape Ground({ ScreenSize.x, 128.f });
	Ground.setPosition({ 0.f, ScreenSize.y - 128.f });
	Ground.setFillColor(UiStyle::Slate);
	Target.draw(Ground);

	sf::Text Placeholder = UiStyle::MakeCenteredText(TheGame.GetUiFont(), "GAMEPLAY GOES HERE  (GameScreen.cpp)",
		UiStyle::BODY_SIZE, { ScreenSize.x / 2.f, ScreenSize.y / 2.f }, UiStyle::Slate);
	Target.draw(Placeholder);

	sf::Text DebugKeys = UiStyle::MakeCenteredText(TheGame.GetUiFont(), "DEBUG:  1 / 2 / 3  TOGGLE PARTS     H  HINT     ESC  TITLE",
		UiStyle::SMALL_SIZE, { ScreenSize.x / 2.f, ScreenSize.y / 2.f + 44.f }, UiStyle::Slate);
	Target.draw(DebugKeys);
}
