#include "MenuButton.h"
#include "UiStyle.h"
#include <algorithm>

MenuButton CreateMenuButton(const string& label, Vector2f center, Vector2f size)
{
	MenuButton button;
	button.label = label;
	button.center = center;
	button.size = size;
	return button;
}

bool IsInsideButton(const MenuButton& button, Vector2f point)
{
	FloatRect area(button.center - button.size / 2.f, button.size);
	return area.contains(point);
}

void UpdateMenuButton(MenuButton& button, float deltaTime)
{
	const float EASE_SPEED = 10;
	float goal = button.selected ? 1.f : 0.f;
	button.highlight += (goal - button.highlight) * min(1.f, EASE_SPEED * deltaTime);
}

static Color Mix(Color a, Color b, float t)
{
	return Color((uint8_t)(a.r + (b.r - a.r) * t), (uint8_t)(a.g + (b.g - a.g) * t),
		(uint8_t)(a.b + (b.b - a.b) * t), (uint8_t)(a.a + (b.a - a.a) * t));
}

void DrawMenuButton(RenderTarget& target, const MenuButton& button, const Font& font)
{
	float scale = 1 + 0.08f * button.highlight;
	Vector2f drawSize = button.size * scale;
	Vector2f topLeft = button.center - drawSize / 2.f;

	// Shadow, then panel
	ConvexShape shadow = MakeRoundedRect(topLeft + Vector2f(0, 6), drawSize, 18);
	shadow.setFillColor(Color(0, 0, 0, 90));
	target.draw(shadow);

	ConvexShape panel = MakeRoundedRect(topLeft, drawSize, 18);
	panel.setFillColor(Mix(SLATE, AMBER, button.highlight));
	panel.setOutlineThickness(3);
	panel.setOutlineColor(Mix(SKY, SNOW, button.highlight));
	target.draw(panel);

	Text text = MakeCenteredText(font, button.label, BUTTON_SIZE, button.center, SNOW);
	text.setScale({ scale, scale });
	text.setOutlineThickness(2);
	text.setOutlineColor(Color(0, 0, 0, 80));
	target.draw(text);
}
