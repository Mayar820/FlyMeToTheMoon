#pragma once

#include <SFML/Graphics.hpp>
#include <string>

using namespace std;
using namespace sf;

// A menu button: rounded slate panel with white text; when selected it turns amber and grows a little.
// The menu decides which button is selected and what pressing it does.

struct MenuButton
{
	string label;
	Vector2f center;
	Vector2f size;
	bool selected = false;
	float highlight = 0;   // 0 = idle, 1 = fully selected (eased, so the grow is smooth)
};

MenuButton CreateMenuButton(const string& label, Vector2f center, Vector2f size);
bool IsInsideButton(const MenuButton& button, Vector2f point);
void UpdateMenuButton(MenuButton& button, float deltaTime);
void DrawMenuButton(RenderTarget& target, const MenuButton& button, const Font& font);
