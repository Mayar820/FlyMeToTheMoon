#include "ControlsPanel.h"
#include "UiStyle.h"
#include "../Core/Game.h"
#include <algorithm>
#include <cmath>
#include <string>

// Three cards, one for each thing the prince can do. The picture on a card acts it out.
// Key labels must match Core/Controls.h.
struct ControlCard
{
	const char* title;
	const char* keys[2];   // nullptr = unused
	const char* note;
};

static const ControlCard CARDS[3] = {
	{ "RUN",         { "<", ">" },           "the left and right arrow keys" },
	{ "JUMP",        { "SPACE", nullptr },   "over gaps, rocks and spikes" },
	{ "PUSH, PULL",  { "E", nullptr },       "walk into a rock to push it.\nhold E and walk away to pull" },
};

static const Vector2f CARD_SIZE = { 330, 400 };
static const float CARD_GAP = 26;
static const float KEY_HEIGHT = 50;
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

	// "<" and ">" are the arrow keys: draw a real arrow instead of a letter
	const string name = label;
	if (name == "<" || name == ">")
	{
		const float dir = (name == "<") ? -1.f : 1.f;
		const Vector2f c = topLeft + Vector2f(width, KEY_HEIGHT) / 2.f;
		ConvexShape head(3);                               // the triangle
		head.setPoint(0, c + Vector2f(dir * 13, 0));       // tip
		head.setPoint(1, c + Vector2f(dir * 1, -11));
		head.setPoint(2, c + Vector2f(dir * 1, 11));
		head.setFillColor(Faded(NAVY, alpha));
		target.draw(head);
		RectangleShape stem({ 14, 10 });                   // the line behind it
		stem.setPosition({ dir > 0 ? c.x - 12 : c.x - 2, c.y - 5 });
		stem.setFillColor(Faded(NAVY, alpha));
		target.draw(stem);
		return;
	}
	target.draw(MakeCenteredText(font, label, SMALL_SIZE + 2, topLeft + Vector2f(width, KEY_HEIGHT) / 2.f, Faded(NAVY, alpha)));
}

// ---- the little stage on each card ----
struct StageArt
{
	Texture idle, run1, run2, jump, push, pull, ground, rock, ice;
	bool ok = false, tried = false;
};
static StageArt stage;

static void LoadStageArt()
{
	if (stage.tried) return;
	stage.tried = true;
	const string P = "assets/player/", E = "assets/environment/";
	stage.ok = stage.idle.loadFromFile(P + "idle/idle_01.png") && stage.run1.loadFromFile(P + "run/run_01.png")
		&& stage.run2.loadFromFile(P + "run/run_02.png") && stage.jump.loadFromFile(P + "jump/jump_01.png")
		&& stage.push.loadFromFile(P + "interaction/interact_01.png") && stage.pull.loadFromFile(P + "interaction/interact_02.png")
		&& stage.ground.loadFromFile(E + "ground_strip.png") && stage.rock.loadFromFile(E + "rock_small.png")
		&& stage.ice.loadFromFile(E + "ice_chunk.png");
	for (Texture* t : { &stage.idle, &stage.run1, &stage.run2, &stage.jump, &stage.push, &stage.pull, &stage.ground, &stage.rock, &stage.ice })
	{
		t->setSmooth(true);
		(void)t->generateMipmap();
	}
}

static void DrawStagePicture(RenderTarget& target, const Texture& art, Vector2f feet, float height, float emptyBelow, bool flip, float alpha)
{
	Sprite s(art);
	Vector2u t = art.getSize();
	float k = height / (t.y - emptyBelow);
	s.setOrigin({ t.x / 2.f, t.y - emptyBelow });
	s.setScale({ flip ? -k : k, k });
	s.setPosition(feet);
	s.setColor(Color(255, 255, 255, (uint8_t)(255 * alpha)));
	target.draw(s);
}

static void DrawStage(RenderTarget& target, int card, Vector2f at, Vector2f size, float time, float alpha)
{
	VertexArray sky = MakeVerticalGradient(size, Faded(Color(74, 134, 186), alpha), Faded(Color(190, 224, 244), alpha));
	RenderStates here;
	here.transform.translate(at);
	target.draw(sky, here);
	if (!stage.ok) return;

	float floorY = at.y + size.y - 42, mid = at.x + size.x / 2;
	const float H = 88;
	Sprite ground(stage.ground, IntRect({ 60, 4 }, { (int)size.x, 60 }));
	ground.setPosition({ at.x, floorY - 18 });
	ground.setColor(Color(255, 255, 255, (uint8_t)(255 * alpha)));

	if (card == 0)   // runs right, then back
	{
		float u = fmod(time / 3.2f, 1.f);
		bool back = u > 0.5f;
		float x = mid + (back ? 1 - (u - 0.5f) * 4 : u * 4 - 1) * (size.x / 2 - 60);
		const Texture& frame = fmod(time, 0.3f) < 0.15f ? stage.run1 : stage.run2;
		DrawStagePicture(target, frame, { x, floorY }, H, 47, back, alpha);
	}
	if (card == 1)   // jumps over a rock
	{
		float u = fmod(time / 1.9f, 1.f);
		float j = clamp((u - 0.28f) / 0.44f, 0.f, 1.f);
		DrawStagePicture(target, stage.rock, { mid, floorY + 4 }, 38, 0, false, alpha);
		float x = mid + (u - 0.5f) * (size.x - 90);
		bool air = j > 0 && j < 1;
		const Texture& frame = air ? stage.jump : fmod(time, 0.3f) < 0.15f ? stage.run1 : stage.run2;
		DrawStagePicture(target, frame, { x, floorY - sin(j * 3.14159f) * 62 }, H, 47, false, alpha * min(1.f, min(u, 1 - u) * 12));
	}
	if (card == 2)   // pushes a rock to the right, then pulls the ice to the left
	{
		float u = fmod(time / 5.2f, 1.f);
		bool pull = u > 0.5f;
		float v = (pull ? u - 0.5f : u) * 2, move = clamp((v - 0.15f) / 0.7f, 0.f, 1.f);
		float x = pull ? mid + 30 - move * 74 : mid - 60 + move * 74;
		float fade = alpha * min(1.f, min(v, 1 - v) * 9);
		DrawStagePicture(target, pull ? stage.ice : stage.rock, { x + (pull ? 58.f : 78.f), floorY + 4 }, pull ? 62.f : 48.f, 0, false, fade);
		DrawStagePicture(target, pull ? stage.pull : stage.push, { x, floorY }, H, 47, false, fade);
	}
	target.draw(ground);
}

void DrawControlsPanel(RenderTarget& target, const ControlsPanel& panel, const Font& uiFont, const Font& titleFont)
{
	if (!panel.visible)
		return;
	LoadStageArt();

	float shown = clamp(panel.time / OPEN_TIME, 0.f, 1.f) * (1 - panel.closeAmount);
	RectangleShape dim({ (float)WIDTH, (float)HEIGHT });
	dim.setFillColor(Color(8, 12, 32, (uint8_t)(185 * shown)));
	target.draw(dim);

	Text title = MakeCenteredText(titleFont, "HOW TO GET HOME", HEADING_SIZE + 10, { WIDTH / 2.f, 78 }, Faded(SNOW, shown));
	title.setOutlineThickness(4);
	title.setOutlineColor(Faded(Color(24, 58, 104), shown));
	target.draw(title);

	float left = (WIDTH - CARD_SIZE.x * 3 - CARD_GAP * 2) / 2;
	for (int i = 0; i < 3; i++)
	{
		// The cards are dealt one after the other
		float in = EaseOutBack((panel.time - i * 0.1f) / OPEN_TIME);
		float alpha = clamp((panel.time - i * 0.1f) / OPEN_TIME, 0.f, 1.f) * (1 - panel.closeAmount);
		Vector2f at = { left + i * (CARD_SIZE.x + CARD_GAP), 136 + (1 - in) * 60 + panel.closeAmount * 40 };
		float middle = at.x + CARD_SIZE.x / 2;

		ConvexShape shadow = MakeRoundedRect(at + Vector2f(0, 8), CARD_SIZE, 24, 10);
		shadow.setFillColor(Color(0, 0, 0, (uint8_t)(90 * alpha)));
		target.draw(shadow);
		ConvexShape card = MakeRoundedRect(at, CARD_SIZE, 24, 10);
		card.setFillColor(Faded(Color(30, 42, 74), alpha));
		card.setOutlineThickness(3);
		card.setOutlineColor(Faded(SKY, alpha));
		target.draw(card);

		DrawStage(target, i, at + Vector2f(14, 14), { CARD_SIZE.x - 28, 168 }, panel.time, alpha);

		target.draw(MakeCenteredText(titleFont, CARDS[i].title, 30, { middle, at.y + 214 }, Faded(AMBER, alpha)));

		float width = 0;
		for (int k = 0; k < 2 && CARDS[i].keys[k]; k++) width += KeyWidth(uiFont, CARDS[i].keys[k]) + (k > 0 ? 12 : 0);
		float x = middle - width / 2;
		for (int k = 0; k < 2 && CARDS[i].keys[k]; k++)
		{
			float press = max(0.f, sin(panel.time * 4 + k * 3.14159f)) * 3;
			DrawKey(target, uiFont, CARDS[i].keys[k], { x, at.y + 248 + press }, alpha);
			x += KeyWidth(uiFont, CARDS[i].keys[k]) + 12;
		}

		string note = CARDS[i].note;   // one or two centered rows
		size_t split = note.find('\n');
		target.draw(MakeCenteredText(uiFont, note.substr(0, split), 18, { middle, at.y + 336 }, Faded(FROST, alpha)));
		if (split != string::npos)
			target.draw(MakeCenteredText(uiFont, note.substr(split + 1), 18, { middle, at.y + 362 }, Faded(FROST, alpha)));
	}

	target.draw(MakeCenteredText(uiFont, "One touch of ice sends you back to the last lantern.   ESC  opens the menu.", 20, { WIDTH / 2.f, 582 }, Faded(FROST, shown)));
	float pulse = 0.65f + 0.35f * sin(panel.time * 3);
	target.draw(MakeCenteredText(uiFont, "PRESS ANY KEY TO BEGIN", BODY_SIZE, { WIDTH / 2.f, 642 }, Faded(AMBER, shown * pulse)));
}
