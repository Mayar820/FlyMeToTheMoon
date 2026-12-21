#include "TitleScreen.h"
#include "../Core/Game.h"
#include "../UI/MenuButton.h"
#include "../UI/SpaceScene.h"
#include "../UI/UiStyle.h"
#include "../../Environment.h"   // the friend
#include <cmath>

// Menu items, in the order they appear on screen
enum MenuItem { MENU_START, MENU_CREDITS, MENU_QUIT };
const int MENU_COUNT = 3;

// This screen's data ("static" = only this file can see it)
static EnvironmentTextures menuArt;   // only the friend and the soft glow are used here
static bool menuArtLoaded = false;
static MenuButton buttons[MENU_COUNT];
static int selected = 0;
static float titleTime = 0;   // drives every movement on this screen


static void Select(int index)
{
	selected = (index + MENU_COUNT) % MENU_COUNT;   // wraps around both ways
	for (int i = 0; i < MENU_COUNT; i++)
		buttons[i].selected = (i == selected);
}

static void Press(int item)
{
	if (item == MENU_START)
	{
		ResetParts();
		ChangeScreen(GAME_SCREEN);
	}
	if (item == MENU_CREDITS) ChangeScreen(CREDITS_SCREEN);
	if (item == MENU_QUIT) game.quitRequested = true;
}


void StartTitleScreen()
{
	if (!menuArtLoaded)
	{
		LoadEnvironmentTextures(menuArt);
		menuArtLoaded = true;
	}
	titleTime = 0;

	const char* labels[MENU_COUNT] = { "START", "CREDITS", "QUIT" };
	for (int i = 0; i < MENU_COUNT; i++)
		buttons[i] = CreateMenuButton(labels[i], { 258, 432.f + i * 88 }, { 330, 78 });

	Select(0);
}

void HandleTitleEvent(const Event& event)
{
	if (const auto* key = event.getIf<Event::KeyPressed>())
	{
		if (key->code == Keyboard::Key::Up || key->code == Keyboard::Key::W) Select(selected - 1);
		else if (key->code == Keyboard::Key::Down || key->code == Keyboard::Key::S) Select(selected + 1);
		else if (key->code == Keyboard::Key::Enter || key->code == Keyboard::Key::Space) Press(selected);
		else if (key->code == Keyboard::Key::Escape) Press(MENU_QUIT);
	}
	else if (const auto* move = event.getIf<Event::MouseMoved>())
	{
		Vector2f mouse((float)move->position.x, (float)move->position.y);
		for (int i = 0; i < MENU_COUNT; i++)
		{
			if (IsInsideButton(buttons[i], mouse) && i != selected)
				Select(i);
		}
	}
	else if (const auto* click = event.getIf<Event::MouseButtonPressed>())
	{
		Vector2f mouse((float)click->position.x, (float)click->position.y);
		for (int i = 0; i < MENU_COUNT; i++)
		{
			if (click->button == Mouse::Button::Left && IsInsideButton(buttons[i], mouse))
				Press(i);
		}
	}
}

void UpdateTitleScreen(float deltaTime)
{
	titleTime += deltaTime;
	for (int i = 0; i < MENU_COUNT; i++)
		UpdateMenuButton(buttons[i], deltaTime);

	// Fade the menu song in and any gameplay/ending song out while we are on the title.
	UpdateAudio(game.audio, deltaTime, false, false, false, false);
}

// The title's two lines, left-aligned, letter after letter dropping in
static void DrawTitleLine(RenderTarget& target, const string& words, unsigned size, Vector2f at, float delay)
{
	float penX = 0;   // where the next letter goes, measured from the font
	for (int i = 0; i < (int)words.size(); i++)
	{
		if (i > 0) penX += game.titleFont.getKerning((char32_t)words[i - 1], (char32_t)words[i], size);
		float letterX = penX;
		penX += game.titleFont.getGlyph((char32_t)words[i], size, false).advance;
		if (words[i] == ' ') continue;
		float in = EaseOutCubic((titleTime - delay - i * 0.045f) / 0.5f);
		if (in <= 0) continue;
		Vector2f p = at + Vector2f(letterX, 0);
		p.y += -34 * (1 - in) + sin(titleTime * 1.4f + p.x * 0.006f) * 4;
		Text letter(game.titleFont, string(1, words[i]), size);
		letter.setPosition(p + Vector2f(0, 7));                  // a deep blue shadow
		letter.setFillColor(Faded(Color(6, 8, 24, 170), in));
		letter.setOutlineThickness(6);
		letter.setOutlineColor(Faded(Color(6, 8, 24, 170), in));
		target.draw(letter);
		letter.setPosition(p);
		letter.setFillColor(Faded(SNOW, in));
		letter.setOutlineColor(Faded(Color(52, 86, 150), in));
		target.draw(letter);
	}
}

void DrawTitleScreen(RenderTarget& target)
{
	float t = titleTime;
	const Vector2f MOON = { 925, 470 };
	const float RADIUS = 268;

	DrawSpaceSky(target, t, t * 9);   // the stars drift by slowly

	// A shooting star now and then
	float shoot = fmod(t, 7.f) - 3;
	if (shoot > 0 && shoot < 0.8f)
	{
		Vector2f head = { 760 - shoot * 620, 60 + shoot * 210 };
		Vertex tail[2] = { Vertex{ head, Color(255, 255, 255, (uint8_t)(230 * (1 - shoot / 0.8f))) }, Vertex{ head + Vector2f(130, -44), Color(255, 255, 255, 0) } };
		target.draw(tail, 2, PrimitiveType::Lines);
	}

	// The ship circles the moon: behind it on the way out, in front of it on the way back
	float turn = t * 0.42f;
	Vector2f ship = MOON + Vector2f(cos(turn) * (RADIUS + 95), sin(turn) * 105 - 40);
	bool behind = sin(turn) < 0;
	float shipWidth = 104 + 30 * sin(turn);
	if (behind) DrawShipPicture(target, ship, shipWidth, sin(turn) * 10, t, 0.8f);

	DrawHomeMoon(target, MOON, RADIUS, t);

	// The prince at home, and his friend flying next to him
	float hop = fmod(t, 5.f) - 3.9f;
	bool jumping = hop > 0 && hop < 0.6f;
	float up = jumping ? sin(hop / 0.6f * 3.14159f) * 38 : 0;
	DrawPrincePicture(target, { MOON.x - 28, MOON.y - RADIUS + 12 - up }, 132, t, jumping);
	target.setView(UiView());
	DrawFriendSprite(target, { MOON.x + 150, MOON.y - RADIUS - 2 + sin(t * 1.7f) * 14 }, 2.0f, t, 1.8f, true);

	if (!behind) DrawShipPicture(target, ship, shipWidth, sin(turn) * 10, t, 0.8f);

	// The left side is a little darker, so the words are easy to read
	VertexArray shade(PrimitiveType::TriangleStrip, 4);
	shade[0] = Vertex{ { 0, 0 }, Color(6, 8, 24, 150) };
	shade[1] = Vertex{ { 640, 0 }, Color(6, 8, 24, 0) };
	shade[2] = Vertex{ { 0, (float)HEIGHT }, Color(6, 8, 24, 150) };
	shade[3] = Vertex{ { 640, (float)HEIGHT }, Color(6, 8, 24, 0) };
	target.draw(shade);

	DrawTitleLine(target, "FLY ME", 112, { 84, 58 }, 0.1f);
	DrawTitleLine(target, "TO THE MOON", 76, { 88, 188 }, 0.35f);

	float late = EaseOutCubic((t - 1.0f) / 0.6f);
	Text subtitle(game.uiFont, "TINY WORLD,  GIANT PROBLEMS", BODY_SIZE - 2);
	subtitle.setPosition({ 92, 296 });
	subtitle.setFillColor(Faded(AMBER, late));
	target.draw(subtitle);

	for (int i = 0; i < MENU_COUNT; i++)
	{
		MenuButton b = buttons[i];   // they slide in from the left, one after the other
		float in = EaseOutCubic((t - 0.5f - i * 0.12f) / 0.5f);
		b.center.x -= (1 - in) * 480;
		DrawMenuButton(target, b, game.uiFont);
	}

	target.draw(MakeCenteredText(game.uiFont, "ARROWS  TO CHOOSE     ENTER  TO START", 15, { 258, 690 }, Faded(Color(150, 168, 205), late)));
}
