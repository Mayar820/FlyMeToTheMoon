#include "ControlsPanel.h"
#include "UiStyle.h"
#include "../Core/Game.h"
#include <algorithm>
#include <cmath>

// What the panel lists, top to bottom. Key labels must match Core/Controls.h.
struct ControlRow
{
	const char* keys[3];   // up to three keys, nullptr = unused
	const char* action;
	const char* note;      // small text under the action, can be nullptr
};

static const ControlRow ROWS[4] = {
	{ { "A", "D", nullptr },         "MOVE",        "or the arrow keys" },
	{ { "SPACE", nullptr, nullptr }, "JUMP",        nullptr },
	{ { "E", nullptr, nullptr },     "PUSH / PULL", "hold next to a block, then walk" },
	{ { "ESC", nullptr, nullptr },   "MENU",        nullptr },
};

static const Vector2f PANEL_SIZE = { 680, 480 };
static const float KEY_HEIGHT = 54;
static const float ROW_SPACING = 78;
static const float OPEN_TIME = 0.45f;
static const float CLOSE_TIME = 0.3f;


void ShowControlsPanel(ControlsPanel& panel)
{
	panel.visible = true;
	panel.closing = false;
	panel.time = 0;
	panel.closeAmount = 0;
}

void CloseControlsPanel(ControlsPanel& panel)
{
	if (panel.visible)
		panel.closing = true;
}

void UpdateControlsPanel(ControlsPanel& panel, float deltaTime)
{
	if (!panel.visible)
		return;

	panel.time += deltaTime;
	if (panel.closing)
	{
		panel.closeAmount += deltaTime / CLOSE_TIME;
		if (panel.closeAmount >= 1)
		{
			panel.visible = false;
			panel.closing = false;
			panel.closeAmount = 0;
		}
	}
}


// 0 -> 1 with a small overshoot, so the panel "lands"
static float EaseOutBack(float t)
{
	t = clamp(t, 0.f, 1.f);
	const float c = 1.4f;
	return 1 + (c + 1) * pow(t - 1, 3.f) + c * pow(t - 1, 2.f);
}

static float KeyWidth(const Font& font, const char* label)
{
	Text text(font, label, SMALL_SIZE + 2);
	return max(KEY_HEIGHT, text.getLocalBounds().size.x + 34);   // long labels like SPACE get wider keys
}

// One drawn key: darker base under a lighter face, like a real keycap
static void DrawKey(RenderTarget& target, const Font& font, const char* label, Vector2f topLeft, float alpha)
{
	float width = KeyWidth(font, label);

	ConvexShape base = MakeRoundedRect(topLeft + Vector2f(0, 5), { width, KEY_HEIGHT }, 10);
	base.setFillColor(Faded(Color(150, 166, 186), alpha));
	target.draw(base);

	ConvexShape face = MakeRoundedRect(topLeft, { width, KEY_HEIGHT }, 10);
	face.setFillColor(Faded(SNOW, alpha));
	face.setOutlineThickness(2);
	face.setOutlineColor(Faded(FROST, alpha));
	target.draw(face);

	target.draw(MakeCenteredText(font, label, SMALL_SIZE + 2, topLeft + Vector2f(width, KEY_HEIGHT) / 2.f, Faded(NAVY, alpha)));
}

void DrawControlsPanel(RenderTarget& target, const ControlsPanel& panel, const Font& uiFont, const Font& titleFont)
{
	if (!panel.visible)
		return;

	float open = EaseOutBack(panel.time / OPEN_TIME);
	float alpha = clamp(panel.time / OPEN_TIME, 0.f, 1.f) * (1 - panel.closeAmount);

	// Dim the game behind the panel
	RectangleShape dim({ (float)WIDTH, (float)HEIGHT });
	dim.setFillColor(Color(14, 18, 40, (uint8_t)(150 * alpha)));
	target.draw(dim);

	// Panel grows from 90% with a small overshoot
	float scale = 0.9f + 0.1f * open;
	Vector2f size = PANEL_SIZE * scale;
	Vector2f topLeft = (Vector2f((float)WIDTH, (float)HEIGHT) - size) / 2.f;

	ConvexShape box = MakeRoundedRect(topLeft, size, 28);
	box.setFillColor(Color(32, 37, 53, (uint8_t)(235 * alpha)));
	box.setOutlineThickness(3);
	box.setOutlineColor(Faded(AMBER, alpha));
	target.draw(box);

	float centerX = WIDTH / 2.f;
	target.draw(MakeCenteredText(titleFont, "HOW TO PLAY", HEADING_SIZE, { centerX, topLeft.y + 52 }, Faded(SNOW, alpha)));

	RectangleShape divider({ 220, 2 });
	divider.setOrigin({ 110, 1 });
	divider.setPosition({ centerX, topLeft.y + 88 });
	divider.setFillColor(Faded(AMBER, alpha));
	target.draw(divider);

	// Rows: keys end at keysRight, the action text starts at actionLeft
	float keysRight = centerX - 70;
	float actionLeft = centerX - 40;
	float rowY = topLeft.y + 120;
	for (const ControlRow& row : ROWS)
	{
		float keysWidth = 0;
		int keyCount = 0;
		for (int k = 0; k < 3 && row.keys[k]; k++)
		{
			keysWidth += KeyWidth(uiFont, row.keys[k]);
			keyCount++;
		}
		keysWidth += (keyCount - 1) * 12;

		float x = keysRight - keysWidth;
		for (int k = 0; k < keyCount; k++)
		{
			DrawKey(target, uiFont, row.keys[k], { x, rowY }, alpha);
			x += KeyWidth(uiFont, row.keys[k]) + 12;
		}

		Text action(uiFont, row.action, BODY_SIZE);
		action.setFillColor(Faded(SNOW, alpha));
		action.setPosition({ actionLeft, row.note ? rowY + 2 : rowY + 12 });
		target.draw(action);

		if (row.note)
		{
			Text note(uiFont, row.note, SMALL_SIZE - 4);
			note.setFillColor(Faded(SKY, alpha));
			note.setPosition({ actionLeft, rowY + 34 });
			target.draw(note);
		}
		rowY += ROW_SPACING;
	}

	// Pulsing prompt at the bottom
	float pulse = 0.7f + 0.3f * sin(panel.time * 3);
	target.draw(MakeCenteredText(uiFont, "PRESS ANY KEY TO BEGIN", SMALL_SIZE, { centerX, topLeft.y + size.y - 34 }, Faded(AMBER, alpha * pulse)));
}
