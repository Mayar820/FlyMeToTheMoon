#include "Hud.h"
#include "UiStyle.h"
#include "../Core/Game.h"
#include <algorithm>
#include <cmath>

// Layout (pixels at 1280x720) and timings
static const float HUD_OPACITY = 0.78f;        // whole HUD; the level stays visible through it
static const float MARGIN = 18;                // distance from the screen edges
static const float SLOT_SIZE = 52;
static const float SLOT_GAP = 8;
static const float STRIP_PAD = 7;              // dark strip around the three slots
static const float POP_DURATION = 0.6f;
static const float HINT_FADE = 0.4f;
static const float LEVEL_TITLE_HOLD = 3.5f;    // the level title stays this long, then fades
static const float LEVEL_TITLE_FADE = 0.8f;

// Atlas cells (8 columns x 64 px) for each part: power crystal 25, gear 24, tail fin 26
static const int TILE = 64;
static const int ATLAS_COLUMNS = 8;
static const int PART_TILE_IDS[3] = { 25, 24, 26 };


void ResetHud(Hud& hud)
{
	if (!hud.layerReady)
		hud.layerReady = hud.layer.resize({ WIDTH, HEIGHT });

	for (int i = 0; i < 3; i++)
	{
		hud.previouslyCollected[i] = false;
		hud.popTimers[i] = 0;
	}
	hud.shownLevelName = "";
	hud.levelNameTime = 0;
	hud.hintMessage = "";
	hud.hintTimeLeft = 0;
}

void ShowHint(Hud& hud, const string& message, float seconds)
{
	hud.hintMessage = message;
	hud.hintTimeLeft = seconds;
}

void UpdateHud(Hud& hud, float deltaTime)
{
	for (int i = 0; i < 3; i++)
	{
		bool collected = game.collectedParts[i];
		if (collected && !hud.previouslyCollected[i])
			hud.popTimers[i] = POP_DURATION;   // just picked up: start the pop
		hud.previouslyCollected[i] = collected;
		hud.popTimers[i] = max(0.f, hud.popTimers[i] - deltaTime);
	}

	if (game.levelName != hud.shownLevelName)   // new level: show its title again
	{
		hud.shownLevelName = game.levelName;
		hud.levelNameTime = 0;
	}
	hud.levelNameTime += deltaTime;
	hud.hintTimeLeft = max(0.f, hud.hintTimeLeft - deltaTime);
}


// ==========================================
// DRAWING
// ==========================================

static void DrawPartIcon(RenderTarget& target, int part, Vector2f center, float size, bool collected)
{
	// Parts not found yet are a faint silhouette, so the player knows what to look for
	Color tint = collected ? Color::White : Color(140, 160, 190, 70);

	if (game.hasPartIcon[part])   // the artists' part art, fitted inside the slot
	{
		Sprite icon(game.partIcons[part]);
		Vector2u t = game.partIcons[part].getSize();
		float k = size / (float)max(t.x, t.y);
		icon.setOrigin({ t.x / 2.f, t.y / 2.f });
		icon.setScale({ k, k });
		icon.setPosition(center);
		icon.setColor(tint);
		target.draw(icon);
		return;
	}

	if (game.hasTileAtlas)
	{
		int id = PART_TILE_IDS[part];
		Sprite icon(game.tileAtlas, IntRect({ (id % ATLAS_COLUMNS) * TILE, (id / ATLAS_COLUMNS) * TILE }, { TILE, TILE }));
		icon.setOrigin({ TILE / 2.f, TILE / 2.f });
		icon.setScale({ size / TILE, size / TILE });
		icon.setPosition(center);
		icon.setColor(tint);
		target.draw(icon);
		return;
	}

	// No atlas: crystal = diamond, gear = circle, fin = triangle
	Color fill = tint;
	if (collected) fill = (part == PART_FIN) ? RED : (part == PART_GEAR) ? AMBER : SKY;
	int corners = (part == PART_CRYSTAL) ? 4 : (part == PART_FIN) ? 3 : 24;
	CircleShape shape(size * 0.35f, corners);
	shape.setOrigin({ shape.getRadius(), shape.getRadius() });
	shape.setPosition(center);
	shape.setFillColor(fill);
	target.draw(shape);
}

static void DrawPartSlots(RenderTarget& target, const Hud& hud)
{
	Vector2f stripPos = { MARGIN, MARGIN };
	Vector2f stripSize = { SLOT_SIZE * 3 + SLOT_GAP * 2 + STRIP_PAD * 2, SLOT_SIZE + STRIP_PAD * 2 };
	ConvexShape strip = MakeRoundedRect(stripPos, stripSize, 14);
	strip.setFillColor(Color(32, 37, 53, 190));
	target.draw(strip);

	for (int i = 0; i < 3; i++)
	{
		bool collected = game.collectedParts[i];
		Vector2f center = stripPos + Vector2f(STRIP_PAD + i * (SLOT_SIZE + SLOT_GAP) + SLOT_SIZE / 2, STRIP_PAD + SLOT_SIZE / 2);

		// Pop: quick grow then settle back
		float popProgress = hud.popTimers[i] / POP_DURATION;   // 1 -> 0
		float scale = 1 + 0.3f * sin(popProgress * 3.14159f);

		if (hud.popTimers[i] > 0)   // glow ring while popping
		{
			CircleShape glow(SLOT_SIZE * 0.72f * scale);
			glow.setOrigin({ glow.getRadius(), glow.getRadius() });
			glow.setPosition(center);
			glow.setFillColor(Color(242, 160, 61, (uint8_t)(140 * popProgress)));
			target.draw(glow);
		}

		Vector2f size = { SLOT_SIZE * scale, SLOT_SIZE * scale };
		ConvexShape slot = MakeRoundedRect(center - size / 2.f, size, 11);
		slot.setFillColor(collected ? Color(67, 89, 125, 235) : Color(22, 26, 40, 200));
		slot.setOutlineThickness(2);
		slot.setOutlineColor(collected ? AMBER : SLATE);
		target.draw(slot);

		DrawPartIcon(target, i, center, SLOT_SIZE * 0.8f * scale, collected);
	}
}

static void DrawLevelName(RenderTarget& target, const Hud& hud)
{
	// Appears when a level starts, stays a moment, then fades out
	float alpha = 1 - clamp((hud.levelNameTime - LEVEL_TITLE_HOLD) / LEVEL_TITLE_FADE, 0.f, 1.f);
	alpha *= clamp(hud.levelNameTime / 0.35f, 0.f, 1.f);   // quick fade-in
	if (alpha <= 0)
		return;

	Text name(game.uiFont, game.levelName, SMALL_SIZE);
	FloatRect bounds = name.getLocalBounds();
	Vector2f panelSize = { bounds.size.x + 32, 40 };
	Vector2f panelPos = { WIDTH - panelSize.x - MARGIN, MARGIN };

	ConvexShape panel = MakeRoundedRect(panelPos, panelSize, 14);
	panel.setFillColor(Color(32, 37, 53, (uint8_t)(190 * alpha)));
	target.draw(panel);

	name.setOrigin(bounds.position + bounds.size / 2.f);
	name.setPosition(panelPos + panelSize / 2.f);
	name.setFillColor(Faded(FROST, alpha));
	target.draw(name);
}

static void DrawHint(RenderTarget& target, const Hud& hud)
{
	if (hud.hintTimeLeft <= 0)
		return;

	float alpha = min(1.f, hud.hintTimeLeft / HINT_FADE);   // fades out at the end

	Text text(game.uiFont, hud.hintMessage, SMALL_SIZE + 2);
	FloatRect bounds = text.getLocalBounds();
	Vector2f panelSize = { bounds.size.x + 44, 46 };
	Vector2f panelPos = { (WIDTH - panelSize.x) / 2, MARGIN };   // top center: the level's ground is at the bottom

	ConvexShape panel = MakeRoundedRect(panelPos, panelSize, 16);
	panel.setFillColor(Color(32, 37, 53, (uint8_t)(210 * alpha)));
	panel.setOutlineThickness(2);
	panel.setOutlineColor(Faded(AMBER, alpha));
	target.draw(panel);

	text.setOrigin(bounds.position + bounds.size / 2.f);
	text.setPosition(panelPos + panelSize / 2.f);
	text.setFillColor(Faded(SNOW, alpha));
	target.draw(text);
}

void DrawHud(RenderTarget& target, Hud& hud)
{
	// Draw everything solid into the layer, then show the layer once at HUD_OPACITY
	// (fading each piece on its own would make overlapping pieces look patchy)
	hud.layer.clear(Color::Transparent);
	DrawPartSlots(hud.layer, hud);
	DrawLevelName(hud.layer, hud);
	DrawHint(hud.layer, hud);
	hud.layer.display();

	// The layer's colors are already multiplied by their alpha, so this blend mode keeps the edges clean
	uint8_t a = (uint8_t)(255 * HUD_OPACITY);
	Sprite sprite(hud.layer.getTexture());
	sprite.setColor(Color(a, a, a, a));
	target.draw(sprite, RenderStates(BlendMode(BlendMode::Factor::One, BlendMode::Factor::OneMinusSrcAlpha)));
}
