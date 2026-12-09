#include "GameScreen.h"
#include "../Core/Game.h"
#include "../UI/Hud.h"
#include "../UI/ControlsPanel.h"
#include "../../Environment.h"   // the team's levels
#include "../../Movement.h"      // the team's player
#include <algorithm>

// ==========================================
// SETTINGS
// ==========================================

// The team's levels are 600 units tall (ground around y = 500). The camera shows all 600,
// and as much width as the 16:9 window allows (about 1067).
const float VIEW_HEIGHT = 600;
const float FIXED_STEP = 1.f / 120.f;   // same fixed timestep as the team's old main()
const float MAX_FRAME = 0.05f;          // no huge catch-up after a pause or a window drag
const float ENDING_DELAY = 3.5f;        // seconds on "all parts" before the credits

static const char* LEVEL_NAMES[3] = { "LEVEL 1 - CRASH SITE", "LEVEL 2 - GIANT MOUNTAINS", "LEVEL 3 - THE CHASE" };
static const char* PART_NAMES[3] = { "THE POWER CRYSTAL", "THE GEAR", "THE TAIL FIN" };

// ==========================================
// THIS SCREEN'S DATA
// ==========================================

static LevelEnvironment env;
static EnvironmentTextures textures;
static bool texturesLoaded = false;
static Player player;
static View camera;
static float accumulator = 0;
static bool showHitboxes = false;

static Hud hud;
static ControlsPanel howToPlay;          // shown once, the first time the player presses Start
static bool wasShowingControls = false;
static float endingTimer = -1;           // counts down after the last level, then the credits roll


static void StartLevel(int levelNumber)
{
	LoadLevel(env, levelNumber);
	InitPlayer(player, env.spawnPoint);
	accumulator = 0;
	endingTimer = -1;
	game.levelName = LEVEL_NAMES[levelNumber - 1];
}

static void FollowPlayer()
{
	float halfWidth = camera.getSize().x / 2;
	float cameraX = max(halfWidth, player.shape.getPosition().x + 100);
	camera.setCenter({ cameraX, VIEW_HEIGHT / 2 });
}

void StartGameScreen()
{
	if (!texturesLoaded)
	{
		LoadEnvironmentTextures(textures);   // falls back to colored boxes if a PNG is missing
		texturesLoaded = true;
	}

	float viewWidth = VIEW_HEIGHT * WIDTH / HEIGHT;
	camera = View(FloatRect({ 0, 0 }, { viewWidth, VIEW_HEIGHT }));
	showHitboxes = false;
	StartLevel(1);
	FollowPlayer();

	ResetHud(hud);
	wasShowingControls = false;
	if (!game.controlsSeen)
	{
		ShowControlsPanel(howToPlay);
		game.controlsSeen = true;
		wasShowingControls = true;   // the goal hint appears when the panel closes (see Update)
	}
	else
	{
		howToPlay.visible = false;
		ShowHint(hud, "FIND THE 3 LOST SHIP PARTS", 4);
	}
}

void HandleGameEvent(const Event& event)
{
	// While "how to play" is open, any key or click closes it and nothing else happens
	if (howToPlay.visible)
	{
		if (event.is<Event::KeyPressed>() || event.is<Event::MouseButtonPressed>())
			CloseControlsPanel(howToPlay);
		return;
	}

	const auto* key = event.getIf<Event::KeyPressed>();
	if (!key)
		return;

	if (key->code == Keyboard::Key::Escape) ChangeScreen(TITLE_SCREEN);

	// The team's debug keys
	if (key->code == Keyboard::Key::Num1) StartLevel(1);
	if (key->code == Keyboard::Key::Num2) StartLevel(2);
	if (key->code == Keyboard::Key::Num3) StartLevel(3);
	if (key->code == Keyboard::Key::H) showHitboxes = !showHitboxes;
}

// For now a level's exit zone stands for its ship part (the levels have no part pickups yet).
// When a real pickup exists, set game.collectedParts there and keep this for the exit only.
static void ReachedLevelExit()
{
	int finished = env.levelNumber;
	game.collectedParts[finished - 1] = true;
	ShowHint(hud, string("YOU FOUND ") + PART_NAMES[finished - 1], 3);

	if (AdvanceToNextLevel(env))   // the team's function: loads the next level, or marks the game complete
	{
		InitPlayer(player, env.spawnPoint);
		game.levelName = LEVEL_NAMES[env.levelNumber - 1];
		FollowPlayer();
	}
	else
	{
		ShowHint(hud, "ALL THREE PARTS!  TIME TO FLY HOME", ENDING_DELAY);
		endingTimer = ENDING_DELAY;
	}
}

void UpdateGameScreen(float deltaTime)
{
	UpdateControlsPanel(howToPlay, deltaTime);
	if (wasShowingControls && !howToPlay.visible)   // the panel just finished closing
	{
		wasShowingControls = false;
		ShowHint(hud, "FIND THE 3 LOST SHIP PARTS", 4);
	}

	// The world waits while the panel is open (the team's movement reads the keyboard directly)
	if (!howToPlay.visible)
	{
		accumulator += min(deltaTime, MAX_FRAME);
		while (accumulator >= FIXED_STEP)
		{
			UpdateEnvironment(env, FIXED_STEP);
			UpdatePlayer(player, env, FIXED_STEP);
			accumulator -= FIXED_STEP;
		}
		FollowPlayer();

		if (!env.gameCompleted && IsAtLevelExit(env, player.shape.getGlobalBounds()))
			ReachedLevelExit();
	}

	if (endingTimer > 0)
	{
		endingTimer -= deltaTime;
		if (endingTimer <= 0)
			ChangeScreen(CREDITS_SCREEN);
	}

	UpdateHud(hud, deltaTime);
}

void DrawGameScreen(RenderTarget& target)
{
	// World, seen through the camera
	target.clear(env.skyColor);
	DrawEnvironment(target, camera, env, textures, showHitboxes);   // leaves the camera view on
	target.draw(player.shape);

	// HUD and panel in screen pixels
	target.setView(target.getDefaultView());
	DrawHud(target, hud);
	DrawControlsPanel(target, howToPlay, game.uiFont, game.titleFont);
}
