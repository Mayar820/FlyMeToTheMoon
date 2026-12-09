// A clickable menu button that also works with the keyboard (selected = highlighted).

#pragma once

#include <SFML/Graphics.hpp>
#include <string>

namespace FlyMoon
{

/**
 * Looks: rounded slate panel with white text; when selected it turns amber and grows a little.
 * The owner (a menu) decides which button is selected and what pressing it does.
 */
class MenuButton
{
public:
	MenuButton(const sf::Font& Font, const std::string& Label, sf::Vector2f Center, sf::Vector2f Size);

	void SetSelected(bool bInSelected) { bSelected = bInSelected; }
	bool IsSelected() const { return bSelected; }
	bool Contains(sf::Vector2f Point) const;

	void Update(float DeltaSeconds);
	void Draw(sf::RenderTarget& Target) const;

private:
	const sf::Font& Font;
	std::string Label;
	sf::Vector2f Center;
	sf::Vector2f Size;
	bool bSelected = false;
	float HighlightAmount = 0.f;   // 0 = idle, 1 = fully selected (eased for a smooth grow)
};

}   // namespace FlyMoon
