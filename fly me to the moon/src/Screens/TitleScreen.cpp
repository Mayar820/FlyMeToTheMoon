#include "TitleScreen.h"
#include "../Core/Game.h"
#include "../UI/MenuButton.h"
#include "../UI/SpaceScene.h"
#include "../UI/UiStyle.h"
#include "../../Environment.h"   // the friend
#include <algorithm>
#include <cmath>

// Menu items, in the order they appear on screen
enum MenuItem { MENU_START, MENU_SETTINGS, MENU_CREDITS, MENU_QUIT };
const int MENU_COUNT = 4;

// This screen's data ("static" = only this file can see it)
static EnvironmentTextures menuArt;   // only the friend and the soft glow are used here
static bool menuArtLoaded = false;
static MenuButton buttons[MENU_COUNT];
static int selected = 0;
static float titleTime = 0;   // drives every movement on this screen

// ---- Settings panel (opens over the menu) ----
enum SettingsRow { ROW_MUSIC, ROW_SFX, ROW_FULLSCREEN, ROW_BACK };
const int ROW_COUNT = 4;
static bool settingsOpen = false;
static float settingsShown = 0;      // 0 = hidden, 1 = fully open (eased in and out)
static int settingsRow = 0;
static int draggingRow = -1;         // the slider being dragged with the mouse (-1 = none)
static float sfxPreviewWait = 0;     // so dragging the effects slider doesn't play 60 sounds a second
static MenuButton backButton;

const Vector2f PANEL_POS = { 340, 130 };
const Vector2f PANEL_SIZE = { 600, 470 };
const float ROW_Y[ROW_COUNT] = { 270, 345, 420, 525 };   // middle of each row
const float LABEL_X = 395;
const float TRACK_X = 610;           // left end of the sliders
const float TRACK_W = 230;
const float TRACK_H = 12;


static void Select(int index)
{
	selected = (index + MENU_COUNT) % MENU_COUNT;   // wraps around both ways
	for (int i = 0; i < MENU_COUNT; i++)
		buttons[i].selected = (i == selected);
}

// ---------- Settings ----------

static void SelectRow(int row)
{
	settingsRow = (row + ROW_COUNT) % ROW_COUNT;
	backButton.selected = (settingsRow == ROW_BACK);
}

static void OpenSettings()
{
	settingsOpen = true;
	draggingRow = -1;
	SelectRow(ROW_MUSIC);
}

static void CloseSettings()
{
	settingsOpen = false;
	draggingRow = -1;
	SaveSettings();
}

static float SliderValue(int row)
{
	return row == ROW_MUSIC ? game.audio.musicVolume : game.audio.sfxVolume;
}

// value01: 0 = silent, 1 = full. Kept in steps of 5.
static void SetSlider(int row, float value01)
{
	value01 = clamp(round(value01 * 20) / 20.f, 0.f, 1.f);
	if (row == ROW_MUSIC)
		SetMusicVolume(game.audio, value01);   // the menu song changes while you listen
	else if (row == ROW_SFX && value01 != game.audio.sfxVolume)
	{
		SetSfxVolume(game.audio, value01);
		if (sfxPreviewWait <= 0)               // a small chime, so you hear the new loudness
		{
			PlayCheckpointSound(game.audio);
			sfxPreviewWait = 0.22f;
		}
	}
}

static void ToggleFullscreen()
{
	game.fullscreen = !game.fullscreen;
	game.windowModeChanged = true;   // Game.cpp makes the new window at the end of this frame
	SaveSettings();
}

static FloatRect SliderArea(int row)   // a little bigger than the track, so it is easy to grab
{
	return FloatRect({ TRACK_X - 14, ROW_Y[row] - 24 }, { TRACK_W + 28, 48 });
}

static FloatRect RowArea(int row)
{
	return FloatRect({ PANEL_POS.x + 24, ROW_Y[row] - 32 }, { PANEL_SIZE.x - 48, 64 });
}

static void HandleSettingsEvent(const Event& event)
{
	if (const auto* key = event.getIf<Event::KeyPressed>())
	{
		Keyboard::Key k = key->code;
		if (k == Keyboard::Key::Up || k == Keyboard::Key::W) SelectRow(settingsRow - 1);
		else if (k == Keyboard::Key::Down || k == Keyboard::Key::S) SelectRow(settingsRow + 1);
		else if (k == Keyboard::Key::Left || k == Keyboard::Key::Right || k == Keyboard::Key::A || k == Keyboard::Key::D)
		{
			float step = (k == Keyboard::Key::Left || k == Keyboard::Key::A) ? -0.1f : 0.1f;
			if (settingsRow == ROW_MUSIC || settingsRow == ROW_SFX) SetSlider(settingsRow, SliderValue(settingsRow) + step);
			else if (settingsRow == ROW_FULLSCREEN) ToggleFullscreen();
		}
		else if (k == Keyboard::Key::Enter || k == Keyboard::Key::Space)
		{
			if (settingsRow == ROW_FULLSCREEN) ToggleFullscreen();
			else if (settingsRow == ROW_BACK) CloseSettings();
		}
		else if (k == Keyboard::Key::Escape) CloseSettings();
	}
	else if (const auto* move = event.getIf<Event::MouseMoved>())
	{
		Vector2f mouse((float)move->position.x, (float)move->position.y);
		if (draggingRow >= 0)
			SetSlider(draggingRow, (mouse.x - TRACK_X) / TRACK_W);
		else
		{
			for (int r = 0; r < ROW_COUNT - 1; r++)
				if (RowArea(r).contains(mouse) && r != settingsRow) SelectRow(r);
			if (IsInsideButton(backButton, mouse) && settingsRow != ROW_BACK) SelectRow(ROW_BACK);
		}
	}
	else if (const auto* click = event.getIf<Event::MouseButtonPressed>())
	{
		if (click->button != Mouse::Button::Left) return;
		Vector2f mouse((float)click->position.x, (float)click->position.y);
		for (int r : { ROW_MUSIC, ROW_SFX })
		{
			if (SliderArea(r).contains(mouse))
			{
				SelectRow(r);
				draggingRow = r;
				SetSlider(r, (mouse.x - TRACK_X) / TRACK_W);
			}
		}
		if (RowArea(ROW_FULLSCREEN).contains(mouse)) ToggleFullscreen();
		else if (IsInsideButton(backButton, mouse)) CloseSettings();
		else if (!FloatRect(PANEL_POS, PANEL_SIZE).contains(mouse)) CloseSettings();   // click outside = close
	}
	else if (const auto* release = event.getIf<Event::MouseButtonReleased>())
	{
		if (release->button == Mouse::Button::Left && draggingRow >= 0)
		{
			draggingRow = -1;
			SaveSettings();
		}
	}
}

// Text whose left end is at x and whose middle is at y
static void DrawLeftText(RenderTarget& target, const string& words, unsigned size, Vector2f leftMiddle, Color color)
{
	Text text(game.uiFont, words, size);
	FloatRect b = text.getLocalBounds();
	text.setOrigin({ b.position.x, b.position.y + b.size.y / 2 });
	text.setPosition(leftMiddle);
	text.setFillColor(color);
	target.draw(text);
}

static void DrawSlider(RenderTarget& target, float y, float value01, bool selected, float a)
{
	ConvexShape track = MakeRoundedRect({ TRACK_X, y - TRACK_H / 2 }, { TRACK_W, TRACK_H }, TRACK_H / 2);
	track.setFillColor(Faded(NAVY, a));
	track.setOutlineThickness(2);
	track.setOutlineColor(Faded(SLATE, a));
	target.draw(track);
	if (value01 > 0.01f)
	{
		ConvexShape fill = MakeRoundedRect({ TRACK_X, y - TRACK_H / 2 }, { max(TRACK_H, TRACK_W * value01), TRACK_H }, TRACK_H / 2);
		fill.setFillColor(Faded(selected ? AMBER : SKY, a));
		target.draw(fill);
	}
	float knobR = selected ? 15.f : 13.f;
	CircleShape knob(knobR);
	knob.setOrigin({ knobR, knobR });
	knob.setPosition({ TRACK_X + TRACK_W * value01, y });
	knob.setFillColor(Faded(SNOW, a));
	knob.setOutlineThickness(3);
	knob.setOutlineColor(Faded(selected ? AMBER : SKY, a));
	target.draw(knob);
	target.draw(MakeCenteredText(game.uiFont, to_string((int)round(value01 * 100)), SMALL_SIZE + 2, { TRACK_X + TRACK_W + 52, y }, Faded(SNOW, a)));
}

static void DrawSwitch(RenderTarget& target, float y, bool on, bool selected, float a)
{
	const Vector2f size = { 92, 40 };
	const Vector2f pos = { TRACK_X, y - size.y / 2 };
	ConvexShape back = MakeRoundedRect(pos, size, size.y / 2);
	back.setFillColor(Faded(on ? (selected ? AMBER : BLUE) : NAVY, a));
	back.setOutlineThickness(2);
	back.setOutlineColor(Faded(selected ? AMBER : SLATE, a));
	target.draw(back);
	CircleShape knob(15);
	knob.setOrigin({ 15, 15 });
	knob.setPosition({ on ? pos.x + size.x - 20 : pos.x + 20, y });
	knob.setFillColor(Faded(SNOW, a));
	target.draw(knob);
	DrawLeftText(target, on ? "ON" : "OFF", SMALL_SIZE + 2, { pos.x + size.x + 22, y }, Faded(SNOW, a));
}

static void DrawSettings(RenderTarget& target)
{
	float a = EaseOutCubic(settingsShown);
	if (a <= 0.01f) return;

	RectangleShape dim({ (float)WIDTH, (float)HEIGHT });
	dim.setFillColor(Color(6, 8, 24, (uint8_t)(160 * a)));
	target.draw(dim);

	// The panel rises a little as it opens; everything inside moves with it
	View view = UiView();
	view.move({ 0, -(1 - a) * 30 });
	target.setView(view);

	ConvexShape panel = MakeRoundedRect(PANEL_POS, PANEL_SIZE, 26);
	panel.setFillColor(Faded(Color(28, 36, 66, 240), a));
	panel.setOutlineThickness(3);
	panel.setOutlineColor(Faded(SKY, a));
	target.draw(panel);

	Text title = MakeCenteredText(game.titleFont, "SETTINGS", HEADING_SIZE + 8, { PANEL_POS.x + PANEL_SIZE.x / 2, 185 }, Faded(SNOW, a));
	title.setOutlineThickness(4);
	title.setOutlineColor(Faded(Color(52, 86, 150), a));
	target.draw(title);

	const char* labels[3] = { "MUSIC", "SOUND EFFECTS", "FULLSCREEN" };
	for (int r = 0; r < 3; r++)
	{
		bool sel = (settingsRow == r);
		if (sel)
		{
			ConvexShape glow = MakeRoundedRect(RowArea(r).position, RowArea(r).size, 16);
			glow.setFillColor(Faded(Color(69, 137, 192, 60), a));
			target.draw(glow);
		}
		DrawLeftText(target, labels[r], SMALL_SIZE + 4, { LABEL_X, ROW_Y[r] }, Faded(sel ? AMBER : SNOW, a));
		if (r == ROW_FULLSCREEN) DrawSwitch(target, ROW_Y[r], game.fullscreen, sel, a);
		else DrawSlider(target, ROW_Y[r], SliderValue(r), sel, a);
	}

	if (a > 0.6f) DrawMenuButton(target, backButton, game.uiFont);

	target.draw(MakeCenteredText(game.uiFont, "ARROWS  TO CHANGE     ESC  TO GO BACK", 15, { PANEL_POS.x + PANEL_SIZE.x / 2, 578 }, Faded(Color(150, 168, 205), a)));
	target.setView(UiView());
}


static void Press(int item)
{
	if (item == MENU_SETTINGS)
	{
		OpenSettings();
		return;
	}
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

	const char* labels[MENU_COUNT] = { "START", "SETTINGS", "CREDITS", "QUIT" };
	for (int i = 0; i < MENU_COUNT; i++)
		buttons[i] = CreateMenuButton(labels[i], { 258, 404.f + i * 74 }, { 320, 64 });
	backButton = CreateMenuButton("BACK", { PANEL_POS.x + PANEL_SIZE.x / 2, ROW_Y[ROW_BACK] }, { 240, 60 });

	settingsOpen = false;
	settingsShown = 0;
	Select(0);
}

void HandleTitleEvent(const Event& event)
{
	if (settingsOpen)
	{
		HandleSettingsEvent(event);
		return;
	}
	if (settingsShown > 0.05f) return;   // still closing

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

	// The settings panel opens in 0.3 s and closes in 0.2 s
	settingsShown = settingsOpen ? min(1.f, settingsShown + deltaTime / 0.3f) : max(0.f, settingsShown - deltaTime / 0.2f);
	UpdateMenuButton(backButton, deltaTime);
	sfxPreviewWait -= deltaTime;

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

	DrawSettings(target);
}
