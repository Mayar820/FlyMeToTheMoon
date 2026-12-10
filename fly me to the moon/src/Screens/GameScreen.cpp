#include "GameScreen.h"
#include "../Core/Game.h"
#include "../Core/Controls.h"
#include "../UI/Hud.h"
#include "../UI/ControlsPanel.h"
#include "../../Environment.h"   // the team's levels
#include "../../Movement.h"      // the team's player
#include "../Gameplay/Creatures.h"   // ice beast + friend polish (roar, catch-up)
#include "../Gameplay/TutorialHints.h"   // one-time hints: push, crystals, pull, buttons, lantern
#include "../Gameplay/Outro.h"       // the ending cutscene: ride the friend to the ship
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
static Creatures creatures;
static TutorialHints tutorial;
static Outro outro;
static ControlsPanel howToPlay;         // shown once, the first time the player presses Start
static bool wasShowingControls = false;
static float endingTimer = -1;           // counts down after the last level, then the credits roll
static float cameraX = 0;                // smoothed camera position
static int shownLevel = 1;               // level whose name the HUD shows


// The three levels are one continuous world (see Environment.h), so "starting a level"
// just puts the player at that level's first lantern.
// keepHudParts = true keeps parts already marked in game.collectedParts (used by the "hud" screenshot preview)
static void StartLevel(int levelNumber, bool keepHudParts = false)
{
	LoadLevel(env, levelNumber);
	InitPlayer(player, env.spawnPoint);
	ResetCreatures(creatures);
	ResetTutorialHints(tutorial);
	ResetOutro(outro, env);
	accumulator = 0;
	endingTimer = -1;
	shownLevel = levelNumber;
	game.levelName = LEVEL_NAMES[levelNumber - 1];
	for (int i = 0; i < PART_COUNT && i < (int)env.parts.size(); i++)
		game.collectedParts[i] = env.parts[i].collected || (keepHudParts && game.collectedParts[i]);
	cameraX = player.shape.getPosition().x + 120;
}

// smooth = false snaps the camera straight to the player
static void FollowPlayer(float deltaTime, bool smooth = true)
{
	float halfWidth = camera.getSize().x / 2;
	float targetX = player.shape.getPosition().x + 120;
	if (smooth)
		cameraX += (targetX - cameraX) * min(1.f, deltaTime * 6);
	else
		cameraX = targetX;
	cameraX = max(halfWidth, min(cameraX, WORLD_END - halfWidth));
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
	if (env.gameCompleted)   // playing again after the ending: empty slots
		ResetParts();
	StartLevel(1, true);
	FollowPlayer(0, false);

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

	// During the ending: jump = climb onto the friend, Esc = skip to the credits
	if (IsOutroPlaying(outro))
	{
		if (key->code == KEY_JUMP || key->code == Keyboard::Key::W || key->code == Keyboard::Key::Up)
			outro.jumpPressed = true;
		if (key->code == Keyboard::Key::Escape)
		{
			outro.shot = SHOT_NONE;
			outro.finished = true;
		}
		return;
	}

	if (key->code == Keyboard::Key::Escape) ChangeScreen(TITLE_SCREEN);

	// Test the ending: the end of Level 3 with the big button already pressed (walk right to the fin)
	if (key->code == Keyboard::Key::Num4)
	{
		StartLevel(3);
		for (Button& b : env.buttons)
			if (b.targetId == env.fireButtonId) b.isPressed = true;
		player.shape.setPosition({ env.fireWallX + 300, 400 });
	}

	// The team's debug keys
	if (key->code == Keyboard::Key::Num1) StartLevel(1);
	if (key->code == Keyboard::Key::Num2) StartLevel(2);
	if (key->code == Keyboard::Key::Num3) StartLevel(3);
	if (key->code == Keyboard::Key::H) showHitboxes = !showHitboxes;
	if (key->code == Keyboard::Key::R)   // back to the last lantern
	{
		InitPlayer(player, env.spawnPoint);
		OnPlayerRespawn(env);
	}
}

// Parts are picked up in the world (env.parts). Copy them to the HUD and say what was found.
static void SyncPartsAndLevel()
{
	for (int i = 0; i < PART_COUNT && i < (int)env.parts.size(); i++)
	{
		if (env.parts[i].collected && !game.collectedParts[i])
		{
			game.collectedParts[i] = true;
			PlayPartCollectSound(game.audio);
			ShowHint(hud, string("YOU FOUND ") + PART_NAMES[i], 3);
		}
	}

	// Walking from one level into the next: the HUD shows the new level's title
	if (env.levelNumber != shownLevel)
	{
		shownLevel = env.levelNumber;
		game.levelName = LEVEL_NAMES[shownLevel - 1];
	}

	// All three parts + reached the ship
	if (env.gameCompleted && endingTimer < 0)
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
			if (IsOutroPlaying(outro))
			{
				UpdateOutro(outro, env, hud, FIXED_STEP);   // the ending moves the prince, the friend and the camera
				player.shape.setPosition(outro.princePos);
			}
			else
			{
				if (!env.gameCompleted)
					UpdatePlayer(player, env, game.audio, FIXED_STEP);
				UpdateEnvironmentForPlayer(env, player.shape.getGlobalBounds());   // lanterns, parts, level changes
				UpdateCreatures(creatures, env, hud, player.shape.getGlobalBounds(),
					cameraX - camera.getSize().x / 2, FIXED_STEP);                // beast stays close behind, roars
				UpdateTutorialHints(tutorial, env, hud, player.shape.getGlobalBounds());   // one-time "how to" hints
				if (ShouldStartOutro(outro, env))
				{
					StartOutro(outro, env, hud, player.shape.getPosition(), camera.getCenter());
					StartEndSong(game.audio);   // ending song plays from the ride through the credits
				}
			}
			accumulator -= FIXED_STEP;
		}

		if (IsOutroPlaying(outro))
			camera = GetOutroCamera(outro);
		else
		{
			FollowPlayer(deltaTime);
			camera.move(GetCreatureShake(creatures));   // roar shake
			SyncPartsAndLevel();
		}

		// The ending finished (or was skipped): on to the credits
		if (outro.finished && !env.gameCompleted)
		{
			env.gameCompleted = true;
			ChangeScreen(CREDITS_SCREEN);
		}
	}

	// Music, wind, footsteps, dragging and landing sounds update once per frame.
	bool playingState = !howToPlay.visible && !IsOutroPlaying(outro);
	UpdateAudio(game.audio, deltaTime,
		IsInCave(env, player.shape.getGlobalBounds()),
		playingState && player.isWalking,
		player.onIce,
		playingState && player.isDragging);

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
	DrawEnvironment(target, camera, env, textures, showHitboxes);
	target.setView(camera);
	if (IsOutroPlaying(outro))
	{
		if (!outro.riding && outro.princeAlpha > 0)   // the prince fades out as he walks into the ship
		{
			RectangleShape prince = player.shape;
			Color fill = prince.getFillColor(), line = prince.getOutlineColor();
			fill.a = (uint8_t)(255 * outro.princeAlpha);
			line.a = fill.a;
			prince.setFillColor(fill);
			prince.setOutlineColor(line);
			target.draw(prince);
		}
		DrawOutroWorld(target, outro, player.shape);
	}
	else
		target.draw(player.shape);

	// HUD and panel in screen pixels
	target.setView(target.getDefaultView());
	if (IsOutroPlaying(outro) || outro.finished) DrawOutroBars(target, outro);
	DrawHud(target, hud);
	if (IsOutroPlaying(outro) || outro.finished) DrawOutroScreen(target, outro);
	DrawControlsPanel(target, howToPlay, game.uiFont, game.titleFont);
}
