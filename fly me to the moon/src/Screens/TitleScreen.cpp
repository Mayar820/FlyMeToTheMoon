#include "TitleScreen.h"
#include "../Core/Game.h"
#include "../UI/MenuButton.h"
#include "../UI/SnowBackdrop.h"
#include "../UI/UiStyle.h"
#include <cmath>

// Menu items, in the order they appear on screen
enum MenuItem { MENU_START, MENU_CREDITS, MENU_QUIT };
const int MENU_COUNT = 3;

// This screen's data ("static" = only this file can see it)
static Backdrop backdrop;
static MenuButton buttons[MENU_COUNT];
static int selected = 0;
static float titleTime = 0;   // makes the title float up and down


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
	CreateBackdrop(backdrop, 140);
	titleTime = 0;

	const char* labels[MENU_COUNT] = { "START", "CREDITS", "QUIT" };
	for (int i = 0; i < MENU_COUNT; i++)
		buttons[i] = CreateMenuButton(labels[i], { WIDTH / 2.f, 390.f + i * 88 }, { 320, 66 });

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
	UpdateBackdrop(backdrop, deltaTime);
	for (int i = 0; i < MENU_COUNT; i++)
		UpdateMenuButton(buttons[i], deltaTime);

	// Fade the menu song in and any gameplay/ending song out while we are on the title.
	UpdateAudio(game.audio, deltaTime, false, false, false, false);
}

void DrawTitleScreen(RenderTarget& target)
{
	DrawBackdrop(target, backdrop);

	float bob = sin(titleTime * 1.5f) * 6;   // the title floats gently, like it's flying to the moon

	// Moon behind the title (the artists' moon when the PNG is there)
	if (game.hasMoonArt)
	{
		Sprite moonArt(game.moonArt);
		Vector2u t = game.moonArt.getSize();
		float k = 150.f / (float)t.y;
		moonArt.setOrigin({ t.x / 2.f, t.y / 2.f });
		moonArt.setScale({ k, k });
		moonArt.setPosition({ WIDTH / 2.f + 360, 100 + bob * 0.5f });
		target.draw(moonArt);
	}
	CircleShape moon(70);
	moon.setOrigin({ 70, 70 });
	moon.setPosition({ WIDTH / 2.f + 330, 120 + bob * 0.5f });
	moon.setFillColor(Color(250, 236, 200));
	moon.setOutlineThickness(14);
	moon.setOutlineColor(Color(250, 236, 200, 45));
	if (!game.hasMoonArt)
		target.draw(moon);

	Text title = MakeCenteredText(game.titleFont, "FLY ME TO THE MOON", TITLE_SIZE - 8, { WIDTH / 2.f, 190 + bob }, SNOW);
	title.setOutlineThickness(6);
	title.setOutlineColor(NAVY);
	target.draw(title);

	Text subtitle = MakeCenteredText(game.uiFont, "TINY WORLD,  BIG PROBLEMS", BODY_SIZE, { WIDTH / 2.f, 270 + bob }, AMBER);
	subtitle.setOutlineThickness(3);
	subtitle.setOutlineColor(NAVY);
	target.draw(subtitle);

	for (int i = 0; i < MENU_COUNT; i++)
		DrawMenuButton(target, buttons[i], game.uiFont);
}
