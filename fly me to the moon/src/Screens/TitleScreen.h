// Start screen: game title, animated winter backdrop and the main menu (Start / Credits / Quit).

#pragma once

#include "../Core/Screen.h"
#include "../UI/MenuButton.h"
#include "../UI/SnowBackdrop.h"
#include <vector>

namespace FlyMoon
{

/**
 * Controls: Up/Down or W/S to choose, Enter/Space to press, mouse hover + click also work.
 * Menu items are listed in EMenuItem; their order is the order on screen.
 */
class TitleScreen : public Screen
{
public:
	explicit TitleScreen(Game& InGame);

	void HandleEvent(const sf::Event& Event) override;
	void Update(float DeltaSeconds) override;
	void Draw(sf::RenderTarget& Target) override;

private:
	enum class EMenuItem { Start = 0, Credits = 1, Quit = 2 };

	void Select(int Index);
	void Press(EMenuItem Item);
	void DrawTitle(sf::RenderTarget& Target) const;

	SnowBackdrop Backdrop;
	std::vector<MenuButton> Buttons;   // index matches EMenuItem
	int SelectedIndex = 0;
	float Time = 0.f;              // drives the title's gentle bobbing
};

}   // namespace FlyMoon
