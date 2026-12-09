#include "MenuButton.h"
#include "UiStyle.h"
#include <algorithm>

namespace FlyMoon
{

MenuButton::MenuButton(const sf::Font& InFont, const std::string& InLabel, sf::Vector2f InCenter, sf::Vector2f InSize)
	: Font(InFont), Label(InLabel), Center(InCenter), Size(InSize)
{
}


bool MenuButton::Contains(sf::Vector2f Point) const
{
	sf::FloatRect Area(Center - Size / 2.f, Size);
	return Area.contains(Point);
}


void MenuButton::Update(float DeltaSeconds)
{
	const float EASE_SPEED = 10.f;
	float Target = bSelected ? 1.f : 0.f;
	HighlightAmount += (Target - HighlightAmount) * std::min(1.f, EASE_SPEED * DeltaSeconds);
}


static sf::Color Lerp(sf::Color A, sf::Color B, float T)
{
	return sf::Color(
		(std::uint8_t)(A.r + (B.r - A.r) * T),
		(std::uint8_t)(A.g + (B.g - A.g) * T),
		(std::uint8_t)(A.b + (B.b - A.b) * T),
		(std::uint8_t)(A.a + (B.a - A.a) * T));
}


void MenuButton::Draw(sf::RenderTarget& Target) const
{
	float Scale = 1.f + 0.08f * HighlightAmount;
	sf::Vector2f DrawSize = Size * Scale;
	sf::Vector2f TopLeft = Center - DrawSize / 2.f;

	// Shadow, then panel
	sf::ConvexShape Shadow = UiStyle::MakeRoundedRect(TopLeft + sf::Vector2f(0.f, 6.f), DrawSize, 18.f);
	Shadow.setFillColor(sf::Color(0, 0, 0, 90));
	Target.draw(Shadow);

	sf::ConvexShape Panel = UiStyle::MakeRoundedRect(TopLeft, DrawSize, 18.f);
	Panel.setFillColor(Lerp(UiStyle::Slate, UiStyle::Amber, HighlightAmount));
	Panel.setOutlineThickness(3.f);
	Panel.setOutlineColor(Lerp(UiStyle::Sky, UiStyle::Snow, HighlightAmount));
	Target.draw(Panel);

	sf::Text Text = UiStyle::MakeCenteredText(Font, Label, UiStyle::BUTTON_SIZE, Center, UiStyle::Snow);
	Text.setScale({ Scale, Scale });
	Text.setOutlineThickness(2.f);
	Text.setOutlineColor(sf::Color(0, 0, 0, 80));
	Target.draw(Text);
}

}   // namespace FlyMoon
