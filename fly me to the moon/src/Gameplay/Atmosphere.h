#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include "../../Environment.h"   // the team's levels: zones, lanterns, cave, fire wall, chasers
#include "../Core/Game.h"

using namespace sf;
using namespace std;

// ==========================================
// ATMOSPHERE: the mood of each place, and the small things that make the world feel alive
// ==========================================
// Nothing here changes how the game plays. It only adds, on top of the team's drawing:
//   - a colour grade + vignette for each zone, blended smoothly as the camera moves
//     (morning outside, deep blue in the cave, crisp among the giant mountains, a cold dusk in Level 3,
//     warm near the friend's fire wall, tighter and colder while the giant chases you)
//   - frost creeping in from the screen edges when the prince is hurt or low on HP
//   - weather: big soft snowflakes close to the camera, wind gusts, sun shafts outside
//   - light: warm pools around lit lanterns, a flare when one lights up, glowing motes in the cave
//   - life: the prince's breath in the cold air, footprints in the snow, glints on the ice
//   - the ending ("Fly Me to the Moon"): a dreamy twilight, a soft glow, stars, the moon rising, and stardust
//     trailing behind the friend and under the ship (SetAtmosphereOutro, every frame)
//
// Use (GameScreen.cpp): UpdateAtmosphere once per frame; DrawAtmosphereGround under the prince,
// DrawAtmosphereBehind before the cutscene friend / ship,
// DrawAtmosphereWorld after the world, DrawAtmospherePost to put the world picture on the screen,
// DrawAtmosphereScreen over it (before the HUD).
// Included only by GameScreen.cpp (header-only on purpose: no project file changes needed).

// ==========================================
// SETTINGS (tune freely)
// ==========================================

const float ATMO_BLEND_SPEED = 1.2f;       // how fast the look changes from one zone to the next
const float ATMO_ZONE_FADE = 450;          // world pixels over which two zones blend
const int NEAR_SNOW_COUNT = 46;            // big flakes close to the camera (times the zone's snow amount)
const float FOOTPRINT_STEP = 22;           // world pixels between footprints
const float FOOTPRINT_LIFE = 7;            // seconds a footprint stays
const int FOOTPRINT_MAX = 70;
const float BREATH_EVERY = 2.1f;           // seconds between two breaths
const float GLINT_EVERY = 0.12f;           // seconds between two ice glints
const float GUST_MIN_WAIT = 9, GUST_MAX_WAIT = 16, GUST_TIME = 2.6f;
const float LANTERN_LIGHT_RADIUS = 170;
const float HIT_FROST_FADE = 1.2f;         // frost burst after a hit fades in this many seconds

// The look of one place
struct AtmosphereLook
{
	Vector3f gain;          // colour multiplier (r, g, b)
	Vector3f lift;          // added to the dark parts
	float saturation;
	float contrast;
	float vignette;         // 0 = none, 1 = strong dark edges
	Vector3f vignetteTint;  // colour of the edges
	float snow;             // near snowflakes, 0 = none, 1 = normal
	float snowSpeed;
	float shafts;           // sun shafts, 0..1
	float motes;            // glowing cave motes, 0..1
	float breath;           // how cold the air is: breath puffs, 0..1
};

//                                       gain                    lift                  sat    con    vig   edge tint               snow  speed shafts motes breath
const AtmosphereLook MOOD_MORNING = { { 1.03f, 1.01f, 0.98f }, { 0.00f, 0.01f, 0.02f }, 1.06f, 1.04f, 0.28f, { 0.05f, 0.08f, 0.16f }, 0.6f, 1.0f, 1.0f, 0.0f, 1.0f };
const AtmosphereLook MOOD_CAVE    = { { 0.88f, 0.95f, 1.12f }, { 0.02f, 0.035f, 0.07f }, 0.9f, 1.1f, 0.6f, { 0.00f, 0.02f, 0.07f }, 0.0f, 1.0f, 0.0f, 1.0f, 0.6f };
const AtmosphereLook MOOD_GIANTS  = { { 0.96f, 1.00f, 1.06f }, { 0.00f, 0.01f, 0.03f }, 1.0f, 1.06f, 0.32f, { 0.04f, 0.07f, 0.15f }, 0.85f, 1.1f, 0.45f, 0.0f, 1.0f };
const AtmosphereLook MOOD_DUSK    = { { 0.95f, 0.94f, 1.03f }, { 0.012f, 0.0f, 0.025f }, 0.9f, 1.1f, 0.45f, { 0.05f, 0.03f, 0.10f }, 1.25f, 1.35f, 0.0f, 0.0f, 1.0f };
const AtmosphereLook MOOD_OUTRO   = { { 1.04f, 0.97f, 1.02f }, { 0.03f, 0.01f, 0.05f }, 1.08f, 1.07f, 0.42f, { 0.20f, 0.07f, 0.22f }, 0.25f, 0.5f, 0.0f, 0.0f, 0.0f };
const AtmosphereLook MOOD_FIRE    = { { 1.12f, 1.00f, 0.86f }, { 0.03f, 0.01f, 0.00f }, 1.1f, 1.05f, 0.35f, { 0.15f, 0.05f, 0.00f }, 0.5f, 1.0f, 0.0f, 0.0f, 0.3f };

// ==========================================
// DATA
// ==========================================

struct Footprint { Vector2f position; float age = 0; };
struct BreathPuff { Vector2f position; Vector2f velocity; float age = 0; float life = 1.2f; float size = 3; };
struct IceGlint { Vector2f position; float age = 0; };
struct LanternFlare { Vector2f position; float age = 0; };
struct Stardust { Vector2f position; Vector2f velocity; float age = 0; float life = 1.5f; float size = 2; float twinkle = 0; };

const float OUTRO_GLOW = 0.45f;           // the soft dreamy glow in the ending (0 = none)
const float STARDUST_PER_SECOND = 40;    // golden sparkles behind the friend / under the ship
const int STARDUST_MAX = 260;

struct Atmosphere
{
	AtmosphereLook look = MOOD_MORNING;
	bool hasLook = false;
	float time = 0;
	float chase = 0;           // 0..1, the giant is chasing
	float frost = 0;           // 0..1, frost at the screen edges (smoothed)
	float hitFrost = 0;        // a burst of frost right after a hit
	int lastHp = -1;
	float gust = 0;            // 0..1, a wind gust is blowing
	float gustWait = 8;
	float gustLeft = 0;
	float wind = 0;            // how far the wind has pushed the near snow (screen pixels)
	float cameraLeft = 0;      // world x of the screen's left edge (for parallax)

	vector<Footprint> prints;
	float printDistance = 0;
	float lastPrinceX = 0;
	bool printLeft = false;
	vector<BreathPuff> puffs;
	float breathWait = 1.5f;
	vector<IceGlint> glints;
	float glintWait = 0;
	vector<LanternFlare> flares;
	vector<bool> lanternWasLit;

	// The ending
	float outro = 0;           // 0..1, how much of the ending's dreamy mood is on (smoothed)
	float outroTarget = 0;
	float liftoff = 0;         // 0..1, the ship is lifting off to the moon (smoothed)
	float liftoffTarget = 0;
	Vector2f dustSource;       // world point the stardust comes from
	Vector2f lastDustSource;
	float cameraTop = 0, cameraWidth = 1067, cameraHeight = 600;
	bool dustOn = false;
	float dustDebt = 0;
	vector<Stardust> dust;

	Shader shader;
	int shaderState = 0;       // 0 = not tried, 1 = works, 2 = not available (vignette drawn by hand)
	RenderTexture scene;       // the world is drawn here, then graded onto the screen
	bool sceneReady = false;
};

static Atmosphere atmosphere;

// ==========================================
// HELPERS
// ==========================================

static float AtmoHash(int i)   // a fixed "random" number 0..1 for index i
{
	unsigned h = (unsigned)i * 2654435761u;
	h ^= h >> 15;
	h *= 2246822519u;
	h ^= h >> 13;
	return (h & 0xFFFFFF) / 16777215.f;
}

static float AtmoRandom()
{
	return rand() / (float)RAND_MAX;
}

static Vector3f LerpVector3(Vector3f a, Vector3f b, float t)
{
	return a + (b - a) * t;
}

static AtmosphereLook LerpLook(const AtmosphereLook& a, const AtmosphereLook& b, float t)
{
	AtmosphereLook l;
	l.gain = LerpVector3(a.gain, b.gain, t);
	l.lift = LerpVector3(a.lift, b.lift, t);
	l.saturation = a.saturation + (b.saturation - a.saturation) * t;
	l.contrast = a.contrast + (b.contrast - a.contrast) * t;
	l.vignette = a.vignette + (b.vignette - a.vignette) * t;
	l.vignetteTint = LerpVector3(a.vignetteTint, b.vignetteTint, t);
	l.snow = a.snow + (b.snow - a.snow) * t;
	l.snowSpeed = a.snowSpeed + (b.snowSpeed - a.snowSpeed) * t;
	l.shafts = a.shafts + (b.shafts - a.shafts) * t;
	l.motes = a.motes + (b.motes - a.motes) * t;
	l.breath = a.breath + (b.breath - a.breath) * t;
	return l;
}

static float AtmoClamp01(float v)
{
	return max(0.f, min(1.f, v));
}

// True when the feet stand on the team's snow ground (not on an ice or moving platform, where prints would float)
static bool OnSnowGround(const LevelEnvironment& env, float feetX, float feetY)
{
	for (const SolidBlock& b : env.solidBlocks)
		if (b.type == BlockType::SnowGround && feetX >= b.position.x && feetX <= b.position.x + b.size.x &&
			fabs(feetY - b.position.y) < 3)
			return true;
	return false;
}

static bool InCave(const LevelEnvironment& env, float x)
{
	return env.caveEndX > env.caveStartX && x > env.caveStartX && x < env.caveEndX;
}

// The look of the place the camera is looking at
static AtmosphereLook ZoneLook(const LevelEnvironment& env, float x)
{
	// Along the world: morning (Level 1) -> giant mountains (Level 2) -> dusk (Level 3)
	AtmosphereLook look = MOOD_MORNING;
	float toGiants = AtmoClamp01((x - (LEVEL2_START - ATMO_ZONE_FADE)) / ATMO_ZONE_FADE);
	look = LerpLook(look, MOOD_GIANTS, toGiants);
	float toDusk = AtmoClamp01((x - (LEVEL3_START - ATMO_ZONE_FADE)) / ATMO_ZONE_FADE);
	look = LerpLook(look, MOOD_DUSK, toDusk);

	// Inside the cave
	if (env.caveEndX > env.caveStartX)
	{
		float inside = min(x - env.caveStartX, env.caveEndX - x);
		float cave = AtmoClamp01((inside + 150) / 300);
		look = LerpLook(look, MOOD_CAVE, cave);
	}

	// Near the friend's fire wall once it burns
	if (env.fireWallOn)
	{
		float warm = AtmoClamp01(1 - fabs(x - env.fireWallX) / 900);
		look = LerpLook(look, MOOD_FIRE, warm * 0.85f);
	}
	return look;
}

// A soft round light: bright in the middle, nothing at the edge (draw with BlendAdd)
static void DrawSoftLight(RenderTarget& target, Vector2f center, float radiusX, float radiusY, Color color)
{
	const int SIDES = 28;
	VertexArray fan(PrimitiveType::TriangleFan, SIDES + 2);
	fan[0] = Vertex{ center, color };
	Color edge = color;
	edge.a = 0;
	for (int i = 0; i <= SIDES; i++)
	{
		float a = i * 6.2831853f / SIDES;
		fan[i + 1] = Vertex{ center + Vector2f(cosf(a) * radiusX, sinf(a) * radiusY), edge };
	}
	target.draw(fan, BlendAdd);
}

// ==========================================
// UPDATE
// ==========================================

static void ResetAtmosphere(Atmosphere& a)
{
	a.prints.clear();
	a.puffs.clear();
	a.glints.clear();
	a.flares.clear();
	a.lanternWasLit.clear();
	a.hasLook = false;
	a.lastHp = -1;
	a.hitFrost = 0;
	a.printDistance = 0;
	a.outro = 0;
	a.outroTarget = 0;
	a.liftoff = 0;
	a.liftoffTarget = 0;
	a.dustOn = false;
	a.dust.clear();
}

// The ending tells the atmosphere how dreamy to be (0..1), whether the ship is lifting off (0..1), and where the
// stardust comes from (a world point, only while emit is true). Call every frame (with 0s outside the ending).
static void SetAtmosphereOutro(Atmosphere& a, float dream, float liftoff, Vector2f dustSource, bool emit)
{
	a.outroTarget = dream;
	a.liftoffTarget = liftoff;
	a.lastDustSource = a.dustOn ? a.dustSource : dustSource;
	a.dustSource = dustSource;
	a.dustOn = emit;
}

// gameplay = false during the cutscenes (no breath / footprints from the hidden player then)
static void UpdateAtmosphere(Atmosphere& a, const LevelEnvironment& env, const View& camera, const FloatRect& prince,
	bool princeGrounded, float facing, int hp, bool gameplay, float dt)
{
	a.time += dt;
	a.cameraLeft = camera.getCenter().x - camera.getSize().x / 2;
	a.cameraTop = camera.getCenter().y - camera.getSize().y / 2;
	a.cameraWidth = camera.getSize().x;
	a.cameraHeight = camera.getSize().y;
	float cameraRight = a.cameraLeft + camera.getSize().x;

	// The giant is chasing: an active chaser close to the screen
	bool chasing = false;
	for (const ChaseWall& c : env.chasers)
		if (c.active && c.x > a.cameraLeft - 400) chasing = true;
	a.chase += ((chasing ? 1.f : 0.f) - a.chase) * min(1.f, dt * 1.5f);

	// The look of this place, with the chase on top, blended in smoothly
	AtmosphereLook target = ZoneLook(env, camera.getCenter().x);
	target.vignette += 0.22f * a.chase;
	target.saturation -= 0.12f * a.chase;
	target.snowSpeed *= 1 + 0.4f * a.chase;
	target.gain = LerpVector3(target.gain, { target.gain.x * 0.97f, target.gain.y * 0.98f, target.gain.z * 1.03f }, a.chase);
	a.outro += (a.outroTarget - a.outro) * min(1.f, dt * 0.8f);
	a.liftoff += (a.liftoffTarget - a.liftoff) * min(1.f, dt * 1.2f);
	target = LerpLook(target, MOOD_OUTRO, a.outro);
	if (!a.hasLook)
	{
		a.look = target;
		a.hasLook = true;
	}
	else a.look = LerpLook(a.look, target, min(1.f, dt * ATMO_BLEND_SPEED));

	// Frost at the edges: a burst when he gets hurt, and a little that stays while HP is low
	if (a.lastHp >= 0 && hp < a.lastHp) a.hitFrost = 1;
	a.lastHp = hp;
	a.hitFrost = max(0.f, a.hitFrost - dt / HIT_FROST_FADE);
	float lowHp = (hp <= 1) ? 0.55f : (hp == 2) ? 0.18f : 0.f;
	float frostTarget = max(lowHp, a.hitFrost);
	a.frost += (frostTarget - a.frost) * min(1.f, dt * (frostTarget > a.frost ? 8.f : 1.5f));

	// Wind gusts now and then (outside only: they push the near snow)
	a.gustWait -= dt;
	if (a.gustWait <= 0)
	{
		a.gustLeft = GUST_TIME;
		a.gustWait = GUST_MIN_WAIT + AtmoRandom() * (GUST_MAX_WAIT - GUST_MIN_WAIT);
	}
	a.gustLeft = max(0.f, a.gustLeft - dt);
	a.gust = a.gustLeft > 0 ? sinf(3.14159f * (1 - a.gustLeft / GUST_TIME)) : 0.f;
	a.wind += dt * (25 + a.gust * 520);

	// A lantern lights up: a flare
	if (a.lanternWasLit.size() != env.checkpoints.size())
	{
		a.lanternWasLit.clear();
		for (const Checkpoint& c : env.checkpoints) a.lanternWasLit.push_back(c.isLit);
	}
	for (int i = 0; i < (int)env.checkpoints.size(); i++)
	{
		const Checkpoint& c = env.checkpoints[i];
		if (c.isLit && !a.lanternWasLit[i])
		{
			LanternFlare f;
			f.position = { c.position.x, c.position.y - 92 };   // the lantern's flame (DrawCheckpoint)
			a.flares.push_back(f);
		}
		a.lanternWasLit[i] = c.isLit;
	}

	float feetX = prince.position.x + prince.size.x / 2;
	float feetY = prince.position.y + prince.size.y;
	bool outside = !InCave(env, feetX);
	if (gameplay)
	{
		// Footprints in the snow (not in the cave, only on the snow ground itself)
		float moved = fabs(feetX - a.lastPrinceX);
		if (moved < 40 && princeGrounded && outside && OnSnowGround(env, feetX, feetY))
		{
			a.printDistance += moved;
			if (a.printDistance >= FOOTPRINT_STEP)
			{
				a.printDistance = 0;
				a.printLeft = !a.printLeft;
				Footprint p;
				p.position = { feetX + (a.printLeft ? -4.f : 4.f), feetY - 1 };
				a.prints.push_back(p);
				if ((int)a.prints.size() > FOOTPRINT_MAX) a.prints.erase(a.prints.begin());
			}
		}
		else if (!princeGrounded) a.printDistance = FOOTPRINT_STEP;   // the first step after landing leaves a print

		// Breath in the cold air: a few small puffs from his face, drifting up and away
		a.breathWait -= dt;
		if (a.breathWait <= 0)
		{
			a.breathWait = BREATH_EVERY + AtmoRandom() * 0.6f;
			if (a.look.breath > 0.3f)
				for (int i = 0; i < 3; i++)
				{
					BreathPuff p;
					p.position = { feetX + facing * 9, prince.position.y + 13 };
					p.velocity = { facing * (14 + i * 6.f), -8.f - i * 3.f };
					p.life = 1.0f + i * 0.25f;
					p.size = 2.5f + i * 0.8f;
					p.age = -i * 0.07f;
					a.puffs.push_back(p);
				}
		}
	}
	a.lastPrinceX = feetX;

	// Glints on the ice: tiny stars on the ground and the ice platforms near the camera
	a.glintWait -= dt;
	if (a.glintWait <= 0 && (int)a.glints.size() < 24)
	{
		a.glintWait = GLINT_EVERY;
		for (int tries = 0; tries < 6; tries++)
		{
			if (env.solidBlocks.empty()) break;
			const SolidBlock& b = env.solidBlocks[rand() % env.solidBlocks.size()];
			if (b.type != BlockType::SnowGround && b.type != BlockType::IcePlatform) continue;
			float left = max(b.position.x, a.cameraLeft), right = min(b.position.x + b.size.x, cameraRight);
			if (right - left < 20) continue;
			float x = left + AtmoRandom() * (right - left);
			if (InCave(env, x)) continue;
			IceGlint g;
			g.position = { x, b.position.y + 3 + AtmoRandom() * 10 };
			a.glints.push_back(g);
			break;
		}
	}

	// Stardust (in the world, drawn behind the friend and the ship): a golden trail that starts behind the
	// friend's back (away from where it flies) / under the ship, and a few motes floating up in the ending
	if (a.dustOn)
	{
		Vector2f motion = a.dustSource - a.lastDustSource;
		float length = sqrtf(motion.x * motion.x + motion.y * motion.y);
		Vector2f back = length > 0.01f ? motion * (-28 / length) : Vector2f(0, 0);
		a.dustDebt += dt * STARDUST_PER_SECOND;
		while (a.dustDebt >= 1 && (int)a.dust.size() < STARDUST_MAX)
		{
			a.dustDebt -= 1;
			Stardust d;
			float angle = AtmoRandom() * 6.2831853f;
			d.position = a.dustSource + back + Vector2f(cosf(angle), sinf(angle)) * (AtmoRandom() * 18);
			d.velocity = { (AtmoRandom() - 0.5f) * 50, 20 + AtmoRandom() * 50 };   // left behind, sinking slowly
			d.life = 1.0f + AtmoRandom() * 1.0f;
			d.size = 1.2f + AtmoRandom() * 2.4f;
			d.twinkle = AtmoRandom() * 6.28f;
			a.dust.push_back(d);
		}
	}
	else a.dustDebt = 0;
	if (a.outro > 0.2f && AtmoRandom() < dt * 14 * a.outro && (int)a.dust.size() < STARDUST_MAX)
	{
		Stardust d;
		d.position = { a.cameraLeft + AtmoRandom() * a.cameraWidth, a.cameraTop + a.cameraHeight * (0.55f + AtmoRandom() * 0.45f) };
		d.velocity = { (AtmoRandom() - 0.5f) * 14, -18 - AtmoRandom() * 22 };   // floating up
		d.life = 2.5f + AtmoRandom() * 2;
		d.size = 1 + AtmoRandom() * 1.6f;
		d.twinkle = AtmoRandom() * 6.28f;
		a.dust.push_back(d);
	}
	for (int i = (int)a.dust.size() - 1; i >= 0; i--)
	{
		Stardust& d = a.dust[i];
		d.age += dt;
		d.position += d.velocity * dt;
		d.velocity *= 1 - min(1.f, dt * 0.8f);
		if (d.age > d.life) a.dust.erase(a.dust.begin() + i);
	}

	// Age everything, drop what is finished
	for (int i = (int)a.prints.size() - 1; i >= 0; i--)
		if ((a.prints[i].age += dt) > FOOTPRINT_LIFE) a.prints.erase(a.prints.begin() + i);
	for (int i = (int)a.puffs.size() - 1; i >= 0; i--)
	{
		BreathPuff& p = a.puffs[i];
		p.age += dt;
		if (p.age > 0) p.position += p.velocity * dt;
		if (p.age > p.life) a.puffs.erase(a.puffs.begin() + i);
	}
	for (int i = (int)a.glints.size() - 1; i >= 0; i--)
		if ((a.glints[i].age += dt) > 0.7f) a.glints.erase(a.glints.begin() + i);
	for (int i = (int)a.flares.size() - 1; i >= 0; i--)
		if ((a.flares[i].age += dt) > 1.4f) a.flares.erase(a.flares.begin() + i);
}

// ==========================================
// DRAWING
// ==========================================

// Under the prince (camera view): footprints
static void DrawAtmosphereGround(RenderTarget& target, const Atmosphere& a)
{
	for (const Footprint& p : a.prints)
	{
		float fade = 1 - p.age / FOOTPRINT_LIFE;
		CircleShape print(3.2f);
		print.setOrigin({ 3.2f, 3.2f });
		print.setScale({ 1.5f, 0.55f });
		print.setPosition(p.position);
		print.setFillColor(Color(80, 110, 150, (uint8_t)(110 * fade)));
		target.draw(print);
	}
}

// Behind the friend and the ship (camera view, drawn before them): the ending's stardust
static void DrawAtmosphereBehind(RenderTarget& target, const Atmosphere& a)
{
	// Stardust: golden sparkles, the bigger ones with a tiny twinkling cross
	for (const Stardust& d : a.dust)
	{
		float k = d.age / d.life;
		float fade = min(1.f, d.age * 6) * (1 - k);
		float twinkle = 0.6f + 0.4f * sinf(a.time * 9 + d.twinkle);
		uint8_t alpha = (uint8_t)(230 * fade * twinkle);
		DrawSoftLight(target, d.position, d.size * 4, d.size * 4, Color(255, 210, 130, (uint8_t)(alpha * 0.5f)));
		CircleShape core(d.size * 0.7f);
		core.setOrigin({ d.size * 0.7f, d.size * 0.7f });
		core.setPosition(d.position);
		core.setFillColor(Color(255, 245, 210, alpha));
		target.draw(core, BlendAdd);
		if (d.size > 2.6f)
			for (int arm = 0; arm < 2; arm++)
			{
				RectangleShape ray({ d.size * 5 * twinkle, 1.2f });
				ray.setOrigin({ d.size * 2.5f * twinkle, 0.6f });
				ray.setPosition(d.position);
				ray.setRotation(degrees(arm * 90.f));
				ray.setFillColor(Color(255, 240, 200, alpha));
				target.draw(ray, BlendAdd);
			}
	}
}

// Over the world (camera view): lantern light, flares, cave motes, breath, glints
static void DrawAtmosphereWorld(RenderTarget& target, const Atmosphere& a, const LevelEnvironment& env, const View& camera)
{
	float left = camera.getCenter().x - camera.getSize().x / 2 - 250;
	float right = left + camera.getSize().x + 500;

	// Warm light around the lit lanterns: a glow in the air and a pool on the ground
	for (const Checkpoint& c : env.checkpoints)
	{
		if (!c.isLit || c.position.x < left || c.position.x > right) continue;
		float flicker = 0.88f + 0.12f * sinf(a.time * 9 + c.position.x) * sinf(a.time * 3.7f + c.position.x * 0.3f);
		Vector2f lamp = { c.position.x, c.position.y - 92 };   // the lantern's flame (DrawCheckpoint)
		DrawSoftLight(target, lamp, LANTERN_LIGHT_RADIUS * flicker, LANTERN_LIGHT_RADIUS * flicker, Color(255, 185, 105, 60));
		DrawSoftLight(target, { lamp.x, c.position.y }, 130 * flicker, 24, Color(255, 190, 110, 50));
	}

	// A lantern just lit: a ring of light and a bright flash
	for (const LanternFlare& f : a.flares)
	{
		float k = f.age / 1.4f;
		float fade = 1 - k;
		DrawSoftLight(target, f.position, 60 + 240 * k, 60 + 240 * k, Color(255, 220, 150, (uint8_t)(120 * fade * fade)));
		CircleShape ring(20 + 150 * (1 - (1 - k) * (1 - k)));
		ring.setOrigin({ ring.getRadius(), ring.getRadius() });
		ring.setPosition(f.position);
		ring.setFillColor(Color::Transparent);
		ring.setOutlineThickness(3 * fade + 1);
		ring.setOutlineColor(Color(255, 225, 160, (uint8_t)(200 * fade)));
		target.draw(ring, BlendAdd);
	}

	// Glowing motes drifting in the cave air
	if (a.look.motes > 0.02f && env.caveEndX > env.caveStartX && right > env.caveStartX && left < env.caveEndX)
	{
		float width = env.caveEndX - env.caveStartX;
		for (int i = 0; i < 60; i++)
		{
			float x = env.caveStartX + AtmoHash(i) * width + sinf(a.time * 0.3f + i) * 22;
			float y = 140 + AtmoHash(i + 500) * 360 + sinf(a.time * 0.5f + i * 1.7f) * 16;
			if (x < left || x > right) continue;
			float pulse = 0.5f + 0.5f * sinf(a.time * (1.1f + AtmoHash(i + 900)) + i);
			float r = 1.4f + AtmoHash(i + 300) * 1.8f;
			DrawSoftLight(target, { x, y }, r * 5, r * 5, Color(120, 200, 255, (uint8_t)(55 * pulse * a.look.motes)));
			CircleShape dot(r);
			dot.setOrigin({ r, r });
			dot.setPosition({ x, y });
			dot.setFillColor(Color(200, 240, 255, (uint8_t)(170 * pulse * a.look.motes)));
			target.draw(dot, BlendAdd);
		}
	}

	// Breath puffs: grow and fade as they drift
	for (const BreathPuff& p : a.puffs)
	{
		if (p.age < 0) continue;
		float k = p.age / p.life;
		float r = p.size * (1 + k * 1.8f);
		CircleShape puff(r);
		puff.setOrigin({ r, r });
		puff.setPosition(p.position);
		puff.setFillColor(Color(245, 250, 255, (uint8_t)(150 * (1 - k) * min(1.f, a.look.breath))));
		target.draw(puff);
	}

	// Glints: a tiny four-pointed star that flashes and is gone
	for (const IceGlint& g : a.glints)
	{
		float k = g.age / 0.7f;
		float s = sinf(k * 3.14159f);
		for (int arm = 0; arm < 2; arm++)
		{
			RectangleShape ray({ 11 * s, 1.6f });
			ray.setOrigin({ 5.5f * s, 0.8f });
			ray.setPosition(g.position);
			ray.setRotation(degrees(arm * 90.f + 45 * k));
			ray.setFillColor(Color(255, 255, 255, (uint8_t)(230 * s)));
			target.draw(ray, BlendAdd);
		}
	}
}

// The grade: colour, contrast, saturation, vignette, frost at the edges (one small shader)
static const char* ATMOSPHERE_SHADER =
	"uniform sampler2D texture;"
	"uniform vec3 gain;"
	"uniform vec3 lift;"
	"uniform float saturation;"
	"uniform float contrast;"
	"uniform float vignette;"
	"uniform vec3 vignetteTint;"
	"uniform float frost;"
	"uniform float glow;"
	"uniform vec2 resolution;"
	"float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }"
	"float noise(vec2 p)"   // smooth value noise
	"{"
	"    vec2 i = floor(p);"
	"    vec2 f = fract(p);"
	"    f = f * f * (3.0 - 2.0 * f);"
	"    return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x), mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);"
	"}"
	"void main()"
	"{"
	"    vec2 uv = gl_TexCoord[0].xy;"
	"    vec3 c = texture2D(texture, uv).rgb;"
	"    float l = dot(c, vec3(0.299, 0.587, 0.114));"
	"    c = mix(vec3(l), c, saturation);"
	"    c = (c - 0.5) * contrast + 0.5;"
	"    c = c * gain + lift * (1.0 - c);"
	"    if (glow > 0.001)"   // a soft dreamy glow around the bright parts (the ending)
	"    {"
	"        vec2 px = 1.0 / resolution;"
	"        vec3 b = vec3(0.0);"
	"        for (int i = 0; i < 8; i++)"
	"        {"
	"            float an = float(i) * 0.785398;"
	"            vec2 o = vec2(cos(an), sin(an));"
	"            b += max(texture2D(texture, uv + o * px * 7.0).rgb - 0.86, 0.0);"
	"            b += max(texture2D(texture, uv + o * px * 16.0).rgb - 0.86, 0.0);"
	"        }"
	"        c += b / 16.0 * glow * 3.0;"
	"    }"
	"    vec2 p = uv - 0.5;"
	"    p.x *= resolution.x / resolution.y;"
	"    float v = smoothstep(0.38, 1.0, length(p)) * vignette;"
	"    c = mix(c, vignetteTint, v);"
	"    if (frost > 0.001)"
	"    {"
	"        vec2 e = min(uv, 1.0 - uv);"
	"        float edge = min(e.x * resolution.x / resolution.y, e.y);"
	"        vec2 q = uv * resolution / 90.0;"
	"        float n = noise(q) * 0.55 + noise(q * 2.7) * 0.3 + noise(q * 7.3) * 0.15;"   // soft, layered: icy fingers
	"        float reach = frost * 0.18;"
	"        float f = 1.0 - smoothstep(reach * 0.15, reach, edge + (n - 0.5) * reach * 0.9);"
	"        float sparkle = noise(uv * resolution / 3.0);"
	"        vec3 ice = mix(vec3(0.78, 0.88, 0.97), vec3(0.95, 0.98, 1.0), sparkle);"
	"        c = mix(c, ice, f * 0.62);"
	"    }"
	"    gl_FragColor = vec4(clamp(c, 0.0, 1.0), 1.0);"
	"}";

static Glsl::Vec3 AtmoVec3(Vector3f v)
{
	return Glsl::Vec3(v.x, v.y, v.z);
}

// Puts the world picture (drawn into atmosphere.scene) on the screen, graded for the place
static void DrawAtmospherePost(RenderTarget& target, Atmosphere& a)
{
	if (a.shaderState == 0)
		a.shaderState = (Shader::isAvailable() && a.shader.loadFromMemory(ATMOSPHERE_SHADER, Shader::Type::Fragment)) ? 1 : 2;
	Sprite picture(a.scene.getTexture());
	if (a.shaderState == 1)
	{
		const AtmosphereLook& l = a.look;
		a.shader.setUniform("texture", Shader::CurrentTexture);
		a.shader.setUniform("gain", AtmoVec3(l.gain));
		a.shader.setUniform("lift", AtmoVec3(l.lift));
		a.shader.setUniform("saturation", l.saturation);
		a.shader.setUniform("contrast", l.contrast);
		a.shader.setUniform("vignette", min(1.f, l.vignette));
		a.shader.setUniform("vignetteTint", AtmoVec3(l.vignetteTint));
		a.shader.setUniform("frost", a.frost);
		a.shader.setUniform("glow", OUTRO_GLOW * a.outro * (1 + 0.4f * a.liftoff));
		a.shader.setUniform("resolution", Glsl::Vec2((float)WIDTH, (float)HEIGHT));
		target.draw(picture, &a.shader);
		return;
	}

	// No shaders: the picture as it is, with dark edges drawn by hand
	target.draw(picture);
	float depth = 160 * a.look.vignette;
	Color dark(10, 15, 30, (uint8_t)(200 * min(1.f, a.look.vignette)));
	Color none(10, 15, 30, 0);
	VertexArray edges(PrimitiveType::Triangles);
	Vector2f corners[4] = { { 0, 0 }, { (float)WIDTH, 0 }, { (float)WIDTH, (float)HEIGHT }, { 0, (float)HEIGHT } };
	Vector2f inner[4] = { { depth, depth }, { WIDTH - depth, depth }, { WIDTH - depth, HEIGHT - depth }, { depth, HEIGHT - depth } };
	for (int i = 0; i < 4; i++)
	{
		int j = (i + 1) % 4;
		edges.append(Vertex{ corners[i], dark }); edges.append(Vertex{ corners[j], dark }); edges.append(Vertex{ inner[j], none });
		edges.append(Vertex{ corners[i], dark }); edges.append(Vertex{ inner[j], none }); edges.append(Vertex{ inner[i], none });
	}
	target.draw(edges);
}

// Over the graded picture (screen pixels): sun shafts, near snow, wind streaks
static void DrawAtmosphereScreen(RenderTarget& target, const Atmosphere& a)
{
	const AtmosphereLook& l = a.look;
	float parallax = a.cameraLeft * HEIGHT / 600.f;   // world -> screen pixels

	// The ending: twilight in the sky, a warm glow on the horizon, stars, and the moon
	if (a.outro > 0.01f)
	{
		float o = a.outro;
		// Twilight: the top of the sky darkens to a soft violet (multiplied, so the world keeps its colours below)
		VertexArray dusk(PrimitiveType::TriangleStrip, 4);
		Color top(255 - (uint8_t)(115 * o), 255 - (uint8_t)(145 * o), 255 - (uint8_t)(70 * o));
		dusk[0] = Vertex{ { 0, 0 }, top };
		dusk[1] = Vertex{ { (float)WIDTH, 0 }, top };
		dusk[2] = Vertex{ { 0, HEIGHT * 0.62f }, Color::White };
		dusk[3] = Vertex{ { (float)WIDTH, HEIGHT * 0.62f }, Color::White };
		target.draw(dusk, BlendMultiply);

		// A rose-gold glow along the horizon
		VertexArray horizon(PrimitiveType::TriangleStrip, 6);
		Color warm(255, 150, 120, (uint8_t)(45 * o)), clear(255, 150, 120, 0);
		horizon[0] = Vertex{ { 0, HEIGHT * 0.30f }, clear };
		horizon[1] = Vertex{ { (float)WIDTH, HEIGHT * 0.30f }, clear };
		horizon[2] = Vertex{ { 0, HEIGHT * 0.55f }, warm };
		horizon[3] = Vertex{ { (float)WIDTH, HEIGHT * 0.55f }, warm };
		horizon[4] = Vertex{ { 0, HEIGHT * 0.80f }, clear };
		horizon[5] = Vertex{ { (float)WIDTH, HEIGHT * 0.80f }, clear };
		target.draw(horizon, BlendAdd);

		// Stars come out in the upper sky and twinkle
		for (int i = 0; i < 90; i++)
		{
			float y = AtmoHash(i + 1100) * HEIGHT * 0.48f;
			float x = fmodf(AtmoHash(i + 1200) * WIDTH - parallax * 0.05f, (float)WIDTH);
			if (x < 0) x += WIDTH;
			float twinkle = 0.55f + 0.45f * sinf(a.time * (1.5f + AtmoHash(i + 1300) * 2.5f) + i);
			float fadeDown = 1 - y / (HEIGHT * 0.48f);
			float r = 0.8f + AtmoHash(i + 1400) * 1.4f;
			CircleShape star(r);
			star.setOrigin({ r, r });
			star.setPosition({ x, y });
			star.setFillColor(Color(255, 250, 235, (uint8_t)(230 * o * twinkle * fadeDown)));
			target.draw(star, BlendAdd);
		}

		// The moon (his home): rises a little, and glows brighter as the ship lifts off towards it
		Vector2f moon = { WIDTH * 0.80f, 150 - 40 * a.liftoff - 15 * o };
		float glowUp = 1 + 1.2f * a.liftoff;
		DrawSoftLight(target, moon, 300 * glowUp, 300 * glowUp, Color(255, 235, 200, (uint8_t)(55 * o)));
		DrawSoftLight(target, moon, 140 * glowUp, 140 * glowUp, Color(255, 240, 215, (uint8_t)(80 * o)));
		float radius = 52 + 8 * a.liftoff;
		CircleShape disc(radius);
		disc.setOrigin({ radius, radius });
		disc.setPosition(moon);
		disc.setFillColor(Color(255, 247, 226, (uint8_t)(235 * o)));
		target.draw(disc);
		const float craters[3][3] = { { -18, -12, 11 }, { 16, 10, 14 }, { -6, 22, 7 } };
		for (int i = 0; i < 3; i++)
		{
			float r = craters[i][2] * radius / 52;
			CircleShape crater(r);
			crater.setOrigin({ r, r });
			crater.setPosition(moon + Vector2f(craters[i][0], craters[i][1]) * (radius / 52));
			crater.setFillColor(Color(238, 224, 196, (uint8_t)(200 * o)));
			target.draw(crater);
		}
	}

	// Sun shafts: soft slanted beams of light from the top-left, swaying a little
	if (l.shafts > 0.01f)
	{
		VertexArray beams(PrimitiveType::Triangles);
		for (int i = 0; i < 5; i++)
		{
			float width = 50 + AtmoHash(i + 40) * 110;
			float x = fmodf(AtmoHash(i + 10) * 1800 - parallax * 0.12f + sinf(a.time * 0.15f + i) * 40, 1800.f);
			if (x < 0) x += 1800;
			x -= 200;
			float alpha = (14 + AtmoHash(i + 70) * 16) * l.shafts * (0.75f + 0.25f * sinf(a.time * 0.4f + i * 2));
			Color top(255, 244, 215, (uint8_t)alpha), bottom(255, 244, 215, 0);
			Vector2f a0 = { x, 0 }, a1 = { x + width, 0 };
			Vector2f b0 = { x - 420, (float)HEIGHT }, b1 = { x - 420 + width * 1.8f, (float)HEIGHT };
			beams.append(Vertex{ a0, top }); beams.append(Vertex{ a1, top }); beams.append(Vertex{ b1, bottom });
			beams.append(Vertex{ a0, top }); beams.append(Vertex{ b1, bottom }); beams.append(Vertex{ b0, bottom });
		}
		target.draw(beams, BlendAdd);
	}

	// Big soft snowflakes close to the camera (they pass faster than the world: depth)
	int count = (int)(NEAR_SNOW_COUNT * l.snow);
	for (int i = 0; i < count; i++)
	{
		float depth = 0.6f + AtmoHash(i + 200) * 0.8f;   // nearer flakes are bigger, faster
		float fall = (55 + AtmoHash(i + 300) * 70) * l.snowSpeed * depth;
		float x = fmodf(AtmoHash(i) * (WIDTH + 200) + a.wind * depth - parallax * 1.35f * depth + sinf(a.time * 0.9f + i) * 18, WIDTH + 200.f);
		if (x < 0) x += WIDTH + 200;
		x -= 100;
		float y = fmodf(AtmoHash(i + 100) * (HEIGHT + 40) + a.time * fall, HEIGHT + 40.f) - 20;
		float r = (2.2f + AtmoHash(i + 400) * 2.8f) * depth;
		if (a.gust > 0.2f)   // a streak behind each flake while the wind blows
		{
			Vertex streak[2] = { Vertex{ { x, y }, Color(255, 255, 255, (uint8_t)(90 * a.gust)) },
				Vertex{ { x - 34 * a.gust * depth, y - 6 * a.gust }, Color(255, 255, 255, 0) } };
			target.draw(streak, 2, PrimitiveType::Lines);
		}
		CircleShape soft(r * 2);
		soft.setOrigin({ r * 2, r * 2 });
		soft.setPosition({ x, y });
		soft.setFillColor(Color(255, 255, 255, 35));
		target.draw(soft);
		CircleShape core(r);
		core.setOrigin({ r, r });
		core.setPosition({ x, y });
		core.setFillColor(Color(255, 255, 255, 175));
		target.draw(core);
	}

	// Wind streaks across the screen during a gust (outside)
	if (a.gust > 0.05f && l.snow > 0.2f)
		for (int i = 0; i < 12; i++)
		{
			float y = AtmoHash(i + 600) * HEIGHT;
			float x = fmodf(AtmoHash(i + 700) * (WIDTH + 600) + a.time * (900 + AtmoHash(i + 800) * 500), WIDTH + 600.f) - 300;
			float length = (80 + AtmoHash(i + 900) * 140) * a.gust;
			Vertex line[2] = { Vertex{ { x, y }, Color(255, 255, 255, 0) },
				Vertex{ { x + length, y + length * 0.08f }, Color(255, 255, 255, (uint8_t)(55 * a.gust)) } };
			target.draw(line, 2, PrimitiveType::Lines);
		}
}
