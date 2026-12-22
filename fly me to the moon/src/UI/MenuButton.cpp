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
	static Texture plaque;
	static int state = 0;   // 0 = not tried, 1 = loaded, 2 = missing
	if (state == 0)
	{
		state = plaque.loadFromFile("assets/ui/menu_plaque.png") ? 1 : 2;
		plaque.setSmooth(true);
		(void)plaque.generateMipmap();
	}

	float scale = 1 + 0.07f * button.highlight;
	Vector2f drawSize = button.size * scale;
	Vector2f topLeft = button.center - drawSize / 2.f;

	if (state == 1)
	{
		// The chosen one glows warm behind the ice
		for (int i = 0; i < 5; i++)
		{
			float grow = 5.f + i * 5;
			ConvexShape glow = MakeRoundedRect(topLeft - Vector2f(grow, grow), drawSize + Vector2f(grow, grow) * 2.f, 24 + grow, 8);
			glow.setFillColor(Color(255, 176, 84, (uint8_t)(34 * button.highlight)));
			target.draw(glow);
		}
		Sprite ice(plaque);
		Vector2u t = plaque.getSize();
		ice.setScale({ drawSize.x / t.x, drawSize.y / t.y });
		ice.setPosition(topLeft);
		ice.setColor(Mix(Color(176, 194, 226), Color::White, button.highlight));
		target.draw(ice);
	}
	else
	{
		ConvexShape panel = MakeRoundedRect(topLeft, drawSize, 18);
		panel.setFillColor(Mix(SLATE, BLUE, button.highlight));
		panel.setOutlineThickness(3);
		panel.setOutlineColor(Mix(SKY, SNOW, button.highlight));
		target.draw(panel);
	}

	Text text = MakeCenteredText(font, button.label, BUTTON_SIZE - 4, button.center + Vector2f(0, 9), SNOW);
	text.setScale({ scale, scale });
	text.setOutlineThickness(3);
	text.setOutlineColor(Mix(Color(24, 58, 104), Color(150, 78, 20), button.highlight));
	target.draw(text);
}
