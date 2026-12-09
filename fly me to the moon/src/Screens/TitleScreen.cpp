#include "TitleScreen.h"
#include "CreditsScreen.h"
#include "GameScreen.h"
#include "../Core/Game.h"
#include "../UI/UiStyle.h"
#include <cmath>

TitleScreen::TitleScreen(Game& InGame)
	: Screen(InGame), Backdrop(InGame.GetSize())
{
	const sf::Vector2f ScreenSize = TheGame.GetSize();
	const sf::Vector2f BUTTON_SIZE = { 320.f, 66.f };
	const float FIRST_BUTTON_Y = 390.f;
	const float BUTTON_SPACING = 88.f;

	const char* Labels[] = { "START", "CREDITS", "QUIT" };
	for (int I = 0; I < 3; I++)
		Buttons.emplace_back(TheGame.GetUiFont(), Labels[I], sf::Vector2f(ScreenSize.x / 2.f, FIRST_BUTTON_Y + I * BUTTON_SPACING), BUTTON_SIZE);

	Select(0);
}


void TitleScreen::Select(int Index)
{
	SelectedIndex = (Index + (int)Buttons.size()) % (int)Buttons.size();   // wraps around both ways
	for (int I = 0; I < (int)Buttons.size(); I++)
		Buttons[I].SetSelected(I == SelectedIndex);
}


void TitleScreen::Press(EMenuItem Item)
{
	switch (Item)
	{
	case EMenuItem::Start:
		TheGame.GetState().Reset();
		TheGame.ChangeScreen(std::make_unique<GameScreen>(TheGame));
		break;
	case EMenuItem::Credits:
		TheGame.ChangeScreen(std::make_unique<CreditsScreen>(TheGame));
		break;
	case EMenuItem::Quit:
		TheGame.Quit();
		break;
	}
}


void TitleScreen::HandleEvent(const sf::Event& Event)
{
	if (const auto* Key = Event.getIf<sf::Event::KeyPressed>())
	{
		using K = sf::Keyboard::Key;
		if (Key->code == K::Up || Key->code == K::W)          Select(SelectedIndex - 1);
		else if (Key->code == K::Down || Key->code == K::S)   Select(SelectedIndex + 1);
		else if (Key->code == K::Enter || Key->code == K::Space) Press((EMenuItem)SelectedIndex);
		else if (Key->code == K::Escape)                      Press(EMenuItem::Quit);
	}
	else if (const auto* Move = Event.getIf<sf::Event::MouseMoved>())
	{
		sf::Vector2f Mouse((float)Move->position.x, (float)Move->position.y);
		for (int I = 0; I < (int)Buttons.size(); I++)
			if (Buttons[I].Contains(Mouse) && I != SelectedIndex) Select(I);
	}
	else if (const auto* Click = Event.getIf<sf::Event::MouseButtonPressed>())
	{
		sf::Vector2f Mouse((float)Click->position.x, (float)Click->position.y);
		for (int I = 0; I < (int)Buttons.size(); I++)
			if (Click->button == sf::Mouse::Button::Left && Buttons[I].Contains(Mouse)) Press((EMenuItem)I);
	}
}


void TitleScreen::Update(float DeltaSeconds)
{
	Time += DeltaSeconds;
	Backdrop.Update(DeltaSeconds);
	for (Button& Each : Buttons)
		Each.Update(DeltaSeconds);
}


void TitleScreen::Draw(sf::RenderTarget& Target)
{
	Backdrop.Draw(Target);
	DrawTitle(Target);
	for (const Button& Each : Buttons)
		Each.Draw(Target);

	const sf::Vector2f ScreenSize = TheGame.GetSize();
	sf::Text Hint = UiStyle::MakeCenteredText(TheGame.GetUiFont(), "ARROWS / MOUSE TO CHOOSE   -   ENTER TO SELECT",
		UiStyle::SMALL_SIZE, { ScreenSize.x / 2.f, ScreenSize.y - 40.f }, UiStyle::Slate);
	Target.draw(Hint);
}


void TitleScreen::DrawTitle(sf::RenderTarget& Target) const
{
	const sf::Vector2f ScreenSize = TheGame.GetSize();
	float Bob = std::sin(Time * 1.5f) * 6.f;   // the title floats gently, like it's flying to the moon

	// Moon behind the title
	sf::CircleShape Moon(70.f);
	Moon.setOrigin({ 70.f, 70.f });
	Moon.setPosition({ ScreenSize.x / 2.f + 330.f, 120.f + Bob * 0.5f });
	Moon.setFillColor(sf::Color(250, 236, 200));
	Moon.setOutlineThickness(14.f);
	Moon.setOutlineColor(sf::Color(250, 236, 200, 45));
	Target.draw(Moon);

	sf::Text Title = UiStyle::MakeCenteredText(TheGame.GetUiFont(), "FLY ME TO THE MOON", UiStyle::TITLE_SIZE,
		{ ScreenSize.x / 2.f, 190.f + Bob }, UiStyle::Snow);
	Title.setOutlineThickness(6.f);
	Title.setOutlineColor(UiStyle::Navy);
	Target.draw(Title);

	sf::Text Subtitle = UiStyle::MakeCenteredText(TheGame.GetUiFont(), "TINY WORLD,  BIG PROBLEMS", UiStyle::BODY_SIZE,
		{ ScreenSize.x / 2.f, 270.f + Bob }, UiStyle::Amber);
	Subtitle.setOutlineThickness(3.f);
	Subtitle.setOutlineColor(UiStyle::Navy);
	Target.draw(Subtitle);
}
