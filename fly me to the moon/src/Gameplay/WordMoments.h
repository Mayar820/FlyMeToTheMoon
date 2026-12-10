#pragma once

#include "TextFx.h"

// ==========================================
// WORD MOMENTS: where each game word goes, and how it sits there
// ==========================================
// The words replace the old tutorial sentences: they show what happens (the friend cries HELP!, YANK! is dragged
// off its crystal, KRIK warns that an icicle is about to fall) instead of telling the player what to do.
// Every moment below places its letters on the thing it belongs to: on a curve, a ring, a wave or a stack, with
// its own sizes, turns, stretches and leans. Change the numbers here to move or reshape a word.
// Numbers written as Px(x, y) are screen pixels (as in the mock-ups), turned into world units.
// Included only by GameScreen.cpp, after TextFx.h.

static Vector2f Px(float x, float y)
{
	return { x * WORLD_UNITS_PER_PIXEL, y * WORLD_UNITS_PER_PIXEL };
}

static Vector2f BoxTopCenter(const FloatRect& b)
{
	return { b.position.x + b.size.x / 2, b.position.y };
}

static Vector2f BoxCenter(const FloatRect& b)
{
	return b.position + b.size / 2.f;
}

// 1. Intro, out among the stars: VROOM pours out of the exhaust behind the ship (screen), stretched for speed and
//    fading with distance. Spawned once the moon has slid away, so the letters sit on empty space.
static void WordIntroVroom(Vector2f ship)
{
	FxWord w = NewPathWord(LOOK_GOLD, MOTION_TRAIL, false, 1.1f);
	w.fadeTime = 0.7f;
	w.drift = { 120, -20 };   // left behind: drifts back with the stars while the ship flies on
	PathShape s;
	s.sizeStart = 105;  s.sizeEnd = 55;
	s.scaleXStart = 1.45f;  s.scaleXEnd = 1.45f;
	s.scaleYStart = 0.95f;  s.scaleYEnd = 0.7f;
	s.alphaStart = 1;  s.alphaEnd = 0.45f;
	s.shear = -0.25f;
	s.gap = 0.85f;
	s.stagger = 0.06f;
	LayoutOnPath(w, "VROOM", MakeCurve(ship + Vector2f(65, -10), ship + Vector2f(300, -10), ship + Vector2f(560, -100)), s);
	StartPathWord(w);
}

// 2. The calm after the crash: a small, tilted HUH? over the prince's head (world)
static void WordHuh(const FloatRect& prince)
{
	Vector2f head = BoxTopCenter(prince);
	FxWord w = NewPathWord(LOOK_SOFT, MOTION_POP, true, 1.6f, 0.6f);
	PathShape s;
	s.sizeStart = 34;  s.sizeEnd = 46;   // the ? is the biggest
	s.wobble = 10;
	s.gap = 0.95f;
	s.stagger = 0.13f;
	LayoutOnPath(w, "HUH?", MakeCurve(head + Px(-60, -26), head + Px(-14, -58), head + Px(52, -42)), s);
	StartPathWord(w);
}

// 3. The giant appears: ROAAAR blasts out of its mouth as a widening cone (screen, so it stays readable while the
//    camera runs), and RUN! leans forward just ahead of the prince.
static void WordRoar(Vector2f mouthOnScreen, bool beast)
{
	Vector2f from = { max(mouthOnScreen.x + 60, 95.f), min(max(mouthOnScreen.y, 200.f), 420.f) };
	FxWord w = NewPathWord(beast ? LOOK_POWER : LOOK_ICE, MOTION_SHIVER, false, 1.1f);
	PathShape s;
	s.sizeStart = 48;  s.sizeEnd = 140;
	s.scaleXStart = 0.9f;  s.scaleXEnd = 1.2f;
	s.scaleYStart = 0.85f;  s.scaleYEnd = 1.45f;
	s.wobble = 5;
	s.gap = 0.82f;
	s.stagger = 0.05f;
	LayoutOnPath(w, "ROAAAR", MakeCurve(from, from + Vector2f(235, -30), from + Vector2f(545, -65)), s);
	StartPathWord(w);
	SpawnTextFxEffects("roaaar", from + Vector2f(300, -40), false, 0.85f);   // snow puffs
}

static void WordRun(Vector2f princeOnScreen)
{
	FxWord w = NewPathWord(LOOK_POWER, MOTION_SLAM, false, 1.0f, 0.45f);
	PathShape s;
	s.sizeStart = 84;  s.sizeEnd = 84;
	s.scaleXStart = 1.35f;  s.scaleXEnd = 1.35f;
	s.scaleYStart = 0.85f;  s.scaleYEnd = 0.85f;
	s.shear = -0.42f;   // leaning forward, the way he has to run
	s.gap = 0.9f;
	s.stagger = 0.06f;
	Vector2f p = princeOnScreen;
	LayoutOnPath(w, "RUN!", MakeCurve(p + Vector2f(134, -65), p + Vector2f(234, -72), p + Vector2f(334, -85)), s);
	StartPathWord(w);
}

// 4. The stuck friend. HELP! trembles over it (world). When the prince touches its crystal, YANK! is dragged
//    away to the left (the pull direction), coming off the crystal letter by letter, with the E key on the crystal.
static void WordHelp(Vector2f friendPos)
{
	friendPos += Px(0, -32);   // the friend is drawn a little above friendPos
	FxWord w = NewPathWord(LOOK_SOFT, MOTION_SHIVER, true, 1.4f);
	w.tag = "help";
	PathShape s;
	s.sizeStart = 34;  s.sizeEnd = 34;
	s.scaleYStart = 1;  s.scaleYEnd = 1.2f;
	s.wobble = 8;
	s.gap = 1;
	s.stagger = 0.07f;
	LayoutOnPath(w, "HELP!", MakeCurve(friendPos + Px(-45, -68), friendPos + Px(10, -98), friendPos + Px(70, -70)), s);
	StartPathWord(w);
}

static void WordYank(const FloatRect& crystal)
{
	Vector2f top = BoxTopCenter(crystal);
	FxWord w = NewPathWord(LOOK_GOLD, MOTION_POP, true, 1.6f);
	PathShape s;
	s.sizeStart = 88;  s.sizeEnd = 44;
	s.scaleXStart = 1.5f;  s.scaleXEnd = 1;
	s.scaleYStart = 0.95f;  s.scaleYEnd = 0.85f;
	s.alphaStart = 1;  s.alphaEnd = 0.8f;
	s.shear = 0.38f;     // leaning back, pulled to the left
	s.gap = 0.85f;
	s.stagger = 0.06f;
	s.lastFirst = true;  // the ! comes off the crystal first, the Y lands furthest away
	LayoutOnPath(w, "YANK!", MakeCurve(top + Px(-272, -90), top + Px(-152, -78), top + Px(-24, -60)), s);
	AddLetter(w, 'E', top + Px(0, -16), 36, 0, 1, 1, 0, 0, 1, true);
	StartPathWord(w);
}

// 5. Freed: SNAP! bursts out of the crystal like a star (world), and YAY! hops along the friend's jump
static void WordSnap(const FloatRect& crystal)
{
	FxWord w = NewPathWord(LOOK_ICE, MOTION_SLAM, true, 0.9f);
	PathShape s;
	s.sizeStart = 58;  s.sizeEnd = 58;
	s.scaleYStart = 1.15f;  s.scaleYEnd = 1.15f;
	s.stagger = 0.04f;
	Vector2f c = BoxCenter(crystal);
	LayoutOnRing(w, "SNAP!", c, 95 * WORLD_UNITS_PER_PIXEL, 95 * WORLD_UNITS_PER_PIXEL, -155, 32, s);
	StartPathWord(w);
	SpawnTextFxEffects("snap", c, true, 0.7f);   // ice shards
}

static void WordYay(Vector2f friendPos)
{
	friendPos += Px(0, -32);
	FxWord w = NewPathWord(LOOK_GOLD, MOTION_POP, true, 1.0f, 0.35f);
	PathShape s;
	s.sizeStart = 48;  s.sizeEnd = 48;
	s.wobble = 10;
	s.upright = true;
	s.gap = 1.35f;
	s.stagger = 0.12f;
	LayoutOnPath(w, "YAY!", MakeCurve(friendPos + Px(-10, -80), friendPos + Px(60, -190), friendPos + Px(160, -80)), s);
	StartPathWord(w);
}

// 6. The cave. SKRRRT grinds along the floor in front of the pushed rock (world), low and wide.
//    KRIK hangs off an icicle that is about to fall, letter under letter, shaking (the warning).
static void WordScrape(const FloatRect& rock, float direction)
{
	FxWord w = NewPathWord(LOOK_SOFT, MOTION_POP, true, 0.6f);
	w.fadeTime = 0.4f;
	PathShape s;
	s.sizeStart = 40;  s.sizeEnd = 58;
	s.scaleXStart = 1.7f;  s.scaleXEnd = 1.7f;
	s.scaleYStart = 0.55f;  s.scaleYEnd = 0.55f;
	s.wobble = 3;
	s.gap = 0.85f;
	s.stagger = 0.04f;
	float floor = rock.position.y + rock.size.y - 12 * WORLD_UNITS_PER_PIXEL;
	float x = direction >= 0 ? rock.position.x + rock.size.x + 8 : rock.position.x - 8 - 280 * WORLD_UNITS_PER_PIXEL;
	LayoutOnPath(w, "SKRRRT", MakeCurve({ x, floor }, { x + 150 * WORLD_UNITS_PER_PIXEL, floor }, { x + 280 * WORLD_UNITS_PER_PIXEL, floor - 3 }), s);
	StartPathWord(w);
}

static void WordKrik(const FloatRect& icicle, float shakeTime)
{
	FxWord w = NewPathWord(LOOK_ICE, MOTION_SHIVER, true, shakeTime);
	w.fadeTime = 0.15f;
	const char* text = "KRIK";
	Vector2f at = { icicle.position.x + icicle.size.x + 30 * WORLD_UNITS_PER_PIXEL, icicle.position.y + icicle.size.y * 0.7f };
	for (int i = 0; i < 4; i++)
		AddLetter(w, text[i], at + Px((i % 2) ? 7.f : -7.f, i * 46.f), 42, (i % 2) ? 12.f : -12.f, 1, 1, i * 0.04f);
	StartPathWord(w);
}

// A crystal smashes on the floor next to the prince: CRACK fans out of the impact, flattened on the ground
static void WordCrack(Vector2f impact)
{
	FxWord w = NewPathWord(LOOK_ICE, MOTION_SLAM, true, 0.5f);
	PathShape s;
	s.sizeStart = 46;  s.sizeEnd = 46;
	s.scaleYStart = 0.8f;  s.scaleYEnd = 0.8f;
	s.stagger = 0.03f;
	LayoutOnRing(w, "CRACK", impact + Px(0, 10), 95 * WORLD_UNITS_PER_PIXEL, 70 * WORLD_UNITS_PER_PIXEL, -160, 35, s);
	StartPathWord(w);
	SpawnTextFxEffects("crack", impact + Px(0, -30), true, 0.6f);   // shards
}

// 7. Buttons and gates. CLICK is squashed flat under the feet; KA-CHUNK runs down beside the sinking gate,
//    each letter heavier than the last, the final K landing on the ground.
static void WordClick(const FloatRect& button)
{
	Vector2f top = BoxTopCenter(button);
	FxWord w = NewPathWord(LOOK_SOFT, MOTION_SLAM, true, 0.6f);
	PathShape s;
	s.sizeStart = 34;  s.sizeEnd = 34;
	s.scaleXStart = 1.5f;  s.scaleXEnd = 1.5f;
	s.scaleYStart = 0.5f;  s.scaleYEnd = 0.5f;
	s.gap = 0.9f;
	s.stagger = 0.03f;
	LayoutOnPath(w, "CLICK", MakeCurve(top + Px(-54, 12), top + Px(0, 16), top + Px(54, 12)), s);
	StartPathWord(w);
}

static void WordGateOpens(const FloatRect& gate)
{
	FxWord w = NewPathWord(LOOK_ICE, MOTION_SLAM, true, 1.0f, 0.2f);
	const char* text = "KA-CHUNK";
	float sizes[8];
	float height = 0;
	for (int i = 0; i < 8; i++)
	{
		sizes[i] = 30 + i * 4.5f;
		height += sizes[i] * 0.82f;
	}
	float x = gate.position.x + gate.size.x / 2 + 68 * WORLD_UNITS_PER_PIXEL;
	float y = gate.position.y + gate.size.y - height * WORLD_UNITS_PER_PIXEL;   // the last letter sits on the ground
	for (int i = 0; i < 8; i++)
	{
		float h = sizes[i] * 0.82f * WORLD_UNITS_PER_PIXEL;
		AddLetter(w, text[i], { x, y + h / 2 }, sizes[i], (i % 2) ? 3.f : -3.f, 1.25f + i * 0.05f, 0.8f, i * 0.06f);
		y += h;
	}
	StartPathWord(w);
}

// 8. The friend's fire wall: FWOOSH licks up the flames on a wavy path, reading from the ground up
static void WordFwoosh(float fireWallX, float groundY)
{
	FxWord w = NewPathWord(LOOK_FIRE, MOTION_POP, true, 1.2f);
	PathShape s;
	s.sizeStart = 64;  s.sizeEnd = 104;
	s.scaleYStart = 1;  s.scaleYEnd = 1.4f;
	s.gap = 0.9f;
	s.stagger = 0.07f;
	float x = fireWallX - 40;
	LayoutOnPath(w, "FWOOSH", MakeWave({ x, groundY }, { x, groundY - 470 }, 20, 9), s);
	StartPathWord(w);
}

// 9. A ship part: GOT IT! arcs over the prince, then the letters stream into the part's slot in the HUD (screen)
static Vector2f HudSlotCenter(int part)
{
	// Matches DrawPartSlots in Hud.cpp: margin 18, strip padding 7, slots 52 wide with 8 between them
	return { 18 + 7 + part * 60 + 26.f, 18 + 7 + 26.f };
}

static void WordGotIt(Vector2f princeOnScreen, int part)
{
	FxWord w = NewPathWord(LOOK_GOLD, MOTION_TO_HUD, false, 0.7f);
	w.flyTo = HudSlotCenter(part);
	PathShape s;
	s.sizeStart = 52;  s.sizeEnd = 52;
	s.gap = 0.95f;
	s.stagger = 0.05f;
	Vector2f p = princeOnScreen;
	LayoutOnPath(w, "GOT IT!", MakeCurve(p + Vector2f(-100, -80), p + Vector2f(0, -170), p + Vector2f(120, -80)), s);
	StartPathWord(w);
	SpawnTextFxEffects("got_it", p + Vector2f(10, -120), false, 0.7f);   // sparks
}

// 10. Hurt. The ice got him: BRRR shivers round him on a small orbit. Anything else: OUCH! jumps off his head.
static void WordBrrr(const FloatRect& prince)
{
	FxWord w = NewPathWord(LOOK_ICE, MOTION_SHIVER, true, 0.9f);
	PathShape s;
	s.sizeStart = 44;  s.sizeEnd = 53;
	s.wobble = 8;
	s.stagger = 0.05f;
	LayoutOnRing(w, "BRRR", BoxCenter(prince), 85 * WORLD_UNITS_PER_PIXEL, 70 * WORLD_UNITS_PER_PIXEL, 195, 50, s);
	StartPathWord(w);
}

static void WordOuch(const FloatRect& prince)
{
	Vector2f head = BoxTopCenter(prince);
	FxWord w = NewPathWord(LOOK_POWER, MOTION_SLAM, true, 0.6f);
	PathShape s;
	s.sizeStart = 40;  s.sizeEnd = 52;
	s.shear = -0.3f;
	s.wobble = 6;
	s.stagger = 0.03f;
	LayoutOnPath(w, "OUCH!", MakeCurve(head + Px(-70, -40), head + Px(0, -85), head + Px(75, -60)), s);
	StartPathWord(w);
}

// The intro's freeze: FROZEN! stiff and straight, all letters slammed in at once, tilted a little (screen)
static void WordFrozen()
{
	FxWord w = NewPathWord(LOOK_ICE, MOTION_SLAM, false, 1.3f);
	PathShape s;
	s.sizeStart = 110;  s.sizeEnd = 110;
	s.scaleYStart = 1.1f;  s.scaleYEnd = 1.1f;
	s.stagger = 0;
	s.gap = 0.9f;
	LayoutOnPath(w, "FROZEN!", MakeCurve({ 380, 270 }, { 640, 255 }, { 900, 240 }), s);
	StartPathWord(w);
	SpawnTextFxEffects("frozen", { 640, 255 }, false, 1);
}

// 11. Outro takeoff: WHOOSH streams up along the friend's leap, faint at the ground, strong at the friend (world)
static void WordWhoosh(Vector2f takeoffFeet, Vector2f leapTarget)
{
	FxWord w = NewPathWord(LOOK_SOFT, MOTION_TRAIL, true, 0.6f);
	w.fadeTime = 0.5f;
	PathShape s;
	s.sizeStart = 40;  s.sizeEnd = 78;
	s.scaleXStart = 1.3f;  s.scaleXEnd = 1.3f;
	s.alphaStart = 0.35f;  s.alphaEnd = 1;
	s.gap = 0.85f;
	s.stagger = 0.05f;
	Vector2f end = takeoffFeet + (leapTarget - takeoffFeet) * 0.45f;
	Vector2f start = takeoffFeet + Px(-60, 20);
	Vector2f bend = { start.x + (end.x - start.x) * 0.25f, (start.y + end.y) / 2 };
	LayoutOnPath(w, "WHOOSH", MakeCurve(start, bend, end), s);
	StartPathWord(w);
}

// The ship is whole again: KA-CHUNK slams down on an arc over the hull (world)
static void WordShipFixed(Vector2f shipFeet)
{
	FxWord w = NewPathWord(LOOK_ICE, MOTION_SLAM, true, 1.0f);
	PathShape s;
	s.sizeStart = 46;  s.sizeEnd = 46;
	s.scaleXStart = 1.2f;  s.scaleXEnd = 1.2f;
	s.stagger = 0.05f;
	LayoutOnPath(w, "KA-CHUNK", MakeCurve(shipFeet + Px(-150, -150), shipFeet + Px(0, -215), shipFeet + Px(150, -150)), s);
	StartPathWord(w);
}

// 12. Liftoff: VROOM hits the ground under the ship and splashes out both ways, from the middle outwards (world)
static void WordLiftoff(Vector2f shipFeet)
{
	FxWord w = NewPathWord(LOOK_FIRE, MOTION_SLAM, true, 1.2f);
	const char* text = "VROOM";
	const float sizes[5] = { 52, 64, 74, 64, 52 };
	for (int i = 0; i < 5; i++)
	{
		float off = (float)(i - 2);
		AddLetter(w, text[i], shipFeet + Px(off * 64, -12 - fabsf(off) * 14), sizes[i], off * 11, 1.45f, 0.62f, fabsf(off) * 0.07f);
	}
	StartPathWord(w);
}
