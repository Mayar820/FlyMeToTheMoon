#include "GameScreen.h"
#include "../Core/Game.h"
#include "../Core/Controls.h"
#include "../UI/Hud.h"
#include "../UI/ControlsPanel.h"
#include "../UI/SpeechBox.h"         // the look of everything that is said
#include "../../Environment.h"   // the team's levels
#include "../../Movement.h"      // the team's player
#include "../../Animation.h"     // player sprite animation (ported from the animation branch)
#include "../../Interaction.h"   // F interactions / dialogue boxes
#include "../Gameplay/TextFx.h"     // animated game words (ROAAAR, RUN!, CRACK...) from the art team's text pack
#include "../Gameplay/WordMoments.h"   // where each word goes: on curves, rings, waves (replaces the tutorial sentences)
#include "../Gameplay/Creatures.h"   // ice beast + friend polish (roar, catch-up)
#include "../Gameplay/Outro.h"       // the ending cutscene: ride the friend to the ship
#include "../Gameplay/Intro.h"       // the opening cutscene: the crash
#include "../Gameplay/Atmosphere.h"  // mood per zone: colour grade, vignette, frost, near snow, wind, light, breath, footprints
#include "../Gameplay/Juice.h"       // feedback: hit-stop, flash, shake, snow puffs, shards, pickup slow motion
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <memory>
#include <string>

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

// ==========================================
// THIS SCREEN'S DATA
// ==========================================

static LevelEnvironment env;
static EnvironmentTextures textures;
static bool texturesLoaded = false;
static Player player;
static View camera;
static float accumulator = 0;

static Hud hud;
static Creatures creatures;
static Outro outro;
static Intro intro;
static bool controlsAfterIntro = false;  // first game: show "how to play" when the intro ends
static RenderTexture sceneTexture;       // the world is drawn here first when it has to be greyed (intro)
static bool sceneTextureReady = false;
static ControlsPanel howToPlay;         // shown once, the first time the player presses Start
static float endingTimer = -1;           // counts down after the last level, then the credits roll
static float cameraX = 0;                // smoothed camera position
static int shownLevel = 1;               // level whose name the HUD shows

// ---- Player animation (ported from the animation branch) ----
constexpr float PLAYER_DRAW_HEIGHT = PRINCE_DRAW_HEIGHT * 326.f / (326.f - 47.f);   // whole frame (with the empty space under
                                             // the feet) so the visible prince is PRINCE_DRAW_HEIGHT tall: he stays tiny
constexpr bool  ART_FACES_RIGHT = true;      // false if the player PNGs face left
constexpr float PLAYER_FOOT_PADDING = 47.f;  // transparent pixels BELOW the feet in every player PNG (without this the sprite floats)

static Texture playerBlankTexture;           // keeps the sprite valid before the real frames load
static std::unique_ptr<Sprite> playerSprite;
static std::unique_ptr<Animator> animator;
static bool playerArtLoaded = false;

//static float playerSpriteScale = 1.f;

static DialogueState dialogue;               // open dialogue, if any


// ---- Short lines during play (they never stop the player, unlike the F dialogues) ----
static string sayLine;
static float sayTime = 0, sayLength = 0;
static bool trappedSaid = false;

static void Say(const string& line, float seconds)
{
	sayLine = line;
	sayTime = 0;
	sayLength = seconds;
}

// The story, told where it happens
static void WatchWorldForStory()
{
	static bool freed = false, fire = false;
	if (env.friendFreed && !freed)
		Say("FRIEND|I'm free! Thank you, tiny prince! If you are ever in trouble, call me!", 4.6f);
	freed = env.friendFreed;

	// Between the last jumps and the ice wall there is no way out
	float x = player.shape.getPosition().x;
	if (!trappedSaid && !env.fireWallOn && env.levelNumber == 3 && x > env.fireWallX - 20)
	{
		Say("PRINCE|A wall of ice! I'm trapped... That star! Friend, I need you!", 4.6f);
		trappedSaid = true;
	}
	if (env.fireWallOn && !fire)
		Say("FRIEND|Stay away from my friend, you big snowball!", 3.6f);
	fire = env.fireWallOn;
}

// ---- Sounds that come from what happens in the level (lanterns, parts, the friend, the giant) ----
static vector<bool> checkpointWasLit;
static vector<bool> partWasCollectedAudio;
static vector<bool> chaserWasActiveAudio;
static bool friendWasFreedAudio = false;
static bool friendFlightAudioPlayed = false;
static bool level1MonsterSoundPlayed = false;
static float fireWallAudioTimer = 0.0f;
const float FIRE_WALL_AUDIO_DURATION = 7.0f;   // seconds FriendFire.wav burns before naturally dying down

static void ResetWorldAudio()
{
	checkpointWasLit.clear();
	for (const Checkpoint& c : env.checkpoints) checkpointWasLit.push_back(c.isLit);
	partWasCollectedAudio.clear();
	for (const ShipPart& p : env.parts) partWasCollectedAudio.push_back(p.collected);
	chaserWasActiveAudio.clear();
	for (const ChaseWall& c : env.chasers) chaserWasActiveAudio.push_back(c.active);
	friendWasFreedAudio = env.friendFreed;
	friendFlightAudioPlayed = env.friendFreed;
	level1MonsterSoundPlayed = false;
	fireWallAudioTimer = 0.0f;
}

// Call every fixed step during play (after the player and the level have moved)
static void WatchWorldForAudio()
{
	if (checkpointWasLit.size() != env.checkpoints.size() || partWasCollectedAudio.size() != env.parts.size() ||
		chaserWasActiveAudio.size() != env.chasers.size())
		ResetWorldAudio();

	// Newly lit lantern checkpoints play Checkpoint.wav once
	for (int i = 0; i < (int)env.checkpoints.size(); i++)
	{
		if (env.checkpoints[i].isLit && !checkpointWasLit[i])
			PlayCheckpointSound(game.audio);
		checkpointWasLit[i] = env.checkpoints[i].isLit;
	}

	// Ship parts (all 3, including the 3rd part right before the Outro starts) play PartCollect.wav once
	for (int i = 0; i < (int)env.parts.size(); i++)
	{
		if (env.parts[i].collected && !partWasCollectedAudio[i])
			PlayPartCollectSound(game.audio);
		partWasCollectedAudio[i] = env.parts[i].collected;
	}

	// Level 1 friend: play FriendWhenFreed.wav when freed, then FriendFlightBegin.wav when it runs/flies away
	if (env.friendFreed && !friendWasFreedAudio)
	{
		PlayFriendFreedSound(game.audio);
		friendWasFreedAudio = true;
	}
	if (env.friendFreed && env.friendRunTimer >= 0.8f && !friendFlightAudioPlayed)
	{
		PlayFriendFlightBeginSound(game.audio);
		friendFlightAudioPlayed = true;
	}

	// Monster appearance cue: plays on first appearance (if Intro was skipped) AND in Level 3 (last level)
	for (int i = 0; i < (int)env.chasers.size(); i++)
	{
		const ChaseWall& c = env.chasers[i];
		if (c.active && !chaserWasActiveAudio[i])
		{
			if (c.isBeast)
			{
				PlayMonsterAppearanceSound(game.audio);
			}
			else if (!level1MonsterSoundPlayed)
			{
				PlayMonsterAppearanceSound(game.audio);
				level1MonsterSoundPlayed = true;
			}
		}
		chaserWasActiveAudio[i] = c.active;
	}
}

// ---- Words that come from what happens in the level (hits, crystals, the fire wall) ----
// The words themselves (where they go, how they sit) are in src/Gameplay/WordMoments.h.
static vector<float> crystalLastY;
static vector<float> crystalLastTimer;
static int lastHp = -1;
static bool fireWasOn = false;
static bool krikShown = false;          // KRIK only the first time he meets a falling crystal (StartGameScreen resets it)

static void ResetWorldTextFx()
{
	crystalLastY.clear();
	crystalLastTimer.clear();
	for (const Hazard& h : env.hazards)
	{
		crystalLastY.push_back(h.position.y);
		crystalLastTimer.push_back(h.timer);
	}
	lastHp = player.hp;
	fireWasOn = env.fireWallOn;
}

// The prince's centre on the screen (screen words such as GOT IT! start there)
static Vector2f PrinceOnScreen()
{
	FloatRect b = player.shape.getGlobalBounds();
	return TextFxWorldToScreen(b.position + b.size / 2.f, cameraX - camera.getSize().x / 2);
}

// Call every fixed step during play (after the player and the level have moved)
static void WatchWorldForTextFx(float dt)
{
	if (crystalLastY.size() != env.hazards.size())
		ResetWorldTextFx();
	FloatRect box = player.shape.getGlobalBounds();
	float princeX = box.position.x + box.size.x / 2;

	// Hit: BRRR circles him when the ice wave / beast got him, OUCH! for anything else (spikes, crystals)
	if (lastHp >= 0 && player.hp < lastHp)
	{
		FloatRect nearBox = box;
		nearBox.position.x -= 40;
		nearBox.size.x += 80;
		bool icy = false;
		for (const ChaseWall& c : env.chasers)
			if (c.active && c.getBounds().findIntersection(nearBox)) icy = true;
		if (icy) WordBrrr(box);
		else WordOuch(box);
	}
	lastHp = player.hp;

	// The friend's fire wall bursts up: FWOOSH climbs the flames
	if (env.fireWallOn && !fireWasOn) WordFwoosh(env.fireWallX, FireWallGroundY(env));
	fireWasOn = env.fireWallOn;

	// Falling crystals near the prince: KRIK while one shakes (the warning), only the first time
	for (int i = 0; i < (int)env.hazards.size(); i++)
	{
		const Hazard& h = env.hazards[i];
		if (!h.isFalling) continue;
		float x = h.position.x + h.size.x / 2;
		bool startsShaking = h.timer > 0 && h.timer < h.shakeTime && crystalLastTimer[i] >= h.shakeTime;
		if (startsShaking && !krikShown && fabs(x - princeX) < 320)
		{
			WordKrik(h.getBounds(), h.shakeTime);   // the warning, once: after that he knows the sign
			krikShown = true;
		}
		crystalLastY[i] = h.position.y;
		crystalLastTimer[i] = h.timer;
	}
}

// The three levels are one continuous world (see Environment.h), so "starting a level"
// just puts the player at that level's first lantern.
// keepHudParts = true keeps parts already marked in game.collectedParts (used by the "hud" screenshot preview)
static void StartLevel(int levelNumber, bool keepHudParts = false)
{
	LoadLevel(env, levelNumber);
	InitPlayer(player, env.spawnPoint);
	ResetCreatures(creatures);
	ClearTextFx();
	ResetWorldTextFx();
	ResetWorldAudio();
	ResetOutro(outro, env);
	ResetIntro(intro);
	ResetAtmosphere(atmosphere);
	ResetJuice(juice);
	StopIntroSfx(game.audio);
	StopOutroSfx(game.audio);
	accumulator = 0;
	endingTimer = -1;
	shownLevel = levelNumber;
	dialogue = DialogueState{};
	sayLength = 0;
	trappedSaid = false;
	game.levelName = LEVEL_NAMES[levelNumber - 1];
	for (int i = 0; i < PART_COUNT && i < (int)env.parts.size(); i++)
		game.collectedParts[i] = env.parts[i].collected || (keepHudParts && game.collectedParts[i]);
	cameraX = player.shape.getPosition().x + 120;
}

// smooth = false snaps the camera straight to the player
static void FollowPlayer(float deltaTime, bool smooth = true)
{
	float halfWidth = VIEW_HEIGHT * WIDTH / HEIGHT / 2;   // (of the normal view, not the zoomed one)
	float targetX = player.shape.getPosition().x + 120;
	if (smooth)
		cameraX += (targetX - cameraX) * min(1.f, deltaTime * 6);
	else
		cameraX = targetX;
	float playerX = player.shape.getPosition().x;
	cameraX = max(cameraX, GetIglooCameraMinLeft(env, playerX) + halfWidth);   // inside the cave: the outside stays hidden
	cameraX = max(halfWidth, min(cameraX, WORLD_END - halfWidth));
	camera.setCenter({ cameraX, VIEW_HEIGHT / 2 });

	// Going through the igloo: the camera moves in on the prince while it gets dark, and back out inside the cave
	const Vector2f fullView(VIEW_HEIGHT * WIDTH / HEIGHT, VIEW_HEIGHT);
	float close = min(1.f, env.doorFade);
	close = close * close * (3 - 2 * close);
	Vector2f prince = player.shape.getPosition() + Vector2f(PRINCE_W / 2, PRINCE_H / 2);
	Vector2f view = fullView * (1 - 0.42f * close);
	Vector2f center = Vector2f(cameraX, VIEW_HEIGHT / 2) + (prince - Vector2f(cameraX, VIEW_HEIGHT / 2)) * close;
	center.y = min(center.y, VIEW_HEIGHT - view.y / 2);
	center.x = max(center.x, GetIglooCameraMinLeft(env, prince.x) + view.x / 2);
	camera.setSize(view);
	camera.setCenter(center);
}

void StartGameScreen()
{
	krikShown = false;   // a new game: the first falling crystal warns again
	if (!texturesLoaded)
	{
		LoadEnvironmentTextures(textures);   // falls back to colored boxes if a PNG is missing
		LoadTextFx();                        // the art team's animated words (plays without them if missing)
		texturesLoaded = true;
	}

	// Load the player animation frames once. If the idle frames are missing, the game
	// falls back to drawing the yellow collision box.
	if (!animator)
	{
		(void)playerBlankTexture.resize({ 1, 1 });
		playerSprite = std::make_unique<Sprite>(playerBlankTexture);
		animator = std::make_unique<Animator>(*playerSprite, PLAYER_FOOT_PADDING);
	}
	if (!playerArtLoaded)
	{
		const std::string dir = "assets/player/";
		const bool idleOk = animator->loadClip("idle",
			{ dir + "idle/idle_01.png", dir + "idle/idle_02.png" }, 0.50f);
		animator->loadClip("run",
			{ dir + "run/run_01.png", dir + "run/run_02.png" }, 0.15f);
		animator->loadClip("jump", { dir + "jump/jump_01.png" }, 0.12f, false);
		animator->loadClip("fall", { dir + "jump/jump_02.png" }, 0.12f, false);

		animator->loadClip("interact",
			{ dir + "interaction/interact_01.png",
			  dir + "interaction/interact_02.png" }, 0.15f, true);

		animator->loadClip("hurt", { dir + "hurt_death/hurt_01.png" }, 0.10f);
		animator->loadClip("death", { dir + "hurt_death/death_01.png" }, 0.30f, false);

		playerArtLoaded = idleOk && animator->hasClip("idle");

		if (!playerArtLoaded)
			std::cout << "Player art not found under \"assets/player/\" (drawing the yellow hitbox instead)\n";
	}
	animator->play("idle");

	float viewWidth = VIEW_HEIGHT * WIDTH / HEIGHT;
	camera = View(FloatRect({ 0, 0 }, { viewWidth, VIEW_HEIGHT }));
	if (env.gameCompleted)   // playing again after the ending: empty slots
		ResetParts();
	StartLevel(1, true);
	FollowPlayer(0, false);

	ResetHud(hud);
	controlsAfterIntro = false;
	howToPlay.visible = false;

	// The opening cutscene plays every time Start is pressed (Esc skips it).
	// The menu song keeps playing through it; the gameplay music starts when it ends.
	StartIntro(intro, env, LEVEL_NAMES[0]);
	StartMenuMusic(game.audio);

	controlsAfterIntro = !game.controlsSeen;   // "how to play" comes right after the intro, the first time
}

// The intro just ended (or was skipped): hand the game to the player
static void FinishIntro()
{
	if (intro.princeVisible)   // he jumped out of the wreck: start from where he landed
	{
		player.shape.setPosition(intro.princePos);
		player.velocity = { 0, 0 };
		player.facing = 1;
	}
	// (EndIntro already pulled the ice wave back; the hunt starts after a calm moment, see UpdateCalmBeforeHunt)

	// Back to the normal camera size, from where the intro left it
	Vector2f center = camera.getCenter();
	camera = View(center, { VIEW_HEIGHT * WIDTH / HEIGHT, VIEW_HEIGHT });
	cameraX = center.x;

	if (intro.monsterAppeared)
		level1MonsterSoundPlayed = true;
	StartGameplayMusic(game.audio);
	if (controlsAfterIntro)
	{
		controlsAfterIntro = false;
		ShowControlsPanel(howToPlay);
		game.controlsSeen = true;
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

	// During the intro: jump = jump out of the wreck, Esc = skip the intro
	if (IsIntroPlaying(intro))
	{
		if (key->code == KEY_JUMP || key->code == Keyboard::Key::W || key->code == Keyboard::Key::Up)
			intro.spacePressed = true;
		if (key->code == Keyboard::Key::Escape)
			EndIntro(intro, env);
		return;
	}

	// During the ending: jump = climb onto the friend, Esc = skip to the credits
	if (IsOutroPlaying(outro))
	{
		if (key->code == KEY_JUMP || key->code == Keyboard::Key::W || key->code == Keyboard::Key::Up)
			outro.jumpPressed = true;
		if (key->code == Keyboard::Key::Escape)
		{
			StopOutroSfx(game.audio);
			StartEndSong(game.audio);
			outro.shot = SHOT_NONE;
			outro.finished = true;
		}
		return;
	}

	if (key->code == KEY_MENU) ChangeScreen(TITLE_SCREEN);

	// 1, 2, 3: jump to that level
	if (key->code == Keyboard::Key::Num1) StartLevel(1);
	if (key->code == Keyboard::Key::Num2) StartLevel(2);
	if (key->code == Keyboard::Key::Num3) StartLevel(3);

	// F: advance dialogue or interact with a lever / ship part / dialogue zone.
	if (key->code == Keyboard::Key::F && (dialogue.active || IsNearInteractable(player, env)))
	{
		HandleInteract(player, env, dialogue);
		sayLength = 0;
	}
}

// Picks the right animation clip from the player state and places the sprite on the hitbox.
static void UpdatePlayerAnimation(float deltaTime)
{
	if (!animator) return;



	const bool outroPlaying = IsOutroPlaying(outro);
	const bool moving = fabs(player.velocity.x) > 10.f;

	string clip = "idle";
	if (player.isDying)                          clip = "death";
	else if (player.stunTimer > 0.f)             clip = "hurt";

	else if (player.isPushingOrPulling)
		clip = "interact";

	else if (!player.isGrounded && !outroPlaying) clip = (player.velocity.y < 0.f) ? "jump" : "fall";
	else if (outroPlaying ? outro.princeWalks : moving) clip = "run";

	animator->play(clip);
	animator->update(deltaTime);

	// The sprite's origin is between the feet, so put it on the bottom-centre of the hitbox.
	const Vector2f pos = player.shape.getPosition();
	const Vector2f size = player.shape.getSize();
	Vector2f feet = { pos.x + size.x / 2.f, pos.y + size.y };


	const float flip =
		(player.facing >= 0.f) == ART_FACES_RIGHT ? 1.f : -1.f;

	// Normalize every animation frame independently.
	const float frameHeight =
		static_cast<float>(animator->currentFrameSize().y);

	const float scale = PLAYER_DRAW_HEIGHT / frameHeight;

	// Standing still he breathes; in the air he stretches a little with his speed
	static float breath = 0;
	breath += deltaTime;
	float stretch = 0;
	if (clip == "idle") stretch = 0.018f * sin(breath * 3.2f);
	if (clip == "jump" || clip == "fall") stretch = min(0.06f, fabs(player.velocity.y) / 9000.f);
	playerSprite->setScale({ flip * scale * (1 - stretch * 0.6f), scale * (1 + stretch) });


	// Tip over during the death animation, then lie still until the respawn.
	if (player.isDying)
	{

		playerSprite->setRotation(degrees(0.f));

	}
	else
	{
		playerSprite->setRotation(degrees(0.f));
	}

	playerSprite->setPosition(feet);

	// Blink while invulnerable after a hit / respawn; fade with the outro when it is playing.
	uint8_t alpha = 255;
	if (outroPlaying)
	{
		alpha = (uint8_t)(255.f * outro.princeAlpha);
	}
	else if (player.invulnTimer > 0.f && !player.isDying)
	{
		const bool visible = fmod(player.invulnTimer, 0.16f) > 0.08f;
		alpha = visible ? 255 : 90;
	}
	playerSprite->setColor(Color(255, 255, 255, alpha));
}

// Parts are picked up in the world (env.parts). Copy them to the HUD and say what was found.
static void SyncPartsAndLevel()
{
	for (int i = 0; i < PART_COUNT && i < (int)env.parts.size(); i++)
	{
		if (env.parts[i].collected && !game.collectedParts[i])
		{
			game.collectedParts[i] = true;
			WordGotIt(PrinceOnScreen(), i);   // GOT IT! over the prince, then into the part's slot
			if (i == PART_CRYSTAL) Say("PRINCE|The power crystal! One down, two to go.", 3.4f);
			if (i == PART_GEAR) Say("PRINCE|The gear! Now only the compass is missing.", 3.4f);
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

	// The world waits while the panel is open (the team's movement reads the keyboard directly)
	if (!howToPlay.visible)
	{
		player.inputLocked = dialogue.active;   // no walking while a dialogue box is open
		dialogue.time += deltaTime;
		sayTime += deltaTime;
		accumulator += min(deltaTime, MAX_FRAME) * JuiceTimeScale(juice);   // stops for a hit, slows for a pickup (Juice.h)
		while (accumulator >= FIXED_STEP)
		{
			bool introPlaying = IsIntroPlaying(intro);
			UpdateEnvironment(env, introPlaying ? FIXED_STEP * intro.timeScale : FIXED_STEP);   // slow motion in the intro
			if (introPlaying)
			{
				UpdateIntro(intro, env, hud, FIXED_STEP);   // the intro moves the ship, the prince and the camera
				player.shape.setPosition(intro.princePos);
				player.isGrounded = intro.princeGrounded;
				player.velocity = { 0, intro.princeGrounded ? 0.f : -100.f };
				player.facing = 1;
			}
			else if (IsOutroPlaying(outro))
			{
				UpdateOutro(outro, env, hud, FIXED_STEP);   // the ending moves the prince, the friend and the camera
				env.caveHidden = true;                      // seen from the sky, the cave is inside its mountain
				player.shape.setPosition(outro.princePos);
				if (outro.riding) player.facing = outro.friendLooksLeft ? -1.f : 1.f;
				else if (outro.princeFacing != 0) player.facing = outro.princeFacing;
			}
			else
			{
				Vector2f doorTarget;
				if (UpdateIglooDoor(env, player.shape.getGlobalBounds(), FIXED_STEP, doorTarget))
				{
					player.shape.setPosition(doorTarget);   // black screen: he is inside the cave now
					player.velocity = { 0, 0 };
					FollowPlayer(0, false);
				}
				if (env.doorStage == 1)   // he keeps walking in through the door while the screen goes dark
				{
					player.shape.move({ 34.f * FIXED_STEP, 0.f });
					player.facing = 1;
					player.isWalking = true;
				}
				if (env.doorStage == 2 && env.doorFade > 0.45f)   // and comes out of the light inside the cave
				{
					player.shape.move({ 80.f * FIXED_STEP, 0.f });
					player.facing = 1;
					player.isWalking = true;
				}
				else if (!env.gameCompleted && env.doorStage != 1)
					UpdatePlayer(player, env, game.audio, FIXED_STEP);
				UpdateEnvironmentForPlayer(env, player.shape.getGlobalBounds());   // lanterns, parts, level changes
				UpdateCreatures(creatures, env, hud, player.shape.getGlobalBounds(),
					cameraX - camera.getSize().x / 2, FIXED_STEP);                // beast stays close behind, roars
				WatchPlayerForJuice(juice, player, env, FIXED_STEP);   // landing / jump / run puffs, hits
				WatchWorldForJuice(juice, env, player.shape.getGlobalBounds(), cameraX - camera.getSize().x / 2,
					cameraX + camera.getSize().x / 2, FIXED_STEP);    // pickups, shattering crystals, gates, the rock, fire
				UpdateCalmBeforeHunt(intro, env, player.shape.getGlobalBounds(), FIXED_STEP);   // after the intro: a calm moment, then the hunt
				WatchWorldForTextFx(FIXED_STEP);                     // OUCH! / BRRR / KRIK / FWOOSH
				WatchWorldForStory();                                // what the prince and the friend say
				WatchWorldForAudio();                                // lantern, part, friend and giant sounds
				if (ShouldStartOutro(outro, env))
				{
					int lastPart = PART_COUNT - 1;
					for (int i = 0; i < PART_COUNT && i < (int)env.parts.size(); i++)
						if (env.parts[i].collected && !game.collectedParts[i]) lastPart = i;
					WordGotIt(PrinceOnScreen(), lastPart);   // the last part streams into its slot
					StartOutro(outro, env, hud, player.shape.getPosition(), camera.getCenter());
				}
			}
			accumulator -= FIXED_STEP;
		}
		if (intro.finished)
		{
			intro.finished = false;
			FinishIntro();
		}

		if (IsIntroPlaying(intro))
			camera = GetIntroCamera(intro);
		else if (IsOutroPlaying(outro))
			camera = GetOutroCamera(outro);
		else
		{
			FollowPlayer(deltaTime);
			camera.move(GetCreatureShake(creatures));   // roar shake
			camera.move(GetJuiceShake(juice));          // hits, landings, gates, fire
			camera.setSize(Vector2f(VIEW_HEIGHT * WIDTH / HEIGHT, VIEW_HEIGHT) * GetJuiceZoom(juice));   // pickup zoom punch
			SyncPartsAndLevel();
		}

		// The ending finished (or was skipped): on to the credits
		if (outro.finished && !env.gameCompleted)
		{
			env.gameCompleted = true;
			ChangeScreen(CREDITS_SCREEN);
		}

		// Player sprite follows the hitbox (or the outro's prince position) and animates.
		UpdatePlayerAnimation(min(deltaTime, MAX_FRAME));
		UpdateTextFx(min(deltaTime, MAX_FRAME));
		UpdateJuice(juice, min(deltaTime, MAX_FRAME));
		// The ending's dreamy mood: builds at the jump-on, fullest in the flight and the liftoff (Atmosphere.h)
		float dream = 0, liftoff = 0;
		Vector2f dustFrom;
		bool dust = false;
		if (IsOutroPlaying(outro) || outro.finished)
		{
			dream = 1;
			if (outro.shot == SHOT_QUIET || outro.shot == SHOT_JUMP_ON) dream = 0.55f;
			if (outro.shot == SHOT_LAND || outro.shot == SHOT_REPAIR || outro.shot == SHOT_GOODBYE) dream = 0.85f;
			if (outro.shot == SHOT_TAKEOFF || outro.shot == SHOT_FLIGHT)
			{
				dustFrom = outro.friendFeet + Vector2f(0, -45);   // the friend (the trail starts behind its back)
				dust = outro.shot == SHOT_FLIGHT || outro.shotTime > 0.85f;
			}
			if (outro.shot == SHOT_LIFTOFF)
			{
				liftoff = 1;
				if (outro.shipIndex >= 0)
				{
					dustFrom = env.decor[outro.shipIndex].position;   // under the ship
					dust = outro.shotTime > 0.8f;
				}
			}
		}
		SetAtmosphereOutro(atmosphere, dream, liftoff, dustFrom, dust);
		UpdateAtmosphere(atmosphere, env, camera, player.shape.getGlobalBounds(), player.isGrounded, player.facing, player.hp,
			!IsIntroPlaying(intro) && !IsOutroPlaying(outro), min(deltaTime, MAX_FRAME));
	}

	// Music, wind, footsteps, dragging and proximity loops update once per frame.
	bool playingState = !howToPlay.visible && !IsOutroPlaying(outro) && !IsIntroPlaying(intro);
	FloatRect pBox = player.shape.getGlobalBounds();
	float playerCenterX = pBox.position.x + pBox.size.x * 0.5f;

	// 1) Friend's fire wall (Level 3 Zone D): burns for a few seconds, stopping early once the 3rd part is collected
	float fireWallIntensity = 0.0f;
	bool thirdPartCollected = ((int)env.parts.size() > PART_FIN && env.parts[PART_FIN].collected)
		|| IsOutroPlaying(outro) || outro.finished;
	if (env.fireWallOn && !howToPlay.visible && !IsIntroPlaying(intro))
	{
		fireWallAudioTimer += deltaTime;
		if (!thirdPartCollected && fireWallAudioTimer < FIRE_WALL_AUDIO_DURATION)
		{
			float fireDist = fabs(camera.getCenter().x - env.fireWallX);
			fireWallIntensity = clamp(1.0f - (fireDist - 350.0f) / 850.0f, 0.0f, 1.0f);
		}
	}

	// 2) Frozen friend (Level 1): loops while near the trapped friend until the crystal is pulled off
	float frozenFriendIntensity = 0.0f;
	if (playingState && env.friendCrystalIndex >= 0 && !env.friendFreed)
	{
		float friendDist = fabs(playerCenterX - env.friendPos.x);
		frozenFriendIntensity = clamp(1.0f - (friendDist - 200.0f) / 500.0f, 0.0f, 1.0f);
	}

	// 3) Flying enemy chase (Level 1 & Level 3): rhythmic urgent flaps while actively chasing
	float enemyFlightIntensity = 0.0f;
	if (playingState)
	{
		for (const ChaseWall& c : env.chasers)
		{
			if (!c.active) continue;
			bool stoppedAtEnd = (c.x >= c.stopX - 0.5f);
			bool stoppedByFire = (c.isBeast && env.fireWallOn && c.x >= env.fireWallX - 10.5f);
			if (stoppedAtEnd || stoppedByFire) continue;

			float chaseDist = fabs(playerCenterX - c.x);
			float prox = clamp(1.0f - (chaseDist - 260.0f) / 940.0f, 0.0f, 1.0f);
			enemyFlightIntensity = max(enemyFlightIntensity, prox);
		}
	}

	// 4) Friend flight loop (Outro): fades in from FriendFlightBegin.wav (t >= 0.85s) and fades out on SHOT_LAND
	float friendFlightIntensity = 0.0f;
	if (!howToPlay.visible && IsOutroPlaying(outro))
	{
		if ((outro.shot == SHOT_TAKEOFF && outro.shotTime >= 0.85f) || outro.shot == SHOT_FLIGHT)
			friendFlightIntensity = 1.0f;
	}

	UpdateAudio(game.audio, deltaTime,
		IsInCave(env, pBox),
		playingState && player.isWalking,
		player.onIce,
		playingState && player.isDragging,
		fireWallIntensity,
		frozenFriendIntensity,
		enemyFlightIntensity,
		friendFlightIntensity);

	if (endingTimer > 0)
	{
		endingTimer -= deltaTime;
		if (endingTimer <= 0)
			ChangeScreen(CREDITS_SCREEN);
	}

	UpdateHud(hud, deltaTime);
}

// The world through the camera: the level, the cutscene pieces and the player
static void DrawWorld(RenderTarget& target)
{
	target.clear(env.skyColor);
	DrawEnvironment(target, camera, env, textures);
	DrawEnvironmentForeground(target, camera, env, textures, player.shape.getGlobalBounds());   // the igloo, behind the prince
	target.setView(camera);
	DrawAtmosphereGround(target, atmosphere);   // footprints, under the prince
	DrawAtmosphereBehind(target, atmosphere);   // the ending's stardust, behind the friend and the ship
	if (IsIntroPlaying(intro))
	{
		DrawIntroWorld(target, intro, camera);   // flying ship, smoke, snow burst, the giant's eyes
		if (intro.princeVisible)
		{
			if (playerArtLoaded) target.draw(*playerSprite);
			else target.draw(player.shape);
		}
	}
	else if (IsOutroPlaying(outro))
	{
		DrawOutroWorld(target, outro);   // trail, friend, ship effects
		if (outro.princeAlpha > 0.f)     // the prince fades out as he walks into the ship
		{
			if (playerArtLoaded)
			{
				target.draw(*playerSprite);
			}
			else   // no art: use the yellow hitbox, with the same fade
			{
				RectangleShape prince = player.shape;
				Color fill = prince.getFillColor(), line = prince.getOutlineColor();
				fill.a = (uint8_t)(255 * outro.princeAlpha);
				line.a = fill.a;
				prince.setFillColor(fill);
				prince.setOutlineColor(line);
				target.draw(prince);
			}
		}
	}
	else
	{
		if (playerArtLoaded)
		{
			// Going in through the igloo's door he disappears into its dark, and he comes out of the light inside
			Color before = playerSprite->getColor(), now = before;
			if (env.doorStage == 1) now.a = (uint8_t)(before.a * max(0.f, 1 - env.doorFade / 0.6f));
			if (env.doorStage == 2) now.a = (uint8_t)(before.a * min(1.f, max(0.f, (1 - env.doorFade) / 0.25f)));
			playerSprite->setColor(now);
			target.draw(*playerSprite);
			playerSprite->setColor(before);
		}
		else
		{
			target.draw(player.shape);   // fallback when assets/player is missing
		}
	}

	DrawAtmosphereWorld(target, atmosphere, env, camera);   // lantern light, cave motes, breath, ice glints
	DrawJuiceWorld(target, juice);                          // puffs, shards, sparks, rays, rings
	DrawTextFx(target, true);   // the animated words that live in the world (next to the giant, the prince...)
}

// Walking into the igloo: the dark closes around the prince like a soft circle, then opens again in the cave
static void DrawIglooDark(RenderTarget& target)
{
	float close = min(1.f, env.doorFade);
	close = close * close * (3 - 2 * close);
	const Color DARK(8, 10, 26);
	Vector2f prince = player.shape.getPosition() + Vector2f(PRINCE_W / 2, PRINCE_H / 2);
	Vector2f corner = camera.getCenter() - camera.getSize() / 2.f;
	Vector2f c = (prince - corner) * (WIDTH / camera.getSize().x);

	const float SOFT = 260;                             // width of the soft edge
	float hole = (1 - close) * 1500 - SOFT;             // radius of the clear middle (below 0: all dark)
	float radii[3] = { max(0.f, hole), max(0.f, hole + SOFT), 3000 };
	float middle = hole < 0 ? min(1.f, -hole / SOFT) : 0;   // the middle itself goes dark at the end
	Color inner(DARK.r, DARK.g, DARK.b, (uint8_t)(255 * middle));

	VertexArray fan(PrimitiveType::TriangleFan);
	fan.append(Vertex{ c, inner });
	const int STEPS = 72;
	auto at = [&](int i, float r) { float a = i * 6.2831853f / STEPS; return c + Vector2f(cos(a), sin(a)) * r; };
	for (int i = 0; i <= STEPS; i++) fan.append(Vertex{ at(i, radii[0]), inner });
	target.draw(fan);
	for (int ring = 0; ring < 2; ring++)
	{
		VertexArray strip(PrimitiveType::TriangleStrip);
		for (int i = 0; i <= STEPS; i++)
		{
			strip.append(Vertex{ at(i, radii[ring]), ring == 0 ? inner : DARK });
			strip.append(Vertex{ at(i, radii[ring + 1]), DARK });
		}
		target.draw(strip);
	}
}

void DrawGameScreen(RenderTarget& target)
{
	// World, seen through the camera. In the intro's slow motion it is drawn off-screen first, then greyed.
	bool grey = IsIntroPlaying(intro) && intro.gray > 0.01f;
	if (grey && sceneTexture.getSize() != target.getSize())
		sceneTextureReady = sceneTexture.resize(target.getSize());   // as sharp as the window
	if (grey && sceneTextureReady)
	{
		DrawWorld(sceneTexture);
		sceneTexture.display();
		target.setView(UiView());
		DrawGreyScene(target, sceneTexture, intro.gray);
	}
	else
	{
		// The world is drawn off-screen, then put on the screen with the mood of the place (Atmosphere.h)
		if (atmosphere.scene.getSize() != target.getSize())
			atmosphere.sceneReady = atmosphere.scene.resize(target.getSize());
		if (atmosphere.sceneReady)
		{
			DrawWorld(atmosphere.scene);
			atmosphere.scene.display();
			target.setView(UiView());
			DrawAtmospherePost(target, atmosphere);
		}
		else
			DrawWorld(target);
	}

	// HUD and panel in screen pixels
	target.setView(UiView());
	DrawAtmosphereScreen(target, atmosphere);   // sun shafts, near snow, wind
	DrawJuiceScreen(target, juice);             // flash

	if (env.doorFade > 0.f) DrawIglooDark(target);   // walking into the igloo (over the snow too)
	bool introPlaying = IsIntroPlaying(intro);
	if (introPlaying)
	{
		DrawIntroSpace(target, intro);   // the moon shots (cover the whole screen)
		DrawIntroStorm(target, intro);   // snow streaks
		DrawIntroBars(target, intro);    // cinema bars + storybook line
	}
	bool endingPlaying = IsOutroPlaying(outro) || outro.finished;
	if (endingPlaying)
	{
		DrawOutroSpace(target, outro);   // the stars and the moon at the very end
		DrawOutroBars(target, outro);
	}
	bool hudHidden = (introPlaying && intro.hideHud) || (endingPlaying && (outro.shot == SHOT_NONE || outro.shot >= SHOT_GOODBYE));
	if (!hudHidden) DrawHud(target, hud);
	if (introPlaying) DrawIntroScreen(target, intro);
	if (IsOutroPlaying(outro) || outro.finished) DrawOutroScreen(target, outro);
	DrawTextFx(target, false);   // the animated words placed on the screen (intro)
	if (!endingPlaying && !introPlaying)   // no prompts during the cutscenes
	{
		bool saying = sayTime < sayLength && !dialogue.active;
		if (saying) DrawSpeechBox(target, sayLine, sayTime, min(1.f, (sayLength - sayTime) / 0.3f), HEIGHT - 8.f);
		else DrawInteractionUI(target, player, env, dialogue);
	}
	DrawControlsPanel(target, howToPlay, game.uiFont, game.titleFont);
}
