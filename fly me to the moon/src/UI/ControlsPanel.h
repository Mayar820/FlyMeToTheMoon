// "How to play" panel shown when the player first presses Start: drawn keycaps next to each action.
// The labels in ControlsPanel.cpp (ROWS table) must match the real bindings in Core/Controls.h.

#pragma once

#include <SFML/Graphics.hpp>

namespace FlyMoon
{

/**
 * Owned by GameScreen. While IsVisible(), the game should ignore gameplay input;
 * any key or click starts the closing fade (Dismiss), and the panel hides itself when the fade ends.
 */
class ControlsPanel
{
public:
	ControlsPanel(const sf::Font& InUiFont, const sf::Font& InTitleFont, sf::Vector2f InScreenSize);

	void Show() { bVisible = true; bClosing = false; Time = 0.f; }
	void Dismiss() { if (bVisible) bClosing = true; }
	bool IsVisible() const { return bVisible; }

	void Update(float DeltaSeconds);
	void Draw(sf::RenderTarget& Target) const;

private:
	/** One drawn key. Width grows for long labels like SPACE. Returns the key's width. */
	float DrawKeycap(sf::RenderTarget& Target, const char* Label, sf::Vector2f TopLeft, float Alpha) const;

	const sf::Font& UiFont;
	const sf::Font& TitleFont;
	sf::Vector2f ScreenSize;

	bool bVisible = false;
	bool bClosing = false;
	float Time = 0.f;          // time since Show(), drives the open animation and the pulsing prompt
	float CloseAmount = 0.f;   // 0 -> 1 while closing
};

}   // namespace FlyMoon
