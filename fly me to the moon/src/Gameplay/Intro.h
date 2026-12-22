#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <cmath>
#include <algorithm>
#include "../../Environment.h"   // the team's levels: the crashed ship, the Level 1 ice wave
#include "../Core/Game.h"
#include "../UI/Hud.h"
#include "../UI/SpaceScene.h"   // the moon, the stars, the prince at home
#include "../UI/SpeechBox.h"    // what the prince says
#include "WordMoments.h"   // VROOM / HUH? / FROZEN! words

using namespace sf;
using namespace std;

// ==========================================
// INTRO: "The Crash", the opening cutscene (design: Wiki/90 Development/Intro Shot List)
// ==========================================
// Plays every time Start is pressed:
//   the moon -> the ship flies off -> a storm -> it crashes at the start of Level 1 -> the 3 parts fly away
//   -> zoom out (tiny in a giant world) -> glowing eyes in the snow -> the ice wave comes:
//   SLOW MOTION + GREY: "PRESS SPACE TO JUMP OUT!"  In time = he escapes, a calm moment to look around
//   (until he walks past the first lantern, HUNT_STARTS_AFTER_X), then the giant starts the hunt. Too late = frozen, try again.
// Only art that already exists is used; everything else is camera work and code.
// Esc skips it. Included only by GameScreen.cpp (header-only on purpose: no project file changes needed).

// ==========================================
// SETTINGS
// ==========================================

// The storybook lines (a voice-over may be recorded for these later: keep them short)
const int INTRO_LINE_COUNT = 3;
const char* const INTRO_LINES[INTRO_LINE_COUNT] =
{
	"ON A LITTLE MOON LIVED A TINY PRINCE...",
	"...WHO LOVED TO EXPLORE THE STARS.",
	"BUT ONE NIGHT, A STORM CAUGHT HIS SHIP!",
};

// The narrator (voice-over, recorded with Gemini Live). Files: assets/audio/narration/<folder>/line1..3.mp3
// Change narratorChoice to hear another one: 0 epic trailer, 1 British documentary, 2 fairy-tale teller,
// 3 the prince himself, 4 the Moon, -1 = no voice (text only). The subtitles follow the narrator.
struct NarratorOption
{
	const char* folder;
	const char* lines[INTRO_LINE_COUNT];
};
const int NARRATOR_COUNT = 5;
const NarratorOption NARRATORS[NARRATOR_COUNT] =
{
	{ "epic_trailer", { "ON A LITTLE MOON LIVED A TINY PRINCE...", "...WHO LOVED TO EXPLORE THE STARS.", "BUT ONE NIGHT, A STORM CAUGHT HIS SHIP!" } },
	{ "documentary",  { "ON A LITTLE MOON LIVED A TINY PRINCE...", "...WHO LOVED TO EXPLORE THE STARS.", "BUT ONE NIGHT, A STORM CAUGHT HIS SHIP!" } },
	{ "fairytale",    { "ON A LITTLE MOON LIVED A TINY PRINCE...", "...WHO LOVED TO EXPLORE THE STARS.", "BUT ONE NIGHT, A STORM CAUGHT HIS SHIP!" } },
	{ "prince",       { "I LIVED ON A LITTLE MOON... A TINY PRINCE. THAT'S ME!", "AND I LOVED TO EXPLORE THE STARS.", "BUT ONE NIGHT... A STORM CAUGHT MY SHIP!" } },
	{ "moon",         { "ON A LITTLE MOON LIVED A TINY PRINCE...", "...WHO LOVED TO EXPLORE THE STARS.", "BUT ONE NIGHT, A STORM CAUGHT HIS SHIP!" } },
};
static int narratorChoice = 0;           // <- which narrator plays (see above). The team chose 0, the epic trailer.
const float NARRATION_MUSIC_VOLUME = 30; // the menu song gets quieter while the narrator speaks

// After the crash the prince gets a calm moment to look around before the giant starts the hunt
const float HUNT_STARTS_AFTER_X = 420.f;   // the hunt starts when he walks past the first lantern (x 300) by this much
const float HUNT_DELAY = 3.5f;           // seconds (team feedback: 2 to 5)

const float JUMP_WINDOW = 3.0f;          // real seconds to press Space before the wave hits
const float SLOW_MOTION = 0.15f;         // world speed while waiting for the jump (1 = normal)
const float INTRO_BAR_HEIGHT = 70;       // black cinema bars, screen pixels

// Pacing (seconds). Every narrated shot: a breath (LINE_LEAD), the voice line, a breath (LINE_TAIL).
const float LINE_LEAD[INTRO_LINE_COUNT] = { 1.0f, 0.4f, 0.5f };
const float LINE_TAIL = 0.6f;
const float FADE_TIME = 0.45f;           // from black at the start, and through black from space to the storm
const float HOME_TIME = 4.6f;            // shortest length of the 3 narrated shots (they grow with the voice)
const float EXPLORE_TIME = 3.6f;
const float STORM_TIME = 4.2f;
const float FALL_TIME = 1.5f;
const float IMPACT_TIME = 1.2f;
const float PARTS_TIME = 3.2f;
const float ZOOM_TIME = 3.2f;
const float EYES_TIME = 3.4f;
const float EYES_OPEN_AT = 1.9f;         // the prince asks first, then the eyes answer
const float FROZEN_TIME = 1.4f;
const float JUMP_OUT_TIME = 0.7f;

// ==========================================
// DATA
// ==========================================

enum IntroShot { INTRO_NONE, INTRO_HOME, INTRO_EXPLORE, INTRO_STORM, INTRO_FALL, INTRO_IMPACT, INTRO_PARTS,
	INTRO_ZOOM, INTRO_EYES, INTRO_JUMP, INTRO_FROZEN, INTRO_JUMP_OUT };

const int SMOKE_LENGTH = 60;

struct Intro
{
	IntroShot shot = INTRO_NONE;
	float shotTime = 0;
	float time = 0;
	float worldTime = 0;         // slows down with the slow motion (for smoke, sparkles...)
	bool spacePressed = false;
	bool finished = false;

	// The ship: the crashed one in the level, and the flying one we draw ourselves
	int wreckIndex = -1;
	Vector2f wreckFeet;
	Vector2f hiddenWreckPos;     // the crashed ship is moved out of sight until the crash
	Vector2f shipPos;            // flying ship (its base), world
	float shipAngle = 0;
	bool shipVisible = false;
	Vector2f fallFrom;

	// The prince (top-left of his box, like the player)
	Vector2f princePos;
	bool princeVisible = false;
	bool princeGrounded = true;

	// Camera (the intro drives GameScreen's camera while it plays)
	Vector2f cameraCenter = { 533, 300 };
	float viewHeight = 600;
	Vector2f cameraFrom;
	float viewHeightFrom = 600;
	float shake = 0;
	float shakeStrength = 6;

	// Screen effects
	float letterbox = 0;
	float flash = 0;             // white flash after the impact
	float frost = 0;             // white-blue flash when frozen
	float gray = 0;              // 0 = colour, 1 = grey (slow motion)
	float timeScale = 1;         // world speed
	bool hideHud = true;
	float jumpTimeLeft = 0;
	int tries = 0;
	string levelName;
	float lineShotTime[INTRO_LINE_COUNT] = { HOME_TIME, EXPLORE_TIME, STORM_TIME };   // the narrated shots' lengths
	bool linePlayed = false;     // the voice line of this shot has started
	float savedMusicVolume = -1;

	// The calm moment after the intro, before the hunt
	float huntDelay = 0;
	bool calmWordShown = false;
	bool vroomShown = false;     // VROOM behind the ship in space (once per intro)
	float savedTrigger = 0;
	bool restoreTrigger = false;

	// One-shot audio flags for intro cutscene cues
	bool partsDropSoundPlayed = false;
	bool partsLostSoundPlayed = false;
	bool monsterAppeared = false;

	// Smoke trail behind the falling ship
	Vector2f smoke[SMOKE_LENGTH];
	int smokeCount = 0;
	float smokeTimer = 0;
};

// ==========================================
// SMALL HELPERS
// ==========================================

static float IntroEase(float t)   // smooth start and stop, t in 0..1
{
	t = clamp(t, 0.f, 1.f);
	return t * t * (3 - 2 * t);
}

static Vector2f IntroLerp(Vector2f a, Vector2f b, float t)
{
	return a + (b - a) * t;
}

static float IntroViewWidth(float viewHeight)
{
	return viewHeight * WIDTH / HEIGHT;
}

// A repeatable "random" number between 0 and 1 (same input = same output)
static float IntroHash(int n)
{
	float s = sin(n * 12.9898f) * 43758.5453f;
	return s - floor(s);
}

// ---- Narration (voice-over) ----
static SoundBuffer narrationBuffers[INTRO_LINE_COUNT];
static optional<Sound> narrationSounds[INTRO_LINE_COUNT];
static int loadedNarrator = -2;

static void LoadNarration()
{
	if (loadedNarrator == narratorChoice) return;
	loadedNarrator = narratorChoice;
	for (int i = 0; i < INTRO_LINE_COUNT; i++)
	{
		narrationSounds[i].reset();
		if (narratorChoice < 0 || narratorChoice >= NARRATOR_COUNT) continue;
		string path = string("assets/audio/narration/") + NARRATORS[narratorChoice].folder + "/line" + to_string(i + 1) + ".mp3";
		if (narrationBuffers[i].loadFromFile(path))
			narrationSounds[i].emplace(narrationBuffers[i]);
	}
}

static const char* IntroLine(int line)
{
	if (narratorChoice >= 0 && narratorChoice < NARRATOR_COUNT) return NARRATORS[narratorChoice].lines[line];
	return INTRO_LINES[line];
}

static void StopNarration()
{
	for (int i = 0; i < INTRO_LINE_COUNT; i++)
		if (narrationSounds[i].has_value()) narrationSounds[i]->stop();
}

static void RestoreMusicVolume(Intro& intro)
{
	if (intro.savedMusicVolume >= 0) game.audio.targetBeginSongVol = intro.savedMusicVolume;
	intro.savedMusicVolume = -1;
}

static void StartIntroShot(Intro& intro, IntroShot shot)
{
	intro.shot = shot;
	intro.shotTime = 0;
	intro.cameraFrom = intro.cameraCenter;
	intro.viewHeightFrom = intro.viewHeight;

	intro.linePlayed = false;   // (the voice starts after a breath, see UpdateIntro)
	if (shot == INTRO_STORM)
		StartAlarmSound(game.audio);
	if (shot == INTRO_FALL)
		PlayShipBreakingSound(game.audio);
	if (shot == INTRO_PARTS)
		RestoreMusicVolume(intro);
}

static void MoveIntroCamera(Intro& intro, Vector2f target, float height, float t)
{
	intro.cameraCenter = IntroLerp(intro.cameraFrom, target, IntroEase(t));
	intro.viewHeight = intro.viewHeightFrom + (height - intro.viewHeightFrom) * IntroEase(t);
}

// The camera never shows past the world's left edge (the crash site is right next to it)
static Vector2f ClampedIntroCenter(const Intro& intro)
{
	Vector2f c = intro.cameraCenter;
	c.x = max(c.x, IntroViewWidth(intro.viewHeight) / 2);
	return c;
}

// World position -> screen pixel, with the intro's camera
static Vector2f IntroWorldToScreen(const Intro& intro, Vector2f world)
{
	Vector2f c = ClampedIntroCenter(intro);
	Vector2f topLeft = { c.x - IntroViewWidth(intro.viewHeight) / 2, c.y - intro.viewHeight / 2 };
	return (world - topLeft) * (HEIGHT / intro.viewHeight);
}

// The Level 1 ice wave (the first chase wall that isn't the Level 3 beast)
static ChaseWall* FindIceWave(LevelEnvironment& env)
{
	for (ChaseWall& c : env.chasers)
		if (!c.isBeast) return &c;
	return nullptr;
}

static void ResetIceWave(LevelEnvironment& env)
{
	ChaseWall* wave = FindIceWave(env);
	if (wave) { wave->active = false; wave->x = wave->startX; }
}

// ==========================================
// START / END
// ==========================================

static bool IsIntroPlaying(const Intro& intro)
{
	return intro.shot != INTRO_NONE;
}

static void ResetIntro(Intro& intro)
{
	intro = Intro();
}

// Call right after Level 1 is loaded. levelName = the HUD title to show in the zoom-out shot.
static void StartIntro(Intro& intro, LevelEnvironment& env, const string& levelName)
{
	intro = Intro();
	intro.levelName = levelName;
	game.levelName = "";   // the level title fades in later, during the zoom-out
	for (int i = 0; i < PART_COUNT; i++) game.collectedParts[i] = false;

	// Hide the crashed ship until the crash (moved out of sight, put back at the impact)
	for (int i = 0; i < (int)env.decor.size(); i++)
		if (env.decor[i].type == DecorType::CrashedShip) { intro.wreckIndex = i; break; }
	if (intro.wreckIndex >= 0)
	{
		intro.wreckFeet = env.decor[intro.wreckIndex].position;
		intro.hiddenWreckPos = intro.wreckFeet;
		env.decor[intro.wreckIndex].position.y += 5000;
	}
	else intro.wreckFeet = { 150, 500 };

	intro.princePos = { intro.wreckFeet.x - PRINCE_W / 2, intro.wreckFeet.y - PRINCE_H - 5 };

	// Narration: each narrated shot lasts at least as long as its voice line (plus a breath)
	LoadNarration();
	for (int i = 0; i < INTRO_LINE_COUNT; i++)
		if (narrationSounds[i].has_value())
			intro.lineShotTime[i] = max(intro.lineShotTime[i], LINE_LEAD[i] + narrationBuffers[i].getDuration().asSeconds() + LINE_TAIL);
	if (narrationSounds[0].has_value())
	{
		intro.savedMusicVolume = game.audio.targetBeginSongVol;
		game.audio.targetBeginSongVol = NARRATION_MUSIC_VOLUME;
	}
	intro.vroomShown = false;
	StopIntroSfx(game.audio);
	StartIntroShot(intro, INTRO_HOME);
}

// Puts the level back the way it was (crashed ship in place). Also used when Esc skips.
static void EndIntro(Intro& intro, LevelEnvironment& env)
{
	if (intro.wreckIndex >= 0) env.decor[intro.wreckIndex].position = intro.hiddenWreckPos;
	intro.shot = INTRO_NONE;
	intro.finished = true;
	intro.timeScale = 1;
	intro.gray = 0;
	game.levelName = intro.levelName;
	StopNarration();
	StopIntroSfx(game.audio);
	RestoreMusicVolume(intro);

	// The giant lost him in the storm: the wave is gone, and the hunt starts after a calm moment
	ChaseWall* wave = FindIceWave(env);
	if (wave)
	{
		wave->active = false;
		wave->x = wave->startX;
		intro.savedTrigger = wave->triggerX;
		wave->triggerX = 1e9f;   // can't start yet (see UpdateCalmBeforeHunt)
		intro.restoreTrigger = false;
		intro.huntDelay = HUNT_DELAY;
		intro.calmWordShown = false;
	}
}

// Call every fixed step during normal play: the calm moment after the intro, then the giant starts the hunt
static void UpdateCalmBeforeHunt(Intro& intro, LevelEnvironment& env, const FloatRect& prince, float dt)
{
	ChaseWall* wave = FindIceWave(env);
	if (!wave) return;
	if (intro.huntDelay > 0)
	{
		if (!intro.calmWordShown)
		{
			WordHuh(prince);   // a small HUH? over his head
			intro.calmWordShown = true;
		}
		// The giant waits until he walks on past the first lantern, so there is time to read at the ship
		if (prince.position.x + prince.size.x / 2 > HUNT_STARTS_AFTER_X)
			intro.huntDelay = 0;
		if (intro.huntDelay <= 0)
		{
			wave->triggerX = -1e9f;   // start right now, wherever the prince is (the giant roars: "RUN!")
			intro.restoreTrigger = true;
		}
	}
	else if (intro.restoreTrigger && wave->active)
	{
		wave->triggerX = intro.savedTrigger;   // back to normal (used again after a respawn)
		intro.restoreTrigger = false;
	}
}

// ==========================================
// UPDATE (one call per fixed step while the intro plays; dt is real time)
// ==========================================

// Space shots (screen pixels): the prince stands on his moon next to the ship, hops in, lifts off and flies away
const Vector2f HOME_MOON = { 880, 500 };
const float HOME_MOON_RADIUS = 215;
const float BOARD_AT = 2.7f;             // the prince hops into the ship
const float LIFT_AT = 3.4f;              // the ship leaves the ground

static Vector2f ParkedShip()
{
	return { HOME_MOON.x - 112, HOME_MOON.y - 226 };
}

// The centre of the ship
static Vector2f IntroSpaceShip(const Intro& intro, float& angle)
{
	const Vector2f CRUISE = { 540, 215 };
	float t = intro.shotTime;
	if (intro.shot == INTRO_HOME)
	{
		float k = IntroEase((t - LIFT_AT) / (intro.lineShotTime[0] - LIFT_AT));
		Vector2f ship = IntroLerp(ParkedShip(), CRUISE, k);
		ship.y -= sin(k * 3.14159f) * 70;
		angle = -11 * sin(min(1.f, k * 1.2f) * 3.14159f * 0.5f);
		if (t < LIFT_AT && t > BOARD_AT + 0.4f) ship.x += sin(t * 60) * 1.5f;   // the engine shakes it
		return ship;
	}
	// The stars rush by while the ship stays in the picture, then it darts off to the left
	float k = t / intro.lineShotTime[1];
	float away = clamp((k - 0.74f) / 0.26f, 0.f, 1.f);
	angle = -11 + sin(t * 2.2f) * 4 - away * 6;
	return { CRUISE.x + IntroEase(k / 0.6f) * 110 - away * away * 960, CRUISE.y + sin(t * 1.9f) * 34 + IntroEase(k) * 60 };
}

static void UpdateIntro(Intro& intro, LevelEnvironment& env, Hud& hud, float dt)
{
	intro.time += dt;
	intro.shotTime += dt;
	intro.worldTime += dt * intro.timeScale;
	intro.shake = max(0.f, intro.shake - dt);
	intro.flash = max(0.f, intro.flash - dt * 2.0f);
	intro.letterbox = min(1.f, intro.letterbox + dt / 0.6f);
	float t = intro.shotTime;

	// The narrator speaks after a short breath
	int line = (intro.shot == INTRO_HOME) ? 0 : (intro.shot == INTRO_EXPLORE) ? 1 : (intro.shot == INTRO_STORM) ? 2 : -1;
	if (line >= 0 && !intro.linePlayed && t >= LINE_LEAD[line])
	{
		if (narrationSounds[line].has_value()) narrationSounds[line]->play();
		intro.linePlayed = true;
	}
	if (intro.shot == INTRO_HOME && t >= BOARD_AT + 0.4f && t - dt < BOARD_AT + 0.4f)
		PlayShipSound2(game.audio);

	Vector2f wreckTop = { intro.wreckFeet.x, intro.wreckFeet.y - 30 };

	// Out among the stars, once the moon has slid away: VROOM pours out of the exhaust onto empty space
	if (intro.shot == INTRO_EXPLORE && !intro.vroomShown && t >= intro.lineShotTime[1] * 0.42f)
	{
		float angle = 0;
		WordIntroVroom(IntroSpaceShip(intro, angle));
		intro.vroomShown = true;
	}

	if (intro.shot == INTRO_HOME && t >= intro.lineShotTime[0]) StartIntroShot(intro, INTRO_EXPLORE);
	else if (intro.shot == INTRO_EXPLORE && t >= intro.lineShotTime[1])
	{
		// Cut to the ice planet's sky, high above the crash site
		intro.cameraCenter = { intro.wreckFeet.x + 500, 170 };
		intro.viewHeight = 600;
		intro.shipPos = { intro.wreckFeet.x + 1150, -10 };
		intro.shipVisible = true;
		StartIntroShot(intro, INTRO_STORM);
	}
	else if (intro.shot == INTRO_STORM)
	{
		// Shoved around by the wind, sputtering smoke; the camera shakes like it's handheld
		float k = t / intro.lineShotTime[2];
		intro.shipPos = { intro.wreckFeet.x + 1150 - k * 600 + sin(t * 7) * 30, -10 + k * 90 + sin(t * 11) * 18 };
		intro.shipAngle = sin(t * 9) * 12;
		intro.shake = 0.15f;
		intro.shakeStrength = 5;
		MoveIntroCamera(intro, { intro.wreckFeet.x + 560, 190 }, 600, k);
		if (t >= intro.lineShotTime[2])
		{
			intro.fallFrom = intro.shipPos;
			StartIntroShot(intro, INTRO_FALL);
		}
	}
	else if (intro.shot == INTRO_FALL)
	{
		// Spinning down, faster and faster, the camera chasing it
		float k = t / FALL_TIME;
		float drop = k * k;
		intro.shipPos = IntroLerp(intro.fallFrom, { intro.wreckFeet.x, intro.wreckFeet.y - 10 }, drop);
		intro.shipPos.x += sin(k * 3.14159f) * 120;
		intro.shipAngle = -40 - k * 300;
		MoveIntroCamera(intro, { intro.wreckFeet.x + 260, 330 }, 600, k * 1.2f);
		if (t >= FALL_TIME)
		{
			// IMPACT: the flying ship becomes the crashed ship of the level
			intro.shipVisible = false;
			if (intro.wreckIndex >= 0) env.decor[intro.wreckIndex].position = intro.hiddenWreckPos;
			intro.shake = 0.6f;
			intro.shakeStrength = 14;
			intro.flash = 1;
			StopAlarmSound(game.audio);
			PlayCrashSound(game.audio);
			StartIntroShot(intro, INTRO_IMPACT);
		}
	}
	else if (intro.shot == INTRO_IMPACT && t >= IMPACT_TIME)   // (a moment of stillness after the flash)
	{
		intro.hideHud = false;   // the 3 empty part slots appear (they show the goal: find the 3 parts)
		StartIntroShot(intro, INTRO_PARTS);
	}
	else if (intro.shot == INTRO_PARTS)
	{
		// The 3 parts pop out at 0.20s, 0.65s, 1.10s and finish flying away at 2.70s (final piece)
		if (t >= 0.20f && !intro.partsLostSoundPlayed)
		{
			PlayPartGettingLostSound(game.audio);
			intro.partsLostSoundPlayed = true;
		}
		float dropStart = max(0.20f, 2.70f - GetShipPartDroppedDuration(game.audio));
		if (t >= dropStart && !intro.partsDropSoundPlayed)
		{
			PlayShipPartDroppedSound(game.audio);
			intro.partsDropSoundPlayed = true;
		}

		// The 3 parts fly off to the right (drawn in DrawIntroScreen); the camera follows them
		MoveIntroCamera(intro, { intro.wreckFeet.x + 700, 240 }, 600, t / PARTS_TIME);
		if (t >= PARTS_TIME) StartIntroShot(intro, INTRO_ZOOM);
	}
	else if (intro.shot == INTRO_ZOOM)
	{
		// Tiny in a giant world: a slow, big zoom-out; the level title fades in
		if (game.levelName.empty() && t > 0.6f) game.levelName = intro.levelName;
		float height = 1050;
		MoveIntroCamera(intro, { intro.wreckFeet.x + 650, 700 - height / 2 }, height, t / ZOOM_TIME);
		if (t >= ZOOM_TIME) StartIntroShot(intro, INTRO_EYES);
	}
	else if (intro.shot == INTRO_EYES)
	{
		// Drift to the dark left edge: two huge eyes open. A low rumble.
		MoveIntroCamera(intro, { intro.wreckFeet.x + 250, 330 }, 560, t / 1.4f);
		if (t > EYES_OPEN_AT)
		{
			intro.shake = 0.1f;
			intro.shakeStrength = 3;
			if (!intro.monsterAppeared)
			{
				PlayMonsterAppearanceSound(game.audio);
				intro.monsterAppeared = true;
			}
		}
		if (t >= EYES_TIME)
		{
			StartIntroShot(intro, INTRO_JUMP);
			intro.jumpTimeLeft = JUMP_WINDOW;
			intro.spacePressed = false;
			ChaseWall* wave = FindIceWave(env);   // the giant's ice wave rolls in from the left
			if (wave) { wave->active = true; wave->x = intro.wreckFeet.x - 70; }
		}
	}
	else if (intro.shot == INTRO_JUMP)
	{
		// SLOW MOTION + GREY: jump out before the wave hits the wreck
		intro.timeScale += (SLOW_MOTION - intro.timeScale) * min(1.f, dt * 8);
		intro.gray = min(1.f, intro.gray + dt * 3);
		intro.jumpTimeLeft -= dt;
		MoveIntroCamera(intro, { intro.wreckFeet.x + 120, 360 }, 480, t / 1.5f);
		if (intro.spacePressed)
		{
			// In time! Colour and speed snap back, the prince bursts out of the hatch
			intro.timeScale = 1;
			intro.flash = 0.35f;
			intro.princeVisible = true;
			intro.princeGrounded = false;
			PlayJumpSound(game.audio);
			StartIntroShot(intro, INTRO_JUMP_OUT);
		}
		else if (intro.jumpTimeLeft <= 0)
		{
			// Too late: frozen inside the wreck
			intro.frost = 1;
			intro.shake = 0.4f;
			intro.shakeStrength = 8;
			PlayIceDmgSound(game.audio);
			WordFrozen();   // stiff letters over the ice flash
			StartIntroShot(intro, INTRO_FROZEN);
		}
	}
	else if (intro.shot == INTRO_FROZEN)
	{
		intro.gray = max(0.f, intro.gray - dt);
		intro.frost = max(0.f, 1 - t / FROZEN_TIME);
		if (t >= FROZEN_TIME)
		{
			// Try again from the start of the moment
			intro.tries++;
			ResetIceWave(env);
			intro.timeScale = 1;
			intro.shotTime = 0;
			intro.shot = INTRO_EYES;
			intro.shotTime = EYES_TIME;   // straight back to the jump moment
		}
	}
	else if (intro.shot == INTRO_JUMP_OUT)
	{
		// The prince arcs out of the hatch and lands next to the wreck
		intro.gray = max(0.f, intro.gray - dt * 4);
		float k = min(1.f, t / JUMP_OUT_TIME);
		Vector2f from = { wreckTop.x - PRINCE_W / 2, wreckTop.y - PRINCE_H - 15 };
		Vector2f to = { intro.wreckFeet.x + 95, intro.wreckFeet.y - PRINCE_H - 5 };
		intro.princePos = IntroLerp(from, to, k);
		intro.princePos.y -= sin(k * 3.14159f) * 90;
		if (k >= 1 && !intro.princeGrounded)
		{
			intro.princeGrounded = true;
			PlayLandSound(game.audio, false);
		}
		ChaseWall* wave = FindIceWave(env);   // the giant loses him in the storm and pulls back
		if (wave && wave->active) wave->x -= 900 * dt;
		if (t >= JUMP_OUT_TIME + 0.15f)
		{
			EndIntro(intro, env);   // control to the player; the hunt starts after a calm moment
			return;
		}
	}

	// Smoke behind the storm-hit, falling ship
	intro.smokeTimer += dt;
	bool smoking = intro.shipVisible && (intro.shot == INTRO_STORM || intro.shot == INTRO_FALL);
	if (smoking && intro.smokeTimer > 0.02f)
	{
		intro.smokeTimer = 0;
		for (int i = SMOKE_LENGTH - 1; i > 0; i--) intro.smoke[i] = intro.smoke[i - 1];
		intro.smoke[0] = intro.shipPos + Vector2f(30, -55);
		intro.smokeCount = min(intro.smokeCount + 1, SMOKE_LENGTH);
	}
	if (!smoking && intro.smokeTimer > 0.04f) { intro.smokeTimer = 0; intro.smokeCount = max(0, intro.smokeCount - 1); }
}

// The camera for this frame (with shake)
static View GetIntroCamera(const Intro& intro)
{
	Vector2f shake = { 0, 0 };
	if (intro.shake > 0)
	{
		float s = intro.shakeStrength * min(1.f, intro.shake / 0.3f);
		shake = { sin(intro.time * 61) * s, cos(intro.time * 47) * s * 0.7f };
	}
	return View(ClampedIntroCenter(intro) + shake, { IntroViewWidth(intro.viewHeight), intro.viewHeight });
}

// ==========================================
// DRAWING
// ==========================================

// The flying ship, turned by an angle (drawn once into a small picture, then rotated)
static void DrawFlyingShip(RenderTarget& target, Vector2f base, float angle, float scale, float time)
{
	static RenderTexture shipLayer;
	static bool ready = false;
	if (!ready) ready = shipLayer.resize({ 240, 180 });
	if (!ready) return;
	shipLayer.clear(Color::Transparent);
	DrawShipSprite(shipLayer, { 120, 150 }, false, time);
	shipLayer.display();

	Sprite ship(shipLayer.getTexture());
	ship.setOrigin({ 120, 105 });
	ship.setPosition({ base.x, base.y - 45 * scale });
	ship.setRotation(degrees(angle));
	ship.setScale({ scale, scale });
	target.draw(ship);
}

// In the world (camera view): the flying ship, smoke, the crash snow burst, the eyes
static void DrawIntroWorld(RenderTarget& target, const Intro& intro, const View& camera)
{
	// Smoke trail
	for (int i = 0; i < intro.smokeCount; i++)
	{
		float age = i / (float)SMOKE_LENGTH;
		CircleShape puff(8 + age * 26);
		puff.setOrigin({ puff.getRadius(), puff.getRadius() });
		puff.setPosition(intro.smoke[i] + Vector2f(0, -age * 30));
		puff.setFillColor(Color(70, 75, 90, (uint8_t)(170 * (1 - age))));
		target.draw(puff);
	}

	if (intro.shipVisible)
		DrawFlyingShip(target, intro.shipPos, intro.shipAngle, 1, intro.worldTime);

	// Snow burst at the impact
	if (intro.shot == INTRO_IMPACT || (intro.shot == INTRO_PARTS && intro.shotTime < 0.5f))
	{
		float k = (intro.shot == INTRO_IMPACT) ? intro.shotTime : IMPACT_TIME + intro.shotTime;
		for (int i = 0; i < 26; i++)
		{
			float ang = 3.14159f + i * 3.14159f / 25;   // the upper half
			float d = 30 + k * 260 * (0.6f + IntroHash(i) * 0.6f);
			Vector2f p = { intro.wreckFeet.x + cos(ang) * d, intro.wreckFeet.y - 10 + sin(ang) * d * 0.6f + k * k * 160 };
			CircleShape flake(5 + IntroHash(i * 3) * 6);
			flake.setOrigin({ flake.getRadius(), flake.getRadius() });
			flake.setPosition(p);
			flake.setFillColor(Color(245, 250, 255, (uint8_t)(230 * max(0.f, 1 - k / 1.6f))));
			target.draw(flake);
		}
	}

	// The giant's eyes in the dark storm at the left edge of the screen (only in their own shot:
	// in the jump moment the giant itself arrives)
	if (intro.shot == INTRO_EYES)
	{
		float left = camera.getCenter().x - camera.getSize().x / 2;
		float dark = IntroEase(intro.shotTime / 1.6f);
		VertexArray storm(PrimitiveType::TriangleStrip, 4);
		Color edge(14, 18, 34, (uint8_t)(235 * dark)), fade(14, 18, 34, 0);
		storm[0] = Vertex{ { left, -400 }, edge };
		storm[1] = Vertex{ { left + 380, -400 }, fade };
		storm[2] = Vertex{ { left, 900 }, edge };
		storm[3] = Vertex{ { left + 380, 900 }, fade };
		target.draw(storm);

		float open = IntroEase((intro.shotTime - EYES_OPEN_AT) / 0.35f);
		if (intro.shotTime > EYES_OPEN_AT + 0.75f && intro.shotTime < EYES_OPEN_AT + 0.9f) open = 0.1f;   // a blink
		if (open > 0)
		{
			Vector2f eye = { left + 70, 250 };
			for (int i = 0; i < 2; i++)
			{
				Vector2f e = { eye.x + i * 58, eye.y + i * 4 };
				for (int g = 0; g < 12; g++)   // soft glow (added light)
				{
					CircleShape glow(50.f - g * 3.6f);
					glow.setOrigin({ glow.getRadius(), glow.getRadius() });
					glow.setPosition(e);
					glow.setFillColor(Color((uint8_t)(3 * open), (uint8_t)(11 * open), (uint8_t)(19 * open)));
					target.draw(glow, BlendAdd);
				}
				CircleShape iris(14);
				iris.setOrigin({ 14, 14 });
				iris.setScale({ 1, open });
				iris.setPosition(e);
				iris.setFillColor(Color(110, 210, 255));
				target.draw(iris);
				RectangleShape brow({ 40, 7 });
				brow.setOrigin({ 20, 3.5f });
				brow.setPosition({ e.x, e.y - 22 });
				brow.setRotation(degrees(i == 0 ? 18.f : -18.f));
				brow.setFillColor(Color(25, 30, 50));
				target.draw(brow);
			}
		}
	}
}

// The first two shots happen in space: drawn over the whole screen (screen pixels)
static void DrawIntroSpace(RenderTarget& target, const Intro& intro)
{
	if (intro.shot != INTRO_HOME && intro.shot != INTRO_EXPLORE) return;
	bool explore = intro.shot == INTRO_EXPLORE;
	float t = intro.shotTime;

	DrawSpaceSky(target, intro.time, explore ? t * t * 60 + t * 200 : 0);

	// The moon: home (slides away while exploring)
	Vector2f moon = HOME_MOON + Vector2f(explore ? t * t * 90 + t * 60 : 0, explore ? t * 40 : 0);
	DrawHomeMoon(target, moon, HOME_MOON_RADIUS, intro.time);

	// The prince at home: looks at the stars, then hops into the ship
	float angle = 0;
	Vector2f ship = IntroSpaceShip(intro, angle);
	if (!explore && t < BOARD_AT + 0.4f)
	{
		float hop = clamp((t - BOARD_AT) / 0.4f, 0.f, 1.f);
		Vector2f feet = IntroLerp({ HOME_MOON.x + 34, HOME_MOON.y - HOME_MOON_RADIUS + 9 }, ParkedShip() + Vector2f(0, -12), hop);
		feet.y -= sin(hop * 3.14159f) * 70;
		DrawPrincePicture(target, feet, 112 * (1 - 0.45f * hop), intro.time, hop > 0, true, 1 - max(0.f, hop - 0.7f) / 0.3f);
	}
	float thrust = (explore || t > BOARD_AT + 0.4f) ? 1.f : 0.f;
	DrawShipPicture(target, ship, explore ? 150.f : 156.f, angle, intro.time, thrust);
}

// Storm: snow streaks blowing sideways and a dark tint (screen pixels)
static void DrawIntroStorm(RenderTarget& target, const Intro& intro)
{
	if (intro.shot != INTRO_STORM && intro.shot != INTRO_FALL) return;
	float strength = (intro.shot == INTRO_STORM) ? min(1.f, intro.shotTime / 0.5f) : max(0.f, 1 - intro.shotTime / FALL_TIME);
	RectangleShape tint({ (float)WIDTH, (float)HEIGHT });
	tint.setFillColor(Color(20, 26, 45, (uint8_t)(120 * strength)));
	target.draw(tint);
	for (int i = 0; i < 160; i++)
	{
		float speed = 900 + IntroHash(i) * 700;
		float x = fmod(IntroHash(i * 3) * (WIDTH + 400) - intro.time * speed, (float)(WIDTH + 400));
		if (x < 0) x += WIDTH + 400;
		float y = fmod(IntroHash(i * 5) * HEIGHT + intro.time * speed * 0.35f, (float)HEIGHT);
		RectangleShape streak({ 26 + IntroHash(i * 7) * 30, 2 });
		streak.setPosition({ x - 200, y });
		streak.setRotation(degrees(-20));
		streak.setFillColor(Color(235, 245, 255, (uint8_t)(170 * strength)));
		target.draw(streak);
	}
}

// Black cinema bars + the storybook line (screen pixels). Drawn before the HUD.
static void DrawIntroBars(RenderTarget& target, const Intro& intro)
{
	float bar = INTRO_BAR_HEIGHT * IntroEase(intro.letterbox);
	RectangleShape top({ (float)WIDTH, bar });
	top.setFillColor(Color::Black);
	target.draw(top);
	RectangleShape bottom = top;
	bottom.setPosition({ 0, HEIGHT - bar });
	target.draw(bottom);

	// How to skip (bottom-right, inside the bar)
	if (bar > 30 && intro.time > 1.5f)
	{
		Text skip = MakeCenteredText(game.uiFont, "ESC  SKIP", 16, { WIDTH - 70.f, HEIGHT - bar / 2 }, Color(200, 205, 220, 150));
		target.draw(skip);
	}

	// Which storybook line is showing (fades in and out with its shot)
	int line = -1;
	float shotLength = 1;
	if (intro.shot == INTRO_HOME) line = 0;
	if (intro.shot == INTRO_EXPLORE) line = 1;
	if (intro.shot == INTRO_STORM) line = 2;
	if (line >= 0) shotLength = intro.lineShotTime[line];
	if (line < 0) return;
	float a = clamp((intro.shotTime - LINE_LEAD[line] + 0.15f) / 0.5f, 0.f, 1.f) * min(1.f, (shotLength - intro.shotTime) / 0.4f);
	Text text(game.uiFont, IntroLine(line), 30);
	FloatRect b = text.getLocalBounds();
	text.setOrigin(b.position + b.size / 2.f);
	text.setPosition({ WIDTH / 2.f, HEIGHT - 105.f });
	text.setFillColor(Color(246, 240, 225, (uint8_t)(255 * max(0.f, a))));
	text.setOutlineThickness(3);
	text.setOutlineColor(Color(10, 12, 25, (uint8_t)(220 * max(0.f, a))));
	target.draw(text);
}

// A dark band along one screen edge that fades towards the middle (a, b = the edge; c, d = the inner side)
static void AddEdgeBand(VertexArray& edges, Vector2f a, Vector2f b, Vector2f c, Vector2f d, Color edgeColor, Color innerColor)
{
	edges.append(Vertex{ a, edgeColor }); edges.append(Vertex{ b, edgeColor }); edges.append(Vertex{ c, innerColor });
	edges.append(Vertex{ a, edgeColor }); edges.append(Vertex{ c, innerColor }); edges.append(Vertex{ d, innerColor });
}

// A speech box above the lower cinema bar, from "from" to "to" (seconds of the shot)
static void DrawIntroSpeech(RenderTarget& target, const Intro& intro, const string& line, float from, float to)
{
	float t = intro.shotTime - from;
	if (t < 0 || intro.shotTime > to) return;
	DrawSpeechBox(target, line, t, min(1.f, (to - intro.shotTime) / 0.25f), HEIGHT - INTRO_BAR_HEIGHT - 16);
}

// After the HUD: the parts flying away, the jump prompt + timer, heartbeat edges, flashes (screen pixels)
static void DrawIntroScreen(RenderTarget& target, const Intro& intro)
{
	// The 3 parts pop out of the wreck and fly away over the horizon, to the right
	if (intro.shot == INTRO_PARTS)
	{
		for (int i = 0; i < PART_COUNT; i++)
		{
			float k = (intro.shotTime - 0.2f - i * 0.45f) / 1.6f;
			if (k < 0 || k > 1) continue;
			Vector2f from = { intro.wreckFeet.x, intro.wreckFeet.y - 50 };
			Vector2f to = { intro.wreckFeet.x + 1400 + i * 350, 120.f - i * 60 };
			Vector2f world = IntroLerp(from, to, k);
			world.y -= sin(k * 3.14159f) * 260;
			if (!game.hasPartIcon[i]) continue;
			Sprite icon(game.partIcons[i]);
			Vector2u pt = game.partIcons[i].getSize();
			icon.setOrigin({ pt.x / 2.f, pt.y / 2.f });
			float size = 1.0f - 0.5f * k;
			float fit = 74 * size / max(pt.x, pt.y);
			icon.setScale({ fit, fit });
			icon.setPosition(IntroWorldToScreen(intro, world));
			icon.setRotation(degrees(k * 540));
			target.draw(icon);
			CircleShape glint(30 * size);   // a glint around each part
			glint.setOrigin({ glint.getRadius(), glint.getRadius() });
			glint.setPosition(icon.getPosition());
			glint.setFillColor(Color(60, 50, 20));
			target.draw(glint, BlendAdd);
		}
	}

	// Jump moment: heartbeat edges, the prompt and a shrinking timer bar
	if (intro.shot == INTRO_JUMP)
	{
		float beat = 0.5f + 0.5f * sin(intro.time * 9);
		uint8_t edge = (uint8_t)(120 + 80 * beat);
		VertexArray edges(PrimitiveType::Triangles);
		const float E = 160;
		Color dark(10, 8, 20, edge), clear(10, 8, 20, 0);
		float W = (float)WIDTH, H = (float)HEIGHT;
		AddEdgeBand(edges, { 0, 0 }, { 0, H }, { E, H }, { E, 0 }, dark, clear);           // left
		AddEdgeBand(edges, { W, 0 }, { W, H }, { W - E, H }, { W - E, 0 }, dark, clear);  // right
		AddEdgeBand(edges, { 0, 0 }, { W, 0 }, { W, E }, { 0, E }, dark, clear);           // top
		AddEdgeBand(edges, { 0, H }, { W, H }, { W, H - E }, { 0, H - E }, dark, clear);  // bottom
		target.draw(edges);

		float pop = 1 + 0.06f * beat;
		Text prompt(game.uiFont, "PRESS SPACE TO JUMP OUT!", 46);
		FloatRect b = prompt.getLocalBounds();
		prompt.setOrigin(b.position + b.size / 2.f);
		prompt.setPosition({ WIDTH / 2.f, HEIGHT / 2.f - 150 });
		prompt.setScale({ pop, pop });
		prompt.setFillColor(Color(255, 225, 140));
		prompt.setOutlineThickness(4);
		prompt.setOutlineColor(Color(15, 15, 30));
		target.draw(prompt);

		float left = max(0.f, intro.jumpTimeLeft / JUMP_WINDOW);
		RectangleShape back({ 420, 12 });
		back.setOrigin({ 210, 6 });
		back.setPosition({ WIDTH / 2.f, HEIGHT / 2.f - 100 });
		back.setFillColor(Color(15, 15, 30, 200));
		target.draw(back);
		RectangleShape fill({ 416 * left, 8 });
		fill.setOrigin({ 208, 4 });
		fill.setPosition({ WIDTH / 2.f, HEIGHT / 2.f - 100 });
		fill.setFillColor(left > 0.35f ? Color(255, 200, 90) : Color(255, 90, 70));
		target.draw(fill);
	}

	// Frozen: a white-blue flash (the animated FROZEN! word is a text effect on top)
	if (intro.shot == INTRO_FROZEN)
	{
		RectangleShape ice({ (float)WIDTH, (float)HEIGHT });
		ice.setFillColor(Color(200, 235, 255, (uint8_t)(220 * intro.frost)));
		target.draw(ice);
	}

	// What the prince says (from inside the wreck)
	if (intro.shot == INTRO_PARTS) DrawIntroSpeech(target, intro, "PRINCE|My ship! The parts are flying away!", 0.7f, PARTS_TIME);
	if (intro.shot == INTRO_ZOOM) DrawIntroSpeech(target, intro, "PRINCE|Where am I? Everything here is... GIANT.", 0.3f, ZOOM_TIME);
	if (intro.shot == INTRO_EYES) DrawIntroSpeech(target, intro, "PRINCE|Hello...? Is somebody there?", 0.2f, EYES_OPEN_AT + 0.5f);

	// Fade from black at the start, and through black between space and the storm
	float black = 0;
	if (intro.shot == INTRO_HOME) black = 1 - intro.shotTime / (FADE_TIME * 1.6f);
	if (intro.shot == INTRO_EXPLORE) black = 1 - (intro.lineShotTime[1] - intro.shotTime) / FADE_TIME;
	if (intro.shot == INTRO_STORM) black = 1 - intro.shotTime / FADE_TIME;
	if (black > 0)
	{
		RectangleShape dark({ (float)WIDTH, (float)HEIGHT });
		dark.setFillColor(Color(0, 0, 0, (uint8_t)(255 * min(1.f, black))));
		target.draw(dark);
	}

	// White flash at the impact
	if (intro.flash > 0)
	{
		RectangleShape white({ (float)WIDTH, (float)HEIGHT });
		white.setFillColor(Color(255, 255, 255, (uint8_t)(255 * min(1.f, intro.flash))));
		target.draw(white);
	}
}

// ==========================================
// GREY SLOW MOTION (a small shader; a grey veil if shaders aren't available)
// ==========================================

static const char* GRAY_SHADER =
	"uniform sampler2D texture;"
	"uniform float amount;"
	"void main()"
	"{"
	"    vec4 c = texture2D(texture, gl_TexCoord[0].xy);"
	"    float g = dot(c.rgb, vec3(0.299, 0.587, 0.114));"
	"    vec3 grey = vec3(g) * 0.92 + vec3(0.02, 0.03, 0.05);"
	"    gl_FragColor = vec4(mix(c.rgb, grey, amount), c.a);"
	"}";

// Draws the finished picture of the world (sceneTexture) to the screen, greyed by "amount"
static void DrawGreyScene(RenderTarget& target, const RenderTexture& scene, float amount)
{
	static Shader shader;
	static int state = 0;   // 0 = not tried, 1 = works, 2 = not available
	if (state == 0)
		state = (Shader::isAvailable() && shader.loadFromMemory(GRAY_SHADER, Shader::Type::Fragment)) ? 1 : 2;

	Sprite picture(scene.getTexture());
	picture.setScale({ (float)WIDTH / scene.getSize().x, (float)HEIGHT / scene.getSize().y });   // (drawn at window size)
	if (state == 1)
	{
		shader.setUniform("texture", Shader::CurrentTexture);
		shader.setUniform("amount", amount);
		target.draw(picture, &shader);
	}
	else
	{
		target.draw(picture);
		RectangleShape veil({ (float)WIDTH, (float)HEIGHT });
		veil.setFillColor(Color(120, 125, 135, (uint8_t)(150 * amount)));
		target.draw(veil);
	}
}
