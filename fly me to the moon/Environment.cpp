#include "Environment.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <cstdint>

// ============================================================
//  SMALL HELPERS
// ============================================================

// Mix two colours: t = 0 gives a, t = 1 gives b
static Color MixColor(Color a, Color b, float t)
{
    t = max(0.0f, min(1.0f, t));
    return Color((uint8_t)(a.r + (b.r - a.r) * t),
        (uint8_t)(a.g + (b.g - a.g) * t),
        (uint8_t)(a.b + (b.b - a.b) * t),
        (uint8_t)(a.a + (b.a - a.a) * t));
}

// A repeatable "random" number between 0 and 1 for any whole number.
// Same input = same output, so trees/rocks don't jump around every frame.
static float Hash01(int n)
{
    float s = sin((float)n * 12.9898f) * 43758.5453f;
    return s - floor(s);
}

const float PI = 3.14159265f;

static void ClearEnvironment(LevelEnvironment& env)
{
    env.doorStage = 0;       // never start a level in the igloo's dark
    env.doorFade = 0.0f;
    env.solidBlocks.clear();
    env.movingPlatforms.clear();
    env.hazards.clear();
    env.pushables.clear();
    env.buttons.clear();
    env.gates.clear();
    env.checkpoints.clear();
    env.parts.clear();
    env.levers.clear();
    env.dialogues.clear();
    env.chasers.clear();
    env.decor.clear();
    env.pits.clear();
    env.friendFreed = false;
    env.friendRunTimer = 0.0f;
    env.friendCrystalIndex = -1;
    env.fireWallOn = false;
    env.outroDrawsFriend = false;
    env.gameCompleted = false;
}

// ============================================================
//  LEVEL BUILDING HELPERS (all positions are world pixels)
//  Player: PRINCE_W x PRINCE_H (tiny), jumps ~100 px high and ~220 px far (his feet; his size does not change that).
// ============================================================

// Ground from height y down to the bottom of the screen
static void AddGround(LevelEnvironment& env, float x, float y, float w)
{
    env.solidBlocks.push_back({ { x, y }, { w, SCREEN_H + 100.0f - y }, BlockType::SnowGround, PAL_ICE });
}

static void AddBlock(LevelEnvironment& env, float x, float y, float w, float h, BlockType type)
{
    Color c = PAL_DEEP;
    if (type == BlockType::HeavyRock) c = PAL_MAUVE;
    if (type == BlockType::IcePlatform) c = PAL_SKYICE;
    env.solidBlocks.push_back({ { x, y }, { w, h }, type, c });
}

static void AddIcePlatform(LevelEnvironment& env, float x, float y, float w)
{
    AddBlock(env, x, y, w, 22.0f, BlockType::IcePlatform);
}

// A spike valley: a low floor with a row of ice spikes on it
static void AddSpikeValley(LevelEnvironment& env, float x, float w)
{
    AddGround(env, x, 575.0f, w);
    Hazard spikes;
    spikes.position = { x, 552.0f };   // hitbox a bit lower than the drawing (fair)
    spikes.size = { w, 23.0f };
    env.hazards.push_back(spikes);
}

// Spikes sitting on top of a floor at floorY
static void AddSpikesOnFloor(LevelEnvironment& env, float x, float floorY, float w)
{
    Hazard spikes;
    spikes.position = { x, floorY - 20.0f };
    spikes.size = { w, 20.0f };
    env.hazards.push_back(spikes);
}

static void AddMovingPlatform(LevelEnvironment& env, float x, float y, float w,
    float endX, float endY, float speed, float startProgress = 0.0f)
{
    MovingPlatform p;
    p.size = { w, 22.0f };
    p.color = PAL_SKYICE;
    p.startPos = { x, y };
    p.endPos = { endX, endY };
    p.speed = speed;
    p.progress = startProgress;
    p.position = p.startPos + (p.endPos - p.startPos) * startProgress;
    env.movingPlatforms.push_back(p);
}

// A crystal hanging from a ceiling at ceilingY that falls to floorY on a rhythm
static void AddFallingCrystal(LevelEnvironment& env, float x, float ceilingY, float floorY,
    float firstDelay, float waitTime)
{
    Hazard h;
    h.isFalling = true;
    h.size = { 26.0f, 46.0f };
    h.position = { x, ceilingY };
    h.startY = ceilingY;
    h.maxY = floorY - h.size.y;
    h.timer = firstDelay;
    h.waitTime = waitTime;
    env.hazards.push_back(h);
}

// Returns the index of the new pushable
static int AddPushable(LevelEnvironment& env, float x, float floorY, float w, float h,
    PushStyle style, bool canPull)
{
    PushableObject obj;
    obj.position = { x, floorY - h };
    obj.size = { w, h };
    obj.style = style;
    obj.canPull = canPull;
    obj.startPos = obj.position;
    env.pushables.push_back(obj);
    return (int)env.pushables.size() - 1;
}

static void AddCheckpoint(LevelEnvironment& env, float x, float groundY, bool lit = false)
{
    Checkpoint c;
    c.position = { x, groundY };
    c.isLit = lit;
    env.checkpoints.push_back(c);
}

static void AddButton(LevelEnvironment& env, float x, float groundY, float w, int targetId)
{
    Button b;
    b.position = { x, groundY - 12.0f };
    b.size = { w, 12.0f };
    b.targetId = targetId;
    env.buttons.push_back(b);
}

static void AddGate(LevelEnvironment& env, float x, float groundY, float h, int id,
    GateStyle style = GateStyle::Pillar, float w = 32.0f)
{
    Gate g;
    g.position = { x, groundY - h };
    if (style == GateStyle::Bridge) g.position.y = groundY;   // a bridge's top is level with the ground
    g.size = { w, h };
    g.style = style;
    g.id = id;
    env.gates.push_back(g);
}

static void AddDecor(LevelEnvironment& env, float x, float groundY, DecorType type, float scale = 1.0f)
{
    env.decor.push_back({ { x, groundY }, type, scale });
}

// A row of giant snowy trees between x0 and x1 (spacing, size and mirroring vary a little).
// The trees are about 10 to 14 times as tall as the prince: he is tiny in this world.
static void AddTrees(LevelEnvironment& env, float x0, float x1, float groundY, float scale = 1.0f)
{
    int i = (int)x0;
    for (float x = x0; x <= x1; x += 330.0f + Hash01(i) * 260.0f)
    {
        i++;
        DecorType type = (Hash01(i * 3) < 0.5f) ? DecorType::TreeTall : DecorType::TreeBranchy;
        float s = scale * (0.8f + Hash01(i * 7) * 0.4f);
        env.decor.push_back({ { x, groundY + 4.0f }, type, s, Hash01(i * 11) < 0.5f });
    }
}

static void AddTree(LevelEnvironment& env, float x, float groundY, DecorType type, float scale = 1.0f, bool flip = false)
{
    env.decor.push_back({ { x, groundY + 4.0f }, type, scale, flip });
}

// A small hole in the ground (drawn with the artists' pit tile). Returns nothing: the ground on both
// sides is added by the caller, this adds the floor of the hole.
static void AddPit(LevelEnvironment& env, float x, float topY, float w, float depth)
{
    AddGround(env, x, topY + depth, w);
    env.pits.push_back(FloatRect({ x, topY }, { w, depth }));
}

// ============================================================
// LEVEL 1: Crash Site & Crystal Cave   (x = 0 .. 5400)
// teaches: run, jump, PUSH, PULL
// ============================================================
static void BuildLevel1(LevelEnvironment& env)
{
    const float o = LEVEL1_START;

    // ---------------- ZONE A: crash site + run-up (x 0 .. 2100) ----------------
    // A long, safe run first: nothing dangerous until x = 1300 (about 4 seconds of running).
    AddGround(env, o + 0.0f, 500.0f, 1600.0f);
    AddDecor(env, o + 150.0f, 500.0f, DecorType::CrashedShip);
    AddCheckpoint(env, o + 300.0f, 500.0f, true);            // start lantern (already lit)
    AddTree(env, o + 520.0f, 500.0f, DecorType::TreeTall, 1.05f);
    AddTree(env, o + 1080.0f, 500.0f, DecorType::TreeBranchy, 1.0f, true);

    // Interactables preserved from the animation branch: press F near the crashed ship.
    env.dialogues.push_back({ FloatRect({ o + 120.0f, 400.0f }, { 240.0f, 100.0f }),
        { "PRINCE|My poor ship... Three parts are missing: the crystal, the gear and the compass.",
          "PRINCE|They fell somewhere on this giant planet. No parts, no way home. Let's go!" } });

    // The slow scripted ice wave: starts behind you once you begin running
    ChaseWall wave;
    wave.startX = o - 250.0f;
    wave.x = wave.startX;
    wave.triggerX = o + 450.0f;
    wave.stopX = o + 1830.0f;    // stops at the igloo: the prince escapes through its little door
    wave.speed = 135.0f;         // player runs at 300, so it only catches the careless
    wave.width = 320.0f;
    wave.top = 395.0f;
    wave.bottom = 500.0f;
    env.chasers.push_back(wave);

    // (1) Jump rock
    AddBlock(env, o + 1320.0f, 455.0f, 60.0f, 45.0f, BlockType::HeavyRock);

    // (2) Jump gap with spikes at the bottom
    AddSpikeValley(env, o + 1600.0f, 160.0f);
    AddGround(env, o + 1760.0f, 500.0f, 400.0f);

    // ---------------- ZONE B: Crystal Cave, PUSH + climb -> PART 1 (x 1900 .. 3800) ----------------
    // The way in is the igloo: its door is at x ~1880, and the cave starts right behind it.
    env.hasIgloo = true;
    env.iglooFeet = { o + 1840.0f, 500.0f };
    env.iglooHeight = 345.0f;    // big: its door is twice as tall as the prince
    env.caveStartX = o + 1900.0f;
    env.caveEndX = o + 4850.0f;
    AddBlock(env, o + 1900.0f, -100.0f, 2950.0f, 220.0f, BlockType::CaveWall);   // cave ceiling (y up to 120)
    AddBlock(env, o + 2100.0f, 120.0f, 90.0f, 380.0f, BlockType::CaveWall);      // the cave's outer wall: the only way in is the igloo door
    env.iglooExit = { o + 2205.0f, 500.0f };                                     // where the prince comes out, inside the cave

    AddGround(env, o + 2160.0f, 500.0f, 660.0f);                                 // floor up to the dip

    // (3) A crystal falls on a fixed rhythm: watch, then go (one here, two after the lantern)
    AddFallingCrystal(env, o + 2440.0f, 120.0f, 500.0f, 0.4f, 1.5f);

    // (4) Push the rock into the dip. (5) The ceiling is too low to jump over the dip.
    // The rock waits just inside the cave mouth (room to stand in front of it), so the player stops for a
    // moment right where the beast arrives and roars at the entrance.
    // The dip is only 2 px wider than the rock, so once the rock drops in it fills the hole
    // and its top is level with the floor (50 deep = rock height). It is wider than a tiny jump.
    AddPushable(env, o + 2300.0f, 500.0f, 110.0f, 50.0f, PushStyle::Rock, false);
    AddBlock(env, o + 2720.0f, 120.0f, 320.0f, 328.0f, BlockType::CaveWall);     // low ceiling: bottom at y 448 (the rock just fits under)
    AddPit(env, o + 2820.0f, 500.0f, 112.0f, 50.0f);                             // the dip
    AddSpikesOnFloor(env, o + 2822.0f, 550.0f, 108.0f);                          // crystal spikes inside the dip
    AddGround(env, o + 2932.0f, 500.0f, 1868.0f);                                // floor after the dip (to x 4800)

    AddCheckpoint(env, o + 3090.0f, 500.0f);                                     // after the tunnel (the one lantern in the cave)

    // (6) Second rhythm of crystals, then the heavy rock you climb (can't push it)
    AddFallingCrystal(env, o + 3170.0f, 120.0f, 500.0f, 0.0f, 1.7f);
    AddFallingCrystal(env, o + 3250.0f, 120.0f, 500.0f, 0.8f, 1.7f);
    AddBlock(env, o + 3330.0f, 430.0f, 75.0f, 70.0f, BlockType::HeavyRock);
    // (7) PART 1 (crystal) on the high shelf: floor -> heavy rock -> shelf
    AddIcePlatform(env, o + 3440.0f, 345.0f, 230.0f);
    env.parts.push_back({ { o + 3600.0f, 315.0f }, PartType::Crystal });
    AddDecor(env, o + 3500.0f, 345.0f, DecorType::CrystalCluster, 0.5f);

    // ---------------- ZONE C: free the friend (PULL) + exit (x 3800 .. 5400) ----------------

    // (8) The friend is pinned by a chunk of ice on its wing: hold E and walk LEFT to pull it off.
    env.friendPos = { o + 4110.0f, 500.0f };
    env.friendCrystalStartX = o + 4022.0f;
    env.friendCrystalIndex = AddPushable(env, env.friendCrystalStartX, 500.0f, 52.0f, 54.0f, PushStyle::Crystal, true);
    env.dialogues.push_back({ FloatRect({ o + 3930.0f, 400.0f }, { 280.0f, 100.0f }),
        { "LITTLE CREATURE|Please... help me! This ice has my wing, and it is so cold...",
          "PRINCE|Hold on, little one. I will pull it off!" } });

    // (10) The friend's ice shard is stuck in a recess under the exit ledge: PULL it out, use it as a step.
    //      Ledge top is 130 px above the floor (too high), shard top to ledge is only 72.
    AddBlock(env, o + 4640.0f, 370.0f, 70.0f, 70.0f, BlockType::CaveWall);      // overhang (bottom at y 440)
    AddGround(env, o + 4710.0f, 370.0f, 990.0f);                                 // exit ledge (to x 5700)
    AddPushable(env, o + 4655.0f, 500.0f, 45.0f, 58.0f, PushStyle::Crystal, true);

    // (11) Sign -> Level 2 (out of the cave). The next lantern is at the start of Level 2.
    AddDecor(env, o + 5150.0f, 370.0f, DecorType::Signpost);
    AddTree(env, o + 5000.0f, 370.0f, DecorType::TreeBranchy, 0.95f);
    AddTree(env, o + 5330.0f, 370.0f, DecorType::TreeTall, 1.1f, true);
}

// ============================================================
// LEVEL 2: The Giant Mountains   (x = 5400 .. 8500)
// teaches: precise platforming. Difficulty ramps one step at a time.
// ============================================================
static void BuildLevel2(LevelEnvironment& env)
{
    const float o = LEVEL2_START;

    // Start cliff continues from the Level 1 ledge (top y = 370). Short run-up.
    AddGround(env, o + 300.0f, 370.0f, 400.0f);       // (Level 1's ledge covers o+0 .. o+300)
    AddCheckpoint(env, o + 200.0f, 370.0f);           // (1) the one lantern between the cave and the platforms
    AddTree(env, o + 520.0f, 370.0f, DecorType::TreeTall, 1.2f);

    // Spikes cover the whole valley floor
    AddSpikeValley(env, o + 700.0f, 1650.0f);

    // (a little harder than before: narrower platforms, faster movers, spikes on the last cliff)
    AddIcePlatform(env, o + 860.0f, 350.0f, 100.0f);                              // (2) static
    AddMovingPlatform(env, o + 1060.0f, 330.0f, 100.0f, o + 1300.0f, 330.0f, 150.0f); // (3) moves left-right
    AddIcePlatform(env, o + 1480.0f, 300.0f, 45.0f);                              // (4) tiny, precise
    AddMovingPlatform(env, o + 1610.0f, 240.0f, 105.0f, o + 2010.0f, 240.0f, 175.0f); // (5) catch it at its far LEFT
    AddMovingPlatform(env, o + 2200.0f, 200.0f, 70.0f, o + 2200.0f, 390.0f, 115.0f);  // (6) up-down

    // (7) Far cliff with PART 2 (gear) - visible high on the right
    AddGround(env, o + 2350.0f, 230.0f, 750.0f);
    AddSpikesOnFloor(env, o + 2560.0f, 230.0f, 50.0f);                            // (7b) hop over the ice spikes
    env.parts.push_back({ { o + 2700.0f, 195.0f }, PartType::Gear });
    AddTree(env, o + 2520.0f, 230.0f, DecorType::TreeBranchy, 1.3f);
    AddTree(env, o + 2900.0f, 230.0f, DecorType::TreeTall, 1.4f, true);

    // Background beat: the friend glimpsed far away
    AddDecor(env, o + 3020.0f, 230.0f, DecorType::Friend, 0.45f);
}

// ============================================================
// LEVEL 3: The Chase   (x = 8500 .. 13300)
// uses everything: jump, PUSH, PULL, BUTTON. No lantern!
// ============================================================
static void BuildLevel3(LevelEnvironment& env)
{
    const float o = LEVEL3_START;

    // Drop down from the mountain cliff onto the run-up ground
    AddGround(env, o + 0.0f, 460.0f, 700.0f);
    // (no lantern in this level: whoever is caught goes back to the lantern of Level 2)
    AddTrees(env, o + 260.0f, o + 640.0f, 460.0f);

    // The ice beast: spawns on the left and moves right at a fixed speed (no AI)
    ChaseWall beast;
    beast.isBeast = true;
    beast.startX = o - 300.0f;
    beast.x = beast.startX;
    beast.triggerX = o + 260.0f;
    beast.stopX = WORLD_END;
    beast.speed = 62.0f;      // a bit faster than before (harder)
    beast.width = 170.0f;
    beast.top = 300.0f;
    beast.bottom = 600.0f;
    env.chasers.push_back(beast);

    // ---------------- A: moving platforms over spikes ----------------
    AddSpikeValley(env, o + 700.0f, 900.0f);
    AddMovingPlatform(env, o + 760.0f, 420.0f, 95.0f, o + 940.0f, 420.0f, 140.0f);    // left-right
    AddMovingPlatform(env, o + 1070.0f, 300.0f, 80.0f, o + 1070.0f, 450.0f, 120.0f, 0.5f); // up-down
    AddMovingPlatform(env, o + 1230.0f, 380.0f, 95.0f, o + 1450.0f, 380.0f, 155.0f);  // left-right

    // ---------------- B: button -> ice bridge over a spike pit, then a PULL step ----------------
    AddGround(env, o + 1600.0f, 500.0f, 280.0f);
    AddButton(env, o + 1700.0f, 500.0f, 50.0f, 1);    // stand on the BUTTON: the ice bridge grows across
    AddSpikeValley(env, o + 1880.0f, 300.0f);         // too wide to jump
    AddGate(env, o + 1880.0f, 500.0f, 22.0f, 1, GateStyle::Bridge, 300.0f);

    // Crate hidden under a ledge: PULL it out, jump on it to climb the wall
    AddGround(env, o + 2180.0f, 500.0f, 220.0f);
    AddBlock(env, o + 2280.0f, 370.0f, 120.0f, 50.0f, BlockType::CaveWall);   // overhang (bottom at y 420)
    AddGround(env, o + 2400.0f, 370.0f, 300.0f);                               // tall wall, top 130 above the floor
    AddPushable(env, o + 2335.0f, 500.0f, 55.0f, 55.0f, PushStyle::Crate, true);

    // ---------------- C: last jumps (small hops, beast close behind) ----------------
    AddSpikeValley(env, o + 2700.0f, 750.0f);
    // (harder: smaller ledges that go up and down)
    AddIcePlatform(env, o + 2810.0f, 380.0f, 50.0f);
    AddIcePlatform(env, o + 2970.0f, 320.0f, 50.0f);
    AddIcePlatform(env, o + 3130.0f, 390.0f, 50.0f);
    AddIcePlatform(env, o + 3290.0f, 340.0f, 50.0f);

    // ---------------- D: trapped - the friend returns ----------------
    AddGround(env, o + 3450.0f, 460.0f, 1350.0f);
    AddButton(env, o + 3720.0f, 460.0f, 80.0f, 2);     // (5) big BUTTON calls the friend
    env.fireButtonId = 2;
    env.fireWallX = o + 3540.0f;                       // FIRE wall stops the beast here
    AddGate(env, o + 3940.0f, 460.0f, 150.0f, 2, GateStyle::IceWall, 170.0f);   // ice wall: the friend's fire melts it

    env.parts.push_back({ { o + 4200.0f, 420.0f }, PartType::Fin });   // (6) PART 3: fin -> the friend flies you home
    AddTrees(env, o + 4300.0f, o + 4750.0f, 460.0f, 1.1f);
    env.exitZone = FloatRect();                        // no ship here any more: the ending is the ride (Outro.h)
}

// ============================================================
// LEVEL MANAGEMENT & CONTINUOUS PROGRESSION
// ============================================================
int GetLevelAt(float worldX)
{
    if (worldX >= LEVEL3_START) return 3;
    if (worldX >= LEVEL2_START) return 2;
    return 1;
}

string GetLevelName(int levelNumber)
{
    if (levelNumber == 1) return "LEVEL 1 - Crash Site & Crystal Cave";
    if (levelNumber == 2) return "LEVEL 2 - The Giant Mountains";
    return "LEVEL 3 - The Chase";
}

void LoadLevel(LevelEnvironment& env, int levelNumber)
{
    ClearEnvironment(env);
    BuildLevel1(env);
    BuildLevel2(env);
    BuildLevel3(env);

    // Start at the first lantern of the chosen level (1, 2 and 3 keys are handy for testing)
    float levelStart = LEVEL1_START;
    if (levelNumber == 2) levelStart = LEVEL2_START;
    if (levelNumber == 3) levelStart = LEVEL3_START;

    for (Checkpoint& c : env.checkpoints)
    {
        if (c.position.x >= levelStart)
        {
            c.isLit = true;
            env.spawnPoint = { c.position.x - PRINCE_W * 0.5f, c.position.y - PRINCE_H - 1.0f };
            break;
        }
    }
    // Earlier parts count as collected when you skip ahead
    for (ShipPart& p : env.parts)
        p.collected = (p.position.x < levelStart);

    env.levelNumber = levelNumber;
    env.bannerTimer = 3.0f;
    env.caveHidden = (levelNumber == 1);
}

bool IsAtLevelExit(const LevelEnvironment& env, const FloatRect& playerBounds)
{
    for (const ShipPart& p : env.parts)
        if (!p.collected) return false;   // the ship needs all three parts
    return env.exitZone.findIntersection(playerBounds).has_value();
}

bool IsInCave(const LevelEnvironment& env, const FloatRect& playerBounds)
{
    // The continuous world only has one cave (level 1). The audio code uses this
    // to muffle the wind while the player is inside it.
    if (env.caveEndX <= env.caveStartX)
        return false;

    FloatRect cave({ env.caveStartX, 0.0f }, { env.caveEndX - env.caveStartX, SCREEN_H });
    return cave.findIntersection(playerBounds).has_value();
}

// ============================================================
// UPDATE
// ============================================================

// Is this box blocked by anything solid? (used for pushables)
static bool HitsSolid(const LevelEnvironment& env, const FloatRect& box, int ignorePushable)
{
    for (const SolidBlock& b : env.solidBlocks)
        if (box.findIntersection(b.getBounds())) return true;
    for (const Gate& g : env.gates)
        if (g.isSolid() && box.findIntersection(g.getBounds())) return true;
    for (int i = 0; i < (int)env.pushables.size(); i++)
        if (i != ignorePushable && box.findIntersection(env.pushables[i].getBounds())) return true;
    return false;
}

float MovePushable(LevelEnvironment& env, int index, float dx)
{
    if (index < 0 || index >= (int)env.pushables.size() || dx == 0.0f) return 0.0f;
    PushableObject& obj = env.pushables[index];

    // Move in small steps so it stops right at the wall
    float moved = 0.0f;
    float step = (dx > 0.0f) ? 1.0f : -1.0f;
    float remaining = fabs(dx);
    while (remaining > 0.0f)
    {
        float s = min(1.0f, remaining) * step;
        // The ice on the friend's wing only comes off to the left: it can be pulled, not pushed into the friend
        if (index == env.friendCrystalIndex && !env.friendFreed && s > 0.0f) break;
        FloatRect next({ obj.position.x + s, obj.position.y }, obj.size);
        if (HitsSolid(env, next, index)) break;
        obj.position.x += s;
        moved += s;
        remaining -= 1.0f;

        // Nothing underneath any more? Stop sliding and let it drop (the rock falls into the dip)
        FloatRect below({ obj.position.x, obj.position.y + 1.0f }, obj.size);
        if (!HitsSolid(env, below, index)) break;
    }
    return moved;
}

void UpdateEnvironment(LevelEnvironment& env, float dt)
{
    env.time += dt;
    if (env.bannerTimer > 0.0f) env.bannerTimer -= dt;

    // 1. Moving platforms between startPos and endPos
    for (MovingPlatform& p : env.movingPlatforms)
    {
        Vector2f diff = p.endPos - p.startPos;
        float dist = sqrt(diff.x * diff.x + diff.y * diff.y);
        if (dist < 0.001f) continue;

        p.progress += (p.speed / dist) * (float)p.direction * dt;
        if (p.progress >= 1.0f) { p.progress = 1.0f; p.direction = -1; }
        else if (p.progress <= 0.0f) { p.progress = 0.0f; p.direction = 1; }

        Vector2f oldPos = p.position;
        p.position = p.startPos + diff * p.progress;
        p.lastDelta = p.position - oldPos;
    }

    // 2. Falling ceiling crystals: hang -> shake -> fall -> shatter -> grow back
    for (Hazard& h : env.hazards)
    {
        if (!h.isFalling) continue;

        if (h.timer > 0.0f)
        {
            h.timer -= dt;
        }
        else
        {
            h.speed += 1600.0f * dt;               // gravity
            h.position.y += h.speed * dt;
            if (h.position.y >= h.maxY)
            {
                h.position.y = h.startY;
                h.speed = 0.0f;
                h.timer = h.waitTime;
            }
        }
    }

    // 3. Pushables fall with gravity and land on anything solid
    for (int i = 0; i < (int)env.pushables.size(); i++)
    {
        PushableObject& obj = env.pushables[i];
        obj.velocityY = min(obj.velocityY + 1500.0f * dt, 900.0f);
        float dy = obj.velocityY * dt;

        FloatRect next({ obj.position.x, obj.position.y + dy }, obj.size);
        if (HitsSolid(env, next, i))
        {
            // Land exactly on top of the highest thing underneath
            float landY = obj.position.y + dy + obj.size.y;
            for (const SolidBlock& b : env.solidBlocks)
                if (next.findIntersection(b.getBounds())) landY = min(landY, b.position.y);
            for (const Gate& g : env.gates)
                if (g.isSolid() && next.findIntersection(g.getBounds())) landY = min(landY, g.position.y);
            for (int k = 0; k < (int)env.pushables.size(); k++)
                if (k != i && next.findIntersection(env.pushables[k].getBounds()))
                    landY = min(landY, env.pushables[k].position.y);

            obj.position.y = max(obj.position.y, landY - obj.size.y);
            obj.velocityY = 0.0f;
        }
        else
        {
            obj.position.y += dy;
        }

        if (obj.position.y > SCREEN_H + 100.0f)   // fell out of the world: put it back
        {
            obj.position = obj.startPos;
            obj.velocityY = 0.0f;
        }
    }

    // 4. Buttons can also be held down by a crate; gates open and slide into the ground
    for (Button& btn : env.buttons)
    {
        for (const PushableObject& obj : env.pushables)
            if (btn.getBounds().findIntersection(obj.getBounds())) btn.isPressed = true;

        if (btn.isPressed) btn.pressTime += dt;
        if (btn.isPressed)
            for (Gate& g : env.gates)
                if (g.id == btn.targetId) g.isOpen = true;

        if (btn.isPressed && btn.targetId == env.fireButtonId)
            env.fireWallOn = true;
    }
    for (Gate& g : env.gates)
        if (g.isOpen) g.openAmount = min(1.0f, g.openAmount + dt * (g.style == GateStyle::Bridge ? 3.5f : 1.5f));

    // 5. Ice wave / beast move right at a fixed speed
    for (ChaseWall& c : env.chasers)
    {
        if (!c.active) continue;
        c.x = min(c.x + c.speed * dt, c.stopX);
        if (c.isBeast && env.fireWallOn)
            c.x = min(c.x, env.fireWallX - 10.0f);   // the friend's fire wall stops it
    }

    // 6. Freed friend runs off
    if (env.friendFreed) env.friendRunTimer += dt;
}

void UpdateEnvironmentForPlayer(LevelEnvironment& env, const FloatRect& playerBounds)
{
    float px = playerBounds.position.x + playerBounds.size.x * 0.5f;

    // Outside, in front of the igloo, the cave is hidden behind a snowy mountain
    env.caveHidden = env.hasIgloo && px < env.iglooExit.x - 20.0f;

    // Which level are we in? Show the banner when we cross into a new one.
    int level = GetLevelAt(px);
    if (level != env.levelNumber)
    {
        if (level > env.levelNumber) env.bannerTimer = 3.0f;
        env.levelNumber = level;
    }

    // Lantern checkpoints
    for (Checkpoint& c : env.checkpoints)
    {
        if (c.getBounds().findIntersection(playerBounds))
        {
            c.isLit = true;
            if (c.position.x >= env.spawnPoint.x)    // never move the respawn backwards
                env.spawnPoint = { c.position.x - PRINCE_W * 0.5f, c.position.y - PRINCE_H - 1.0f };
        }
    }

    // Ship parts
    for (ShipPart& p : env.parts)
        if (!p.collected && p.getBounds().findIntersection(playerBounds))
            p.collected = true;

    // Start the ice wave / beast when the player runs past its trigger
    for (ChaseWall& c : env.chasers)
    {
        if (!c.active && px > c.triggerX && px < c.stopX && c.x <= c.startX)
        {
            c.active = true;
            c.x = c.startX;
        }
    }

    // The friend is free once the ice has been pulled off its wing (to the left)
    if (!env.friendFreed && env.friendCrystalIndex >= 0)
    {
        if (env.pushables[env.friendCrystalIndex].position.x < env.friendCrystalStartX - 40.0f)
            env.friendFreed = true;
    }

    // All parts + reached the ship = finished
    if (IsAtLevelExit(env, playerBounds))
        env.gameCompleted = true;
}

bool TouchesDeadlyEnvironment(const LevelEnvironment& env, const FloatRect& playerBounds)
{
    for (const Hazard& h : env.hazards)
        if (playerBounds.findIntersection(h.getBounds())) return true;

    for (const ChaseWall& c : env.chasers)
        if (c.active && playerBounds.findIntersection(c.getBounds())) return true;

    return false;
}

void OnPlayerRespawn(LevelEnvironment& env)
{
    // Puzzles ahead of the checkpoint go back to how they started (so you can't get stuck)
    for (int i = 0; i < (int)env.pushables.size(); i++)
    {
        PushableObject& obj = env.pushables[i];
        if (i == env.friendCrystalIndex && env.friendFreed) continue;
        if (obj.startPos.x > env.spawnPoint.x)
        {
            obj.position = obj.startPos;
            obj.velocityY = 0.0f;
        }
    }

    env.doorStage = 0;
    env.doorFade = 0.0f;

    // The ice wave / beast go back to their start and wait for the trigger again
    for (ChaseWall& c : env.chasers)
    {
        c.active = false;
        c.x = c.startX;
    }
}

// ============================================================
// TEXTURES
// ============================================================
// The loaded art, for the drawing helpers that are also used by the cutscenes (friend, beast, ship)
static const EnvironmentTextures* loadedArt = nullptr;

static void LoadArt(ArtImage& art, const string& file, bool repeated = false)
{
    art.loaded = art.texture.loadFromFile(file);
    if (!art.loaded)
    {
        cout << "Could not load " << file << " (drawing simple shapes instead)\n";
        return;
    }
    art.texture.setSmooth(true);
    (void)art.texture.generateMipmap();  // clean edges when a big picture is drawn small
    art.texture.setRepeated(repeated);   // repeated = it can tile (ground, parallax layers)
}

static void LoadCreature(CreatureArt& art, const string& name)
{
    LoadArt(art.body, name + "_body.png");
    LoadArt(art.wing, name + "_wing.png");
}

bool LoadEnvironmentTextures(EnvironmentTextures& textures)
{
    LoadArt(textures.sky, SKY_FILE, true);
    LoadArt(textures.farPeaks, FAR_PEAKS_FILE, true);
    LoadArt(textures.caveMounds, CAVE_MOUNDS_FILE, true);
    LoadArt(textures.moon, MOON_FILE);
    for (int i = 0; i < 3; i++) LoadArt(textures.parts[i], PART_FILES[i]);
    LoadArt(textures.cloud, CLOUD_FILE);
    LoadArt(textures.cloud2, CLOUD2_FILE);
    LoadArt(textures.mountains, MOUNTAINS_FILE, true);
    LoadArt(textures.ground, GROUND_FILE);
    LoadArt(textures.caveFloor, CAVE_FLOOR_FILE);
    LoadArt(textures.caveIcicles, CAVE_ICICLES_FILE);
    LoadArt(textures.spikes, SPIKES_FILE);
    for (int i = 0; i < 3; i++) LoadArt(textures.platforms[i], PLATFORM_FILES[i]);
    LoadArt(textures.bridge, BRIDGE_FILE);
    LoadArt(textures.iceWall, ICE_WALL_FILE);
    LoadArt(textures.iceChunk, ICE_CHUNK_FILE);
    LoadArt(textures.iceShard, ICE_SHARD_FILE);
    LoadArt(textures.flame, FLAME_FILE);
    LoadArt(textures.crate, CRATE_FILE);
    LoadArt(textures.signpost, SIGNPOST_FILE);
    LoadArt(textures.crystals, CRYSTALS_FILE);
    LoadArt(textures.glow, GLOW_FILE);
    LoadArt(textures.buttonStar, BUTTON_STAR_FILE);
    LoadArt(textures.buttonDust, BUTTON_DUST_FILE);
    LoadArt(textures.buttonOrb, BUTTON_ORB_FILE);
    LoadArt(textures.caveRock, CAVE_ROCK_FILE, true);
    LoadArt(textures.caveExit, CAVE_EXIT_FILE);
    LoadArt(textures.snowMountain, SNOW_MOUNTAIN_FILE);
    LoadArt(textures.shipCrashed, SHIP_CRASHED_FILE);
    LoadArt(textures.shipRepaired, SHIP_REPAIRED_FILE);
    LoadCreature(textures.friendArt, FRIEND_FILE);
    LoadCreature(textures.friendSick, FRIEND_SICK_FILE);
    LoadCreature(textures.beast, BEAST_FILE);
    LoadArt(textures.lampOff, LAMP_OFF_FILE);
    LoadArt(textures.lampOn, LAMP_ON_FILE);
    LoadArt(textures.rockBig, ROCK_BIG_FILE);
    LoadArt(textures.rockSmall, ROCK_SMALL_FILE);
    LoadArt(textures.icicle1, ICICLE1_FILE);
    LoadArt(textures.icicle2, ICICLE2_FILE);
    LoadArt(textures.treeTall, TREE_TALL_FILE);
    LoadArt(textures.treeBranchy, TREE_BRANCHY_FILE);
    LoadArt(textures.igloo, IGLOO_FILE);
    LoadArt(textures.caveBack, CAVE_BACK_FILE, true);
    LoadArt(textures.cavePillars, CAVE_PILLARS_FILE, true);
    LoadArt(textures.caveCeiling, CAVE_CEILING_FILE, true);

    // Optional font for the level banner
    const string fonts[] = { "C:/Windows/Fonts/arialbd.ttf", "C:/Windows/Fonts/arial.ttf", "arial.ttf",
                             "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf" };
    for (const string& f : fonts)
    {
        if (textures.font.openFromFile(f)) { textures.hasFont = true; break; }
    }

    loadedArt = &textures;
    return textures.sky.loaded && textures.mountains.loaded && textures.ground.loaded;
}

// ============================================================
// DRAWING - small pieces
// ============================================================
static void DrawBox(RenderTarget& window, Vector2f pos, Vector2f size, Color fill,
    float outline = 0.0f, Color outlineColor = Color::Transparent)
{
    RectangleShape rect(size);
    rect.setPosition(pos);
    rect.setFillColor(fill);
    rect.setOutlineThickness(-outline);
    rect.setOutlineColor(outlineColor);
    window.draw(rect);
}

static void DrawTriangle(RenderTarget& window, Vector2f a, Vector2f b, Vector2f c, Color fill)
{
    ConvexShape tri(3);
    tri.setPoint(0, a);
    tri.setPoint(1, b);
    tri.setPoint(2, c);
    tri.setFillColor(fill);
    window.draw(tri);
}

static void DrawCircle(RenderTarget& window, Vector2f center, float r, Color fill)
{
    CircleShape c(r);
    c.setOrigin({ r, r });
    c.setPosition(center);
    c.setFillColor(fill);
    window.draw(c);
}

// A soft round light (added light), radius in world pixels
static void DrawGlow(RenderTarget& window, Vector2f center, float rx, float ry, Color color, bool added = true)
{
    if (!loadedArt || !loadedArt->glow.loaded) return;
    Sprite s(loadedArt->glow.texture);
    float t = loadedArt->glow.texture.getSize().x * 0.5f;
    s.setOrigin({ t, t });
    s.setScale({ rx / t, ry / t });
    s.setPosition(center);
    s.setColor(color);
    window.draw(s, added ? BlendAdd : BlendAlpha);
}

// A see-through gradient box from one colour to another (left to right, or top to bottom)
static void DrawFade(RenderTarget& window, float x0, float y0, float x1, float y1, Color a, Color b, bool sideways)
{
    VertexArray q(PrimitiveType::TriangleStrip, 4);
    q[0] = Vertex{ { x0, y0 }, a };
    q[1] = Vertex{ { x1, y0 }, sideways ? b : a };
    q[2] = Vertex{ { x0, y1 }, sideways ? a : b };
    q[3] = Vertex{ { x1, y1 }, b };
    window.draw(q);
}

// Little icicles hanging under a block
static void DrawIcicles(RenderTarget& window, float x, float y, float w, float spacing, float len, Color c)
{
    int i = (int)x;
    for (float ix = x + 6.0f; ix < x + w - 8.0f; ix += spacing)
    {
        float l = len * (0.5f + Hash01(i++) * 0.8f);
        DrawTriangle(window, { ix, y }, { ix + 8.0f, y }, { ix + 4.0f, y + l }, c);
    }
}

// ---------- Drawing the artists' pictures ----------

// Picture standing on "feet" (bottom-centre), drawn "height" world pixels tall
static void DrawArtFeet(RenderTarget& window, const ArtImage& art, Vector2f feet, float height,
    bool flip = false, Color tint = Color::White)
{
    Vector2u size = art.texture.getSize();
    float scale = height / (float)size.y;
    Sprite sprite(art.texture);
    sprite.setOrigin({ size.x * 0.5f, (float)size.y });
    sprite.setScale({ flip ? -scale : scale, scale });
    sprite.setPosition(feet);
    sprite.setColor(tint);
    window.draw(sprite);
}

// Picture stretched over a box
static void DrawArtBox(RenderTarget& window, const ArtImage& art, Vector2f pos, Vector2f boxSize,
    bool flip = false, Color tint = Color::White)
{
    Vector2u size = art.texture.getSize();
    Sprite sprite(art.texture);
    float sx = boxSize.x / (float)size.x, sy = boxSize.y / (float)size.y;
    sprite.setScale({ flip ? -sx : sx, sy });
    sprite.setPosition({ flip ? pos.x + boxSize.x : pos.x, pos.y });
    sprite.setColor(tint);
    window.draw(sprite);
}

// A repeating (tiling) picture over a box, lined up with the world so neighbouring boxes match.
// scale = world pixels per picture pixel. texTop / texHeight = which rows of the picture to use.
static void DrawArtTiled(RenderTarget& window, const ArtImage& art, Vector2f pos, Vector2f boxSize, float scale,
    int texTop, int texHeight, Color tint = Color::White)
{
    Vector2u size = art.texture.getSize();
    int left = (int)fmod(pos.x / scale, (float)size.x);
    Sprite sprite(art.texture);
    sprite.setTextureRect(IntRect({ left, texTop }, { (int)ceil(boxSize.x / scale), texHeight }));
    sprite.setScale({ scale, scale });
    sprite.setPosition(pos);
    sprite.setColor(tint);
    window.draw(sprite);
}

static void DrawPine(RenderTarget& window, Vector2f base, float scale, Color body, Color snow)
{
    float h = 110.0f * scale;
    float w = 60.0f * scale;
    DrawBox(window, { base.x - 5.0f * scale, base.y - 14.0f * scale }, { 10.0f * scale, 14.0f * scale }, PAL_MAUVE);
    for (int i = 0; i < 3; i++)
    {
        float top = base.y - h + i * h * 0.25f;
        float bottom = base.y - 12.0f * scale - (2 - i) * h * 0.18f;
        float half = w * (0.35f + i * 0.17f);
        DrawTriangle(window, { base.x, top }, { base.x + half, bottom }, { base.x - half, bottom }, body);
        DrawTriangle(window, { base.x, top }, { base.x + half * 0.45f, top + (bottom - top) * 0.45f },
            { base.x - half * 0.45f, top + (bottom - top) * 0.45f }, snow);
    }
}

// The snowy ground: artist texture if we have it, otherwise coloured layers
// One stretch of painted ground (snow on top, ice below), copies side by side, every second one mirrored
// so the edges always match. Counted from world x = 0 so neighbouring blocks line up.
static void DrawGroundStrip(RenderTarget& window, const ArtImage& art, float x0, float x1, float top, float bottom,
    uint8_t alpha = 255)
{
    Vector2u t = art.texture.getSize();
    const float scale = 0.8f;                       // world pixels per picture pixel
    float tileW = t.x * scale;
    float stripH = t.y * scale;
    float yTop = top - 22.0f * scale;               // the snow line is 22 px down in the picture
    int first = (int)floor(x0 / tileW);
    int last = (int)floor((x1 - 0.01f) / tileW);
    for (int k = first; k <= last; k++)
    {
        float tileLeft = k * tileW;
        float a = max(x0, tileLeft);
        float e = min(x1, tileLeft + tileW);
        int w = max(1, (int)ceil((e - a) / scale));
        int h = (int)min((float)t.y, (bottom - yTop) / scale + 1.0f);
        Sprite part(art.texture);
        if (k % 2 == 0)
        {
            part.setTextureRect(IntRect({ (int)((a - tileLeft) / scale), 0 }, { w, h }));
            part.setScale({ scale, scale });
            part.setPosition({ a, yTop });
        }
        else
        {
            int texLeft = (int)t.x - (int)ceil((e - tileLeft) / scale);
            part.setTextureRect(IntRect({ max(0, texLeft), 0 }, { w, h }));
            part.setScale({ -scale, scale });
            part.setPosition({ e, yTop });
        }
        part.setColor(Color(255, 255, 255, alpha));
        window.draw(part);
        // Deeper than the picture (tall cliffs): repeat the ice body below it (every second copy upside
        // down so there is no seam)
        const int bodyTop = 184, bodyRows = (int)t.y - bodyTop;
        int texX = (k % 2 == 0) ? (int)((a - tileLeft) / scale) : max(0, (int)t.x - (int)ceil((e - tileLeft) / scale));
        float y = yTop + stripH - 1.0f;
        for (int n = 0; y < bottom && n < 12; n++)
        {
            Sprite deep(art.texture);
            int rows = (int)min((float)bodyRows, (bottom - y) / scale + 1.0f);
            bool upside = (n % 2 == 0);
            deep.setTextureRect(IntRect({ texX, upside ? (int)t.y - rows : bodyTop }, { w, rows }));
            deep.setScale({ (k % 2 == 0) ? scale : -scale, upside ? -scale : scale });
            deep.setPosition({ (k % 2 == 0) ? a : e, upside ? y + rows * scale : y });
            deep.setColor(Color(255, 255, 255, alpha));
            window.draw(deep);
            y += (rows - 1.0f) * scale;
        }
    }
}

static void DrawSnowGround(RenderTarget& window, const SolidBlock& b, const EnvironmentTextures& textures,
    const LevelEnvironment& env)
{
    if (textures.ground.loaded)
    {
        // Inside the cave the ground uses the cave's painted floor, outside the snowy ground
        float x0 = b.position.x, x1 = b.position.x + b.size.x, top = b.position.y, bottom = b.position.y + b.size.y;
        float c0 = max(x0, env.caveStartX), c1 = min(x1, env.caveEndX);
        if (c1 > c0 && !env.caveHidden && textures.caveFloor.loaded)
        {
            const float BLEND = 160.0f;   // at the exit the cave floor turns into snow little by little
            float c2 = (x1 > c1) ? min(x1, c1 + 40.0f) : c1;
            if (c0 > x0) DrawGroundStrip(window, textures.ground, x0, c0, top, bottom);
            DrawGroundStrip(window, textures.caveFloor, c0, c2, top, bottom);
            if (x1 > c2) DrawGroundStrip(window, textures.ground, c2, x1, top, bottom);
            for (float s = 0; s < BLEND && x1 > c1; s += 8.0f)
                DrawGroundStrip(window, textures.ground, max(c0, c2 - BLEND + s), max(c0, c2 - BLEND + s) + 8.0f, top, bottom,
                    (uint8_t)(255.0f * (s + 4.0f) / BLEND));
        }
        else
            DrawGroundStrip(window, textures.ground, x0, x1, top, bottom);

        // Deeper ice is darker, and a cliff's sides are rounded by a shadow and a thin lit edge
        if (bottom - top > 60.0f) DrawFade(window, x0, top + 60.0f, x1, bottom, Color(14, 44, 86, 0), Color(10, 18, 50, 120), false);
        for (int side = 0; side < 2; side++)
        {
            float x = side == 0 ? x0 : x1, in = side == 0 ? 1.0f : -1.0f;
            bool cliff = true;   // does the ground go on at (almost) this height or higher?
            for (const SolidBlock& n : env.solidBlocks)
                if (n.type == BlockType::SnowGround && x - in >= n.position.x && x - in <= n.position.x + n.size.x
                    && n.position.y <= top + 20.0f) cliff = false;
            if (!cliff) continue;
            DrawFade(window, x, top + 10.0f, x + in * 26.0f, bottom, Color(12, 40, 80, 120), Color(12, 40, 80, 0), true);
            DrawFade(window, x, top + 4.0f, x + in * 3.0f, bottom, Color(210, 240, 255, 190), Color(160, 215, 245, 60), true);
        }
        return;
    }

    DrawBox(window, b.position, b.size, PAL_ICE);
    int i = (int)b.position.x;
    for (float x = b.position.x + 20.0f; x < b.position.x + b.size.x - 10.0f; x += 70.0f)
    {
        float crackY = b.position.y + 25.0f + Hash01(i) * 20.0f;
        float crackH = 40.0f + Hash01(i + 1) * 40.0f;
        i += 2;
        DrawBox(window, { x, crackY }, { 4.0f, crackH }, Color(60, 115, 160));
    }
    DrawBox(window, { b.position.x, b.position.y - 4.0f }, { b.size.x, 16.0f }, PAL_SNOW);
    DrawBox(window, { b.position.x, b.position.y + 12.0f }, { b.size.x, 4.0f }, PAL_FROST);
}



static void DrawIcePlatform(RenderTarget& window, Vector2f pos, Vector2f size, const EnvironmentTextures& textures)
{
    // Snow on top, blue ice below, the artists' icicles under it (3 pictures: narrow, normal, wide)
    const ArtImage& art = textures.platforms[size.x < 72.0f ? 0 : size.x < 160.0f ? 1 : 2];
    if (art.loaded)
    {
        Vector2u t = art.texture.getSize();
        float k = (size.x + 8.0f) / (float)t.x;
        DrawArtBox(window, art, { pos.x - 4.0f, pos.y - 13.0f * k }, { size.x + 8.0f, t.y * k });
        return;
    }
    DrawIcicles(window, pos.x, pos.y + size.y - 2.0f, size.x, 14.0f, 14.0f, PAL_SKYICE);
    DrawBox(window, pos, size, PAL_SKYICE, 2.0f, PAL_ICE);
    DrawBox(window, { pos.x, pos.y - 3.0f }, { size.x, 8.0f }, PAL_SNOW);
    DrawBox(window, { pos.x + 8.0f, pos.y + 9.0f }, { size.x * 0.35f, 3.0f }, Color(255, 255, 255, 120));
}

static void DrawCaveWall(RenderTarget& window, const SolidBlock& b, const EnvironmentTextures& textures)
{
    if (textures.caveRock.loaded && textures.caveCeiling.loaded)
    {
        // One painted mass of purple rock: the texture is lined up with the world, darker towards the top,
        // and the sides are a little uneven instead of ruler-straight
        const float texScale = 1.5f;   // picture pixels per world pixel
        const int rows = max(2, (int)(b.size.y / 14.0f));
        VertexArray rock(PrimitiveType::TriangleStrip);
        for (int i = 0; i <= rows; i++)
        {
            float t = i / (float)rows, y = b.position.y + b.size.y * t;
            float left = b.position.x - 9.0f * Hash01((int)b.position.x + i * 7);
            float right = b.position.x + b.size.x + 9.0f * Hash01((int)b.position.x + i * 11 + 3);
            float shade = 0.42f + 0.40f * max(0.0f, min(1.0f, (y + 40.0f) / 480.0f));
            Color c((uint8_t)(255 * shade), (uint8_t)(255 * shade), (uint8_t)(255 * shade));
            rock.append(Vertex{ { left, y }, c, { left * texScale, y * texScale } });
            rock.append(Vertex{ { right, y }, c, { right * texScale, y * texScale } });
        }
        window.draw(rock, RenderStates(&textures.caveRock.texture));
        const float scale = 0.5f;
        float bandH = textures.caveCeiling.texture.getSize().y * scale;
        // Under the high cave roof the stalactites hang down freely; under low blocks (tunnels) only a
        // little, so the opening still looks as tall as it really is.
        float hang = (b.position.y + b.size.y < 300.0f) ? bandH * 0.7f : 16.0f;
        float shown = hang + bandH * 0.3f;
        DrawArtTiled(window, textures.caveCeiling, { b.position.x, b.position.y + b.size.y - bandH * 0.3f },
            { b.size.x, shown }, scale, 0, (int)(shown / scale));
        return;
    }
    DrawBox(window, b.position, b.size, PAL_DEEP);
    DrawIcicles(window, b.position.x, b.position.y + b.size.y, b.size.x, 22.0f, 22.0f, PAL_SKYICE);
}

static void DrawHeavyRock(RenderTarget& window, const SolidBlock& b, const EnvironmentTextures& textures)
{
    if (textures.rockBig.loaded)
    {
        // A bit bigger than the hitbox so the snowy top sits right on it
        DrawArtBox(window, textures.rockBig, { b.position.x - 8.0f, b.position.y - 8.0f }, { b.size.x + 16.0f, b.size.y + 10.0f },
            (int)b.position.x % 2 == 0);
        return;
    }
    DrawBox(window, b.position, b.size, PAL_MAUVE, 3.0f, Color(0x6E, 0x60, 0x6A));
    DrawBox(window, { b.position.x + 6.0f, b.position.y + 6.0f }, { b.size.x * 0.4f, 6.0f }, Color(0xB8, 0xA8, 0xB0));
    DrawBox(window, { b.position.x, b.position.y - 4.0f }, { b.size.x, 8.0f }, PAL_SNOW);
}

static void DrawSpikes(RenderTarget& window, const Hazard& h, const EnvironmentTextures& textures)
{
    float baseY = h.position.y + h.size.y;
    if (textures.spikes.loaded)
    {
        // The artists' ice crystals, side by side (drawn a little taller than the hitbox: near misses feel fair)
        Vector2u t = textures.spikes.texture.getSize();
        float w = 62.0f;
        float hgt = w * t.y / (float)t.x;
        int count = max(1, (int)round(h.size.x / w));
        float step = h.size.x / count;
        bool onSnow = h.size.x < 120.0f;   // small patches on the snow need to stand out more
        if (onSnow)
        {
            CircleShape shadow(h.size.x * 0.6f, 24);   // a dark patch under them
            shadow.setOrigin({ h.size.x * 0.6f, h.size.x * 0.6f });
            shadow.setScale({ 1.0f, 6.0f / (h.size.x * 0.6f) });
            shadow.setPosition({ h.position.x + h.size.x * 0.5f, baseY });
            shadow.setFillColor(Color(30, 50, 90, 120));
            window.draw(shadow);
        }
        for (int i = 0; i < count; i++)
            DrawArtFeet(window, textures.spikes, { h.position.x + step * (i + 0.5f), baseY + 6.0f }, onSnow ? hgt * 1.3f : hgt,
                i % 2 == 1, Color::White);
        return;
    }
    float spikeH = h.size.y + 8.0f;
    int i = (int)h.position.x;
    for (float x = h.position.x; x < h.position.x + h.size.x - 4.0f; x += 16.0f)
    {
        float tall = spikeH * (0.75f + Hash01(i++) * 0.35f);
        DrawTriangle(window, { x, baseY }, { x + 16.0f, baseY }, { x + 8.0f, baseY - tall }, PAL_SKYICE);
        DrawTriangle(window, { x + 5.0f, baseY }, { x + 9.0f, baseY }, { x + 8.0f, baseY - tall + 4.0f }, PAL_SNOW);
    }
}

static void DrawFallingCrystal(RenderTarget& window, const Hazard& h, float time, const EnvironmentTextures& textures)
{
    const ArtImage& icicle = ((int)h.position.x / 10) % 2 == 0 ? textures.icicle1 : textures.icicle2;
    if (icicle.loaded)
    {
        if (textures.caveIcicles.loaded)   // the cluster it grows from, on the ceiling
            DrawArtBox(window, textures.caveIcicles, { h.position.x + h.size.x * 0.5f - 34.0f, h.startY - 10.0f }, { 68.0f, 38.0f });
        float shake = (h.timer > 0.0f && h.timer < h.shakeTime) ? sin(time * 70.0f) * 2.5f : 0.0f;
        float drawW = h.size.x + 14.0f;
        float drawH = h.size.y + 14.0f;
        DrawArtBox(window, icicle, { h.position.x - 7.0f + shake, h.position.y - 6.0f }, { drawW, drawH });
        float closeness = (h.position.y - h.startY) / max(1.0f, h.maxY - h.startY);
        uint8_t a = (uint8_t)(h.timer > 0.0f ? 60 : 60 + 120 * closeness);
        DrawBox(window, { h.position.x - 5.0f, h.maxY + h.size.y - 3.0f }, { h.size.x + 10.0f, 5.0f }, Color(10, 15, 30, a));
        return;
    }
    // Ice cluster that stays on the ceiling (shows where crystals come from)
    float cx = h.position.x + h.size.x * 0.5f;
    DrawTriangle(window, { cx - 22.0f, h.startY }, { cx + 22.0f, h.startY }, { cx, h.startY + 16.0f }, PAL_FROST);

    // Shake as a warning just before it drops
    float shake = 0.0f;
    bool hanging = (h.timer > 0.0f);
    if (hanging && h.timer < h.shakeTime) shake = sin(time * 70.0f) * 2.5f;

    Vector2f p = { h.position.x + shake, h.position.y };
    ConvexShape crystal(4);
    crystal.setPoint(0, { p.x, p.y });
    crystal.setPoint(1, { p.x + h.size.x, p.y });
    crystal.setPoint(2, { p.x + h.size.x * 0.75f, p.y + h.size.y * 0.55f });
    crystal.setPoint(3, { p.x + h.size.x * 0.5f, p.y + h.size.y });
    crystal.setFillColor(Color(150, 225, 255));
    crystal.setOutlineThickness(2.0f);
    crystal.setOutlineColor(PAL_SNOW);
    window.draw(crystal);

    // Shadow on the floor where it will land (grows while it falls)
    float closeness = (h.position.y - h.startY) / max(1.0f, h.maxY - h.startY);
    uint8_t a = (uint8_t)(hanging ? 60 : 60 + 120 * closeness);
    RectangleShape shadow({ h.size.x + 10.0f, 5.0f });
    shadow.setPosition({ h.position.x - 5.0f, h.maxY + h.size.y - 3.0f });
    shadow.setFillColor(Color(10, 15, 30, a));
    window.draw(shadow);
}

static void DrawPushable(RenderTarget& window, const PushableObject& obj, const EnvironmentTextures& textures)
{
    Vector2f p = obj.position, s = obj.size;
    if (obj.style == PushStyle::Rock && textures.rockSmall.loaded)
    {
        DrawArtBox(window, textures.rockSmall, { p.x - 6.0f, p.y - 8.0f }, { s.x + 12.0f, s.y + 10.0f });
    }
    else if (obj.style == PushStyle::Rock)
    {
        DrawBox(window, p, s, Color(0x8A, 0x7A, 0x86), 3.0f, Color(0x5E, 0x52, 0x5C));
        DrawBox(window, { p.x + 10.0f, p.y + 8.0f }, { s.x * 0.5f, 6.0f }, Color(0xB0, 0xA0, 0xAA));
        DrawBox(window, { p.x + s.x * 0.6f, p.y + s.y * 0.5f }, { 3.0f, s.y * 0.4f }, Color(0x5E, 0x52, 0x5C));
        DrawBox(window, { p.x + 4.0f, p.y - 3.0f }, { s.x - 8.0f, 6.0f }, PAL_SNOW);
    }
    else if (obj.style == PushStyle::Crate && textures.crate.loaded)
    {
        DrawArtBox(window, textures.crate, { p.x - 1.0f, p.y - 2.0f }, { s.x + 2.0f, s.y + 4.0f });
    }
    else if (obj.style == PushStyle::Crystal && textures.iceChunk.loaded)
    {
        // A cold light behind it, so the player sees it can be used
        DrawGlow(window, { p.x + s.x * 0.5f, p.y + s.y * 0.5f }, s.x * 1.3f, s.y * 1.2f, Color(90, 170, 255, 70));
        DrawArtBox(window, textures.iceChunk, { p.x - 6.0f, p.y - 10.0f }, { s.x + 12.0f, s.y + 13.0f });
    }
    else if (obj.style == PushStyle::Crate)
    {
        Color wood(170, 115, 65), dark(110, 70, 40);
        DrawBox(window, p, s, wood, 3.0f, dark);
        DrawBox(window, { p.x, p.y + s.y * 0.5f - 2.0f }, { s.x, 4.0f }, dark);
        RectangleShape plank({ sqrt(s.x * s.x + s.y * s.y) - 6.0f, 4.0f });
        plank.setPosition({ p.x + 3.0f, p.y + 3.0f });
        plank.setRotation(degrees(atan2(s.y, s.x) * 180.0f / 3.14159f));
        plank.setFillColor(dark);
        window.draw(plank);
        DrawBox(window, { p.x, p.y - 2.0f }, { s.x, 4.0f }, PAL_SNOW);
    }
    else // Crystal
    {
        ConvexShape c(6);
        c.setPoint(0, { p.x + s.x * 0.5f, p.y });
        c.setPoint(1, { p.x + s.x, p.y + s.y * 0.25f });
        c.setPoint(2, { p.x + s.x, p.y + s.y });
        c.setPoint(3, { p.x, p.y + s.y });
        c.setPoint(4, { p.x, p.y + s.y * 0.25f });
        c.setPoint(5, { p.x + s.x * 0.5f, p.y });
        c.setFillColor(Color(130, 220, 255, 230));
        c.setOutlineThickness(2.0f);
        c.setOutlineColor(PAL_SNOW);
        window.draw(c);
        DrawBox(window, { p.x + s.x * 0.3f, p.y + s.y * 0.3f }, { 4.0f, s.y * 0.5f }, Color(255, 255, 255, 150));
    }
}

static void DrawButton(RenderTarget& window, const Button& btn, const EnvironmentTextures& textures, float time)
{
    if (textures.buttonStar.loaded && textures.buttonOrb.loaded)
    {
        // The ice star lies on the ground: its crystals turn slowly, the sparkles drift the other way and the
        // ball bobs, waiting. Stepped on: the ball drops in, the star spins up, rings of light run outwards.
        float t = btn.pressTime;
        bool on = btn.isPressed;
        float squeeze = on ? exp(-t * 5.0f) : 0.0f;                   // the push: flat first, then back up
        float size = btn.size.x + 40.0f;
        float k = size / 340.0f * (1.0f - 0.25f * squeeze * cos(t * 22.0f));
        Vector2f c = { btn.position.x + btn.size.x * 0.5f, btn.position.y + btn.size.y - size * 0.13f };
        float wait = 0.5f + 0.5f * sin(time * 2.6f);                  // slow breathing while it waits
        float spin = time * 14.0f + (on ? 540.0f * (1.0f - exp(-t * 1.6f)) + t * 30.0f : 0.0f);
        uint8_t glow = (uint8_t)(on ? 150 + 60 * sin(time * 5.0f) : 50 + 55 * wait);

        DrawGlow(window, c, size * 0.8f, size * 0.36f, on ? Color(110, 200, 255, glow) : Color(120, 150, 255, glow));
        if (on)   // a pillar of light rises out of it
        {
            float h = 260.0f * (1.0f - exp(-t * 4.0f)), a = 70.0f + 110.0f * exp(-t * 1.5f);
            VertexArray beam(PrimitiveType::TriangleStrip, 6);
            Color mid(150, 215, 255, (uint8_t)a), edge(150, 215, 255, 0);
            for (int i = 0; i < 3; i++)
            {
                float x = c.x + (i - 1) * size * 0.34f;
                beam[i * 2] = Vertex{ { x, c.y - h }, edge };
                beam[i * 2 + 1] = Vertex{ { x, c.y }, i == 1 ? mid : edge };
            }
            window.draw(beam, BlendAdd);
            for (int i = 0; i < 3; i++)   // three rings when it is pressed
            {
                float u = (t - i * 0.16f) / 0.7f;
                if (u <= 0.0f || u >= 1.0f) continue;
                CircleShape ring(size * (0.2f + 0.9f * u), 48);
                ring.setOrigin({ ring.getRadius(), ring.getRadius() });
                ring.setPosition(c);
                ring.setScale({ 1.0f, 0.36f });
                ring.setFillColor(Color::Transparent);
                ring.setOutlineThickness(4.0f * (1.0f - u) + 1.0f);
                ring.setOutlineColor(Color(200, 235, 255, (uint8_t)(220 * (1.0f - u))));
                window.draw(ring, BlendAdd);
            }
        }
        auto layer = [&](const ArtImage& art, float angle, float scale, float flat, Vector2f at, Color tint)
        {
            Transform m;
            m.translate(at).scale({ scale, scale * flat }).rotate(degrees(angle));   // turned first, then laid on the ground
            Sprite s(art.texture);
            s.setOrigin({ art.texture.getSize().x * 0.5f, art.texture.getSize().y * 0.5f });
            s.setColor(tint);
            window.draw(s, RenderStates(m));
        };
        Color tint = on ? Color::White : Color((uint8_t)(185 + 45 * wait), (uint8_t)(195 + 40 * wait), 255);
        layer(textures.buttonDust, -spin * 1.7f, k * 1.7f, 0.42f, c, tint);
        layer(textures.buttonStar, spin, k * 1.7f * (on ? 1.0f : 0.94f + 0.04f * wait), 0.42f, c, tint);
        float bob = on ? 3.0f - 9.0f * (1.0f - exp(-t * 3.0f)) + 2.0f * sin(time * 4.0f) : -5.0f - 3.0f * wait;
        layer(textures.buttonOrb, 0.0f, k * 1.9f, 1.0f, { c.x, c.y + bob }, Color::White);
        DrawGlow(window, { c.x, c.y + bob }, size * 0.24f, size * 0.24f, Color(170, 200, 255, glow));
        return;
    }
    float capH = btn.isPressed ? 4.0f : btn.size.y;
    Color cap = btn.isPressed ? Color(120, 230, 140) : Color(255, 200, 70);
    DrawBox(window, { btn.position.x + 6.0f, btn.position.y + btn.size.y - capH }, { btn.size.x - 12.0f, capH }, cap,
        2.0f, Color(90, 70, 40));
    DrawBox(window, { btn.position.x, btn.position.y + btn.size.y - 4.0f }, { btn.size.x, 4.0f }, Color(70, 60, 60));
}

static void DrawGate(RenderTarget& window, const Gate& g, const EnvironmentTextures& textures, float time)
{
    if (g.style == GateStyle::Bridge)
    {
        // The ice bridge grows out of the left edge across the pit
        float w = g.size.x * g.openAmount;
        if (w < 1.0f) return;
        Vector2f p = g.position;
        if (textures.bridge.loaded)
        {
            Vector2u t = textures.bridge.texture.getSize();
            float k = (g.size.x + 8.0f) / (float)t.x;
            Sprite s(textures.bridge.texture, IntRect({ 0, 0 }, { (int)(t.x * g.openAmount), (int)t.y }));
            s.setScale({ k, k });
            s.setPosition({ p.x - 4.0f, p.y - 13.0f * k });
            window.draw(s);
            if (g.openAmount < 1.0f) DrawGlow(window, { p.x + w, p.y + 10.0f }, 50.0f, 50.0f, Color(170, 225, 255, 200));   // the freezing tip
            return;
        }
        DrawIcicles(window, p.x, p.y + g.size.y - 2.0f, w, 18.0f, 16.0f, PAL_SKYICE);
        DrawBox(window, p, { w, g.size.y }, Color(150, 215, 240, 240), 2.0f, PAL_ICE);
        DrawBox(window, { p.x, p.y - 3.0f }, { w, 8.0f }, PAL_SNOW);
        DrawBox(window, { p.x + 10.0f, p.y + 10.0f }, { w * 0.4f, 3.0f }, Color(255, 255, 255, 130));
        return;
    }
    if (g.style == GateStyle::IceWall)
    {
        // A big frozen mound of ice crystals that melts down into the ground when the friend's fire is lit
        float h = g.size.y * (1.0f - g.openAmount);
        if (h < 1.0f) return;
        float bottom = g.position.y + g.size.y;
        if (textures.iceWall.loaded)
        {
            float melt = g.openAmount;
            float shake = (g.isOpen && melt < 1.0f) ? sin(time * 60.0f) * 1.5f : 0.0f;
            DrawGlow(window, { g.position.x + g.size.x * 0.5f, bottom - h * 0.4f }, g.size.x * 0.9f, h * 0.9f, Color(80, 150, 230, 60));
            DrawArtBox(window, textures.iceWall, { g.position.x - 14.0f + shake, bottom - h - 22.0f * (1.0f - melt) + 6.0f },
                { g.size.x + 28.0f, h + 22.0f * (1.0f - melt) }, false, Color(255, 255, 255, (uint8_t)(255 * min(1.0f, 2.0f - 2.0f * melt))));
            if (g.isOpen)
                for (int k = 0; k < 14; k++)   // melting drops and steam
                {
                    float t = fmod(time * 1.3f + Hash01(k * 5), 1.0f);
                    float x = g.position.x + Hash01(k) * g.size.x;
                    DrawCircle(window, { x, bottom - h * (1.0f - t) }, 2.5f, Color(200, 240, 255, (uint8_t)(230 * (1 - t))));
                    DrawGlow(window, { x, bottom - h - t * 60.0f }, 16.0f + 22.0f * t, 14.0f + 18.0f * t, Color(235, 245, 255, (uint8_t)(110 * (1 - t))), false);
                }
            return;
        }
        float cx = g.position.x + g.size.x * 0.5f;
        float rx = g.size.x * 0.5f + 10.0f;
        ConvexShape mound(24);
        for (int k = 0; k < 24; k++)
        {
            float ang = 3.14159f * k / 23.0f;               // half an ellipse, left to right over the top
            mound.setPoint(k, { cx - cos(ang) * rx, bottom - sin(ang) * h });
        }
        mound.setFillColor(Color(150, 215, 240, 240));
        mound.setOutlineThickness(3.0f);
        mound.setOutlineColor(PAL_SNOW);
        window.draw(mound);
        // big crystal points sticking out of it
        float heights[] = { 0.55f, 0.9f, 0.7f, 0.45f };
        float offsets[] = { -0.55f, -0.15f, 0.25f, 0.6f };
        for (int k = 0; k < 4; k++)
        {
            float x = cx + offsets[k] * rx;
            float top = bottom - h * heights[k] - 30.0f * (1.0f - g.openAmount);
            DrawTriangle(window, { x - 16.0f, bottom - h * heights[k] * 0.5f }, { x + 16.0f, bottom - h * heights[k] * 0.5f },
                { x, top }, Color(180, 235, 255, 230));
            DrawTriangle(window, { x - 4.0f, bottom - h * heights[k] * 0.5f }, { x + 2.0f, bottom - h * heights[k] * 0.5f },
                { x, top + 6.0f }, Color(255, 255, 255, 160));
        }
        if (g.isOpen)   // melting drops
            for (int k = 0; k < 6; k++)
            {
                float t = fmod(time * 1.5f + k * 0.17f, 1.0f);
                DrawCircle(window, { g.position.x + 10.0f + k * g.size.x / 6.0f, bottom - h + t * h }, 3.0f,
                    Color(200, 240, 255, (uint8_t)(220 * (1 - t))));
            }
        return;
    }

    // Pillar: slides down into the ground when open (the ground is drawn after it, hiding the bottom)
    float drop = g.size.y * g.openAmount;
    Vector2f p = { g.position.x, g.position.y + drop };
    DrawBox(window, p, g.size, Color(120, 200, 235, 220), 3.0f, PAL_SNOW);
    for (float y = p.y + 30.0f; y < p.y + g.size.y; y += 40.0f)
    {
        DrawBox(window, { p.x + 4.0f, y }, { g.size.x - 8.0f, 3.0f }, PAL_SNOW);
        DrawCircle(window, { p.x + g.size.x * 0.5f, y + 18.0f }, 4.0f, Color(255, 210, 90));
    }
}

static void DrawCheckpoint(RenderTarget& window, const Checkpoint& c, float time, const EnvironmentTextures& textures)
{
    Vector2f b = c.position;
    const ArtImage& lamp = c.isLit ? textures.lampOn : textures.lampOff;
    if (lamp.loaded)
    {
        if (c.isLit)   // light around the lamp (added light)
        {
            float flicker = 0.85f + 0.15f * sin(time * 9.0f + b.x);
            DrawGlow(window, { b.x, b.y - 92.0f }, 70.0f * flicker, 70.0f * flicker, Color(120, 210, 255, 45));
        }
        DrawArtFeet(window, lamp, { b.x, b.y + 3.0f }, 112.0f);
        return;
    }
    DrawBox(window, { b.x - 3.0f, b.y - 90.0f }, { 6.0f, 90.0f }, Color(70, 55, 55));
    DrawBox(window, { b.x - 3.0f, b.y - 90.0f }, { 22.0f, 5.0f }, Color(70, 55, 55));
    if (c.isLit)
    {
        float flicker = 0.85f + 0.15f * sin(time * 9.0f + b.x);
        DrawCircle(window, { b.x + 16.0f, b.y - 72.0f }, 34.0f * flicker, Color(255, 210, 120, 45));
        DrawCircle(window, { b.x + 16.0f, b.y - 72.0f }, 18.0f * flicker, Color(255, 220, 140, 80));
    }
    DrawBox(window, { b.x + 8.0f, b.y - 85.0f }, { 16.0f, 24.0f },
        c.isLit ? Color(255, 215, 120) : Color(90, 100, 120), 2.0f, Color(60, 45, 45));
}

static void DrawShipPart(RenderTarget& window, const ShipPart& part, float time)
{
    if (part.collected) return;
    Vector2f p = { part.position.x, part.position.y + sin(time * 3.0f + part.position.x) * 5.0f };
    float pulse = 1.0f + 0.12f * sin(time * 4.0f);
    DrawGlow(window, p, 62.0f * pulse, 62.0f * pulse, Color(255, 215, 130, 150));
    for (int i = 0; i < 5; i++)   // small sparkles circle it
    {
        float a = time * 1.2f + i * 1.2566f;
        DrawGlow(window, { p.x + cos(a) * 34.0f, p.y + sin(a) * 12.0f }, 7.0f, 7.0f, Color(255, 245, 200, (uint8_t)(150 + 100 * sin(time * 5.0f + i))));
    }

    // The artists' part art (from Tools.png), standing on the bottom of the glow
    int index = (part.type == PartType::Crystal) ? 0 : (part.type == PartType::Gear) ? 1 : 2;
    if (loadedArt != nullptr && loadedArt->parts[index].loaded)
    {
        float height = (index == 0) ? 46.0f : (index == 1) ? 26.0f : 38.0f;
        DrawArtFeet(window, loadedArt->parts[index], { p.x, p.y + height * 0.5f }, height);
        return;
    }

    if (part.type == PartType::Crystal)
    {
        ConvexShape c(4);
        c.setPoint(0, { p.x, p.y - 20.0f });
        c.setPoint(1, { p.x + 12.0f, p.y });
        c.setPoint(2, { p.x, p.y + 20.0f });
        c.setPoint(3, { p.x - 12.0f, p.y });
        c.setFillColor(Color(90, 220, 255));
        c.setOutlineThickness(2.0f);
        c.setOutlineColor(PAL_SNOW);
        window.draw(c);
    }
    else if (part.type == PartType::Gear)
    {
        for (int i = 0; i < 8; i++)
        {
            RectangleShape tooth({ 8.0f, 36.0f });
            tooth.setOrigin({ 4.0f, 18.0f });
            tooth.setPosition(p);
            tooth.setRotation(degrees(i * 22.5f + time * 60.0f));
            tooth.setFillColor(Color(240, 180, 60));
            window.draw(tooth);
        }
        DrawCircle(window, p, 13.0f, Color(250, 200, 80));
        DrawCircle(window, p, 5.0f, Color(150, 100, 40));
    }
    else // Fin
    {
        DrawTriangle(window, { p.x - 16.0f, p.y + 16.0f }, { p.x + 18.0f, p.y + 16.0f }, { p.x + 10.0f, p.y - 20.0f },
            Color(225, 80, 80));
        DrawBox(window, { p.x - 16.0f, p.y + 12.0f }, { 34.0f, 4.0f }, Color(150, 40, 50));
    }
}

// An oval (a circle stretched by rx / ry), optionally turned by "angle" degrees
static void DrawOval(RenderTarget& window, Vector2f center, float rx, float ry, Color fill, float angle = 0.0f,
    float outline = 0.0f, Color outlineColor = Color::Transparent)
{
    CircleShape c(rx);
    c.setOrigin({ rx, rx });
    c.setScale({ 1.0f, ry / rx });
    c.setPosition(center);
    c.setRotation(degrees(angle));
    c.setFillColor(fill);
    c.setOutlineThickness(outline);
    c.setOutlineColor(outlineColor);
    window.draw(c);
}

static Color WithAlpha(Color c, uint8_t alpha)
{
    c.a = (uint8_t)(c.a * alpha / 255);
    return c;
}

// A creature made of a body and a wing (pictures of 660 x 660, feet at 300,608, shoulder at 250,430).
// k = world pixels per picture pixel, flap = wing angle, lean = tips the whole body forward, squash = 0 normal,
// above 0 lower and wider. flip = looks left.
static void DrawCreature(RenderTarget& window, const CreatureArt& art, Vector2f feet, float k, float flap, float lean,
    float squash, bool flip, Color tint)
{
    const Vector2f FEET = { 300.0f, 608.0f }, SHOULDER = { 250.0f, 430.0f };
    Transform m;
    m.translate(feet).scale({ (flip ? -k : k) * (1.0f + squash), k * (1.0f - squash) }).rotate(degrees(lean)).translate(-FEET);
    Sprite wing(art.wing.texture);
    wing.setOrigin(SHOULDER);
    wing.setPosition(SHOULDER);
    wing.setRotation(degrees(flap));
    wing.setScale({ 1.0f, 1.0f - 0.12f * sin(flap * PI / 40.0f) });   // the wing foreshortens a little at the top of a beat
    wing.setColor(tint);
    window.draw(wing, RenderStates(m));
    Sprite body(art.body.texture);
    body.setColor(tint);
    window.draw(body, RenderStates(m));
}

// The small friend. pinned = the ice is on its wing: grey, sad, shivers now and then, the wing hangs still.
// Otherwise warm, breathing and flapping (flapSpeed 1 = resting, 3 = flying).
static void DrawFriend(RenderTarget& window, Vector2f base, float scale, uint8_t alpha = 255,
    bool pinned = false, float time = 0.0f, float flapSpeed = 1.0f, bool flip = false)
{
    if (loadedArt && loadedArt->friendArt.loaded() && loadedArt->friendSick.loaded())
    {
        float k = 52.0f * scale / 604.0f;   // its body is about 52 x scale world pixels tall
        if (pinned)
        {
            bool shiver = fmod(time, 1.8f) < 0.6f;
            float shake = shiver ? sin(time * 45.0f) * 0.8f * scale : 0.0f;
            DrawCreature(window, loadedArt->friendSick, { base.x + shake, base.y + 2.0f }, k, shiver ? sin(time * 30.0f) * 3.0f : 0.0f,
                2.0f, 0.03f + 0.015f * sin(time * 2.0f), flip, Color(255, 255, 255, alpha));
            return;
        }
        float warm = 1.0f + 0.06f * sin(time * 5.0f);
        DrawGlow(window, { base.x, base.y - 26.0f * scale }, 62.0f * scale * warm, 62.0f * scale * warm, Color(255, 150, 60, (uint8_t)(alpha * 0.6f)));
        float beat = time * 4.2f * flapSpeed;
        DrawCreature(window, loadedArt->friendArt, { base.x, base.y + 2.0f }, k, sin(beat) * (7.0f + 6.0f * flapSpeed),
            flapSpeed > 2.0f ? 6.0f : 0.0f, 0.02f * sin(beat + 1.2f), flip, Color(255, 255, 255, alpha));
        return;
    }
    // No art: a round warm (or cold) ball with two eyes
    float s = scale;
    Color fur = pinned ? Color(205, 220, 238) : Color(255, 236, 214);
    Vector2f p = { base.x, base.y - 26.0f * s };
    DrawOval(window, p, 25.0f * s, 25.0f * s, WithAlpha(fur, alpha));
    for (int side = -1; side <= 1; side += 2)
        DrawCircle(window, { p.x + side * 9.0f * s, p.y - 5.0f * s }, 3.5f * s, WithAlpha(Color(60, 45, 55), alpha));
}

// The beast's breath: ice shards shoot out of its mouth, one after the other, inside a cold mist.
// They start small, grow, then thin out and vanish (only a warning: the beast itself is what hurts).
static void DrawIceBreath(RenderTarget& window, Vector2f mouth, float time, bool roaring)
{
    const int SHARDS = roaring ? 5 : 3;
    const float CYCLE = roaring ? 0.75f : 1.5f;
    const float REACH = roaring ? 230.0f : 165.0f;
    for (int i = 0; i < SHARDS * 3; i++)
    {
        float u = fmod(time / CYCLE * 0.8f + i / (float)(SHARDS * 3), 1.0f);
        float r = (14.0f + 44.0f * u) * (roaring ? 1.25f : 1.0f);
        DrawGlow(window, { mouth.x + u * REACH * 0.95f, mouth.y + u * 46.0f + sin(time * 3.0f + i * 1.9f) * 9.0f * u }, r * 1.3f, r,
            Color(228, 243, 255, (uint8_t)(150 * sin(u * PI))), false);
    }
    if (!loadedArt || !loadedArt->iceShard.loaded) return;
    Vector2u t = loadedArt->iceShard.texture.getSize();
    for (int i = 0; i < SHARDS; i++)
    {
        float turn = time / CYCLE + i / (float)SHARDS;
        float u = turn - floor(turn);
        int shot = (int)floor(turn) * 7 + i;                 // every shot flies a slightly different way
        float up = (Hash01(shot) - 0.35f) * 50.0f;
        float grow = min(1.0f, u / 0.22f) * (1.0f - max(0.0f, (u - 0.7f) / 0.3f));
        float k = (0.16f + 0.10f * Hash01(shot + 3)) * (roaring ? 1.5f : 1.15f) * grow;
        if (k <= 0.004f) continue;
        Vector2f p = { mouth.x + 8.0f + u * REACH, mouth.y - up * u + 52.0f * u * u };
        for (int g = 2; g >= 0; g--)                         // two pale copies trail behind
        {
            Sprite s(loadedArt->iceShard.texture);
            s.setOrigin({ t.x * 0.5f, t.y * 0.5f });
            s.setPosition({ p.x - g * 15.0f, p.y + up * g * 0.05f });
            s.setRotation(degrees(-14.0f - up * 0.2f + u * 26.0f));
            s.setScale({ k * (1.0f - g * 0.18f), k * (1.0f - g * 0.18f) });
            s.setColor(Color(255, 255, 255, (uint8_t)((g == 0 ? 255 : 90 / g) * min(1.0f, (1.0f - u) * 4.0f))));
            window.draw(s);
        }
    }
}

// The ice beast, GIANT, beating its wings as it chases. roaring = it has been stopped (cave entrance, fire
// wall): it leans in, trembles and breathes a storm of ice.
static void DrawBeast(RenderTarget& window, Vector2f base, float height, float time, bool roaring, bool breath)
{
    const Color SHADOW(30, 50, 95, 120);
    DrawGlow(window, { base.x, base.y + 4.0f }, height * (0.27f - 0.03f * sin(time * 1.7f)), 13.0f, SHADOW, false);   // its shadow stays on the ground
    if (loadedArt && loadedArt->beast.loaded())
    {
        float k = height / 604.0f;
        float beat = time * (roaring ? 15.0f : 10.0f);
        float flap = sin(beat) * (roaring ? 15.0f : 23.0f) - 4.0f;
        // Each beat pushes the heavy body up, then it sinks again; it stretches going up and squashes at the bottom
        float bob = -62.0f - 20.0f * sin(time * 1.7f) - 7.0f * sin(beat - 1.1f);   // floats high above the ground, drifting slowly
        float squash = 0.028f * sin(beat + 0.5f);
        float lean = roaring ? 9.0f + 3.0f * sin(time * 6.0f) : 5.0f + 2.5f * sin(time * 2.3f);
        float shake = roaring ? sin(time * 47.0f) * 2.2f : 0.0f;
        Vector2f feet = { base.x + shake, base.y + bob };
        DrawCreature(window, loadedArt->beast, feet, k, flap, lean, squash, false, Color::White);
        float a = lean * PI / 180.0f;   // the mouth turns with the body
        Vector2f m = { 188.0f * k, -236.0f * k };
        if (breath) DrawIceBreath(window, feet + Vector2f(m.x * cos(a) - m.y * sin(a), m.x * sin(a) + m.y * cos(a)), time, roaring);
        return;
    }
    // No art: a big white ball with angry eyes
    float s = height / 150.0f;
    Vector2f p = { base.x, base.y - 70.0f * s };
    DrawOval(window, p, 56.0f * s, 62.0f * s, Color(236, 242, 248), 0.0f, 3.0f * s, Color(160, 182, 205));
    for (int i = 0; i < 2; i++)
        DrawCircle(window, { p.x + (8.0f + i * 20.0f) * s, p.y - 27.0f * s }, 5.0f * s, Color(60, 170, 230));
}

static void DrawShip(RenderTarget& window, Vector2f base, bool crashed, bool glowing, float time)
{
    if (glowing)
        DrawCircle(window, { base.x, base.y - 40.0f }, 90.0f + 6.0f * sin(time * 4.0f), Color(255, 240, 170, 50));
    const ArtImage* art = loadedArt ? (crashed ? &loadedArt->shipCrashed : &loadedArt->shipRepaired) : nullptr;
    if (art && art->loaded)
    {
        if (crashed)
        {
            DrawArtFeet(window, *art, { base.x, base.y + 14.0f }, 150.0f);
            for (int i = 0; i < 6; i++)   // smoke drifts up
            {
                float t = fmod(time * 0.4f + i / 6.0f, 1.0f);
                DrawGlow(window, { base.x + 40.0f + t * 30.0f, base.y - 110.0f - t * 110.0f }, 24.0f + t * 34.0f, 24.0f + t * 30.0f,
                    Color(70, 76, 96, (uint8_t)(230 * (1.0f - t))), false);
            }
        }
        else
            DrawArtFeet(window, *art, { base.x, base.y + sin(time * 2.0f) * 4.0f }, 110.0f);
        return;
    }

    if (crashed)
    {
        // Tilted, half buried, smoking
        RectangleShape hull({ 130.0f, 46.0f });
        hull.setOrigin({ 65.0f, 23.0f });
        hull.setPosition({ base.x, base.y - 18.0f });
        hull.setRotation(degrees(-14.0f));
        hull.setFillColor(Color(180, 185, 200));
        hull.setOutlineThickness(3.0f);
        hull.setOutlineColor(Color(90, 95, 120));
        window.draw(hull);
        DrawCircle(window, { base.x + 10.0f, base.y - 40.0f }, 18.0f, Color(120, 200, 240, 200));
        for (int i = 0; i < 4; i++)   // smoke puffs drift up
        {
            float t = fmod(time * 0.6f + i * 0.25f, 1.0f);
            DrawCircle(window, { base.x + 40.0f + t * 20.0f, base.y - 60.0f - t * 90.0f }, 8.0f + t * 14.0f,
                Color(90, 95, 110, (uint8_t)(150 * (1.0f - t))));
        }
        // scattered debris
        DrawBox(window, { base.x + 90.0f, base.y - 8.0f }, { 18.0f, 8.0f }, Color(150, 155, 170));
        DrawBox(window, { base.x - 95.0f, base.y - 6.0f }, { 14.0f, 6.0f }, Color(150, 155, 170));
    }
    else
    {
        // The repaired saucer, hovering
        float hover = sin(time * 2.0f) * 4.0f;
        DrawCircle(window, { base.x, base.y - 70.0f + hover }, 30.0f, Color(140, 215, 250, 220));
        RectangleShape disc({ 160.0f, 26.0f });
        disc.setOrigin({ 80.0f, 13.0f });
        disc.setPosition({ base.x, base.y - 45.0f + hover });
        disc.setFillColor(Color(200, 205, 220));
        disc.setOutlineThickness(3.0f);
        disc.setOutlineColor(Color(90, 95, 120));
        window.draw(disc);
        for (int i = -2; i <= 2; i++)
            DrawCircle(window, { base.x + i * 28.0f, base.y - 45.0f + hover }, 4.0f,
                (i + (int)(time * 4.0f)) % 2 == 0 ? Color(255, 220, 100) : Color(255, 120, 120));
        DrawTriangle(window, { base.x + 60.0f, base.y - 52.0f + hover }, { base.x + 95.0f, base.y - 52.0f + hover },
            { base.x + 85.0f, base.y - 85.0f + hover }, Color(225, 80, 80));
    }
}

static void DrawSignpost(RenderTarget& window, Vector2f base, const EnvironmentTextures& textures)
{
    if (textures.signpost.loaded)
    {
        DrawArtFeet(window, textures.signpost, { base.x, base.y + 5.0f }, 92.0f);
        return;
    }
    DrawBox(window, { base.x - 3.0f, base.y - 70.0f }, { 6.0f, 70.0f }, Color(110, 75, 50));
    DrawBox(window, { base.x - 26.0f, base.y - 70.0f }, { 56.0f, 24.0f }, Color(170, 115, 65), 2.0f, Color(110, 70, 40));
}

static void DrawCrystalCluster(RenderTarget& window, Vector2f base, float scale, float time, const EnvironmentTextures& textures)
{
    float pulse = 0.7f + 0.3f * sin(time * 2.0f + base.x);
    DrawGlow(window, { base.x, base.y - 24.0f * scale }, 95.0f * scale, 80.0f * scale, Color(70, 190, 255, (uint8_t)(150 * pulse)));
    if (textures.crystals.loaded)
    {
        DrawArtFeet(window, textures.crystals, { base.x, base.y + 3.0f }, 80.0f * scale);
        return;
    }
    for (int i = -1; i <= 1; i++)
        DrawTriangle(window, { base.x + (i * 17.0f - 9.0f) * scale, base.y }, { base.x + (i * 17.0f + 9.0f) * scale, base.y },
            { base.x + i * 17.0f * scale, base.y - (i == 0 ? 65.0f : 42.0f) * scale }, Color(130, 225, 255, 220));
}

// Top of the snowy ground under world x (so the beast walks on the ground, also through spike valleys)
static float GroundYAt(const LevelEnvironment& env, float x)
{
    float y = 600.0f;
    for (const SolidBlock& b : env.solidBlocks)
        if (b.type == BlockType::SnowGround && x >= b.position.x && x <= b.position.x + b.size.x)
            y = min(y, b.position.y);
    return y;
}

static void DrawChaseWall(RenderTarget& window, const ChaseWall& c, const LevelEnvironment& env, float time)
{
    FloatRect r = c.getBounds();

    // Stopped at the end of its run (cave entrance) or by the friend's fire wall: it roars
    bool stoppedByFire = c.isBeast && env.fireWallOn && c.x >= env.fireWallX - 10.5f;
    bool stopped = (c.x >= c.stopX - 0.5f) || stoppedByFire;
    // A GIANT next to the tiny prince (about 7x his height): its front edge is the deadly front,
    // the rest of the huge body trails off to the left, mostly off screen
    const float BEAST_HEIGHT = 400.0f;
    float feetX = c.x - 56.0f * BEAST_HEIGHT / 150.0f;   // body half-width, so the front of the body = c.x
    // It flies over the ground ahead of it: the average of a stretch, so cliffs and valleys never make it jump
    float feetY = 0.0f;
    for (int i = 0; i < 10; i++) feetY += min(500.0f, GroundYAt(env, c.x - 30.0f + i * 22.0f)) / 10.0f;
    if (stoppedByFire) feetX -= 60.0f;   // drawn backing away from the flames (the hitbox stays where it is)

    // Cold mist rolling along the ground (behind everything else)
    float left = r.position.x - 60.0f, front = r.position.x + r.size.x;
    for (int i = 0; i < 16; i++)
    {
        float u = fmod(i / 16.0f + time * 0.12f, 1.0f);
        float x = front - 10.0f - u * (front - left);
        float rad = 46.0f + 34.0f * Hash01(i * 7);
        DrawGlow(window, { x, GroundYAt(env, x) - 14.0f - 26.0f * Hash01(i * 3) + sin(time * 2.0f + i) * 6.0f }, rad * 1.5f, rad,
            Color(232, 244, 255, (uint8_t)(170 * sin(u * PI))), false);
    }

    DrawBeast(window, { feetX, feetY }, BEAST_HEIGHT, time, stopped, !stoppedByFire);   // (the fire melts its breath)

    // The ground freezes under it: ice spikes burst out right behind the deadly front, stand for a moment and
    // sink back. Every spike belongs to one place in the world, so the ice runs over the ground with the beast.
    const EnvironmentTextures* art = loadedArt;
    if (art && art->spikes.loaded)
    {
        const float STEP = 34.0f, LENGTH = 330.0f;
        for (int n = (int)floor((front - LENGTH) / STEP); n * STEP < front - 14.0f; n++)
        {
            float x = n * STEP;
            float behind = (front - 14.0f - x) / LENGTH;                       // 0 = just born, 1 = gone
            float up = min(1.0f, behind * 7.0f) * (1.0f - max(0.0f, (behind - 0.55f) / 0.45f));
            up *= 1.0f + 0.25f * max(0.0f, 1.0f - behind * 5.0f);              // shoots up a little too far at first
            float ground = GroundYAt(env, x);
            if (up < 0.03f || ground > 560.0f) continue;                       // (the spike valleys have their own)
            float h = (34.0f + 30.0f * Hash01(n * 5)) * up;
            DrawArtBox(window, art->spikes, { x - 32.0f, ground + 5.0f - h }, { 64.0f, h }, Hash01(n * 3) < 0.5f);
            if (behind < 0.12f)                                                // snow thrown up where it breaks through
                DrawGlow(window, { x, ground - 6.0f - h * 0.6f }, 22.0f, 16.0f, Color(255, 255, 255, 190), false);
        }
    }
}

static void DrawFireWall(RenderTarget& window, float x, float groundY, float time)
{
    // A wall of fire from the ground up to the sky: the artists' flames rise, shrink and are replaced from below
    DrawGlow(window, { x, groundY - 150.0f }, 330.0f, 420.0f, Color(255, 120, 30, (uint8_t)(110 + 20 * sin(time * 9.0f))));
    DrawGlow(window, { x, groundY }, 260.0f, 46.0f, Color(255, 170, 70, 170));
    if (loadedArt && loadedArt->flame.loaded)
    {
        const int FLAMES = 46;
        for (int i = 0; i < FLAMES; i++)
        {
            float turn = time * (0.75f + 0.35f * Hash01(i * 9)) + Hash01(i);
            float u = turn - floor(turn);
            float y = groundY + 6.0f - u * (groundY + 30.0f);
            float sway = sin(time * 5.0f + i * 1.3f) * (6.0f + 14.0f * u);
            float k = (0.62f - 0.30f * u) * (0.8f + 0.4f * Hash01(i * 4)) * min(1.0f, u * 9.0f + 0.35f);
            Sprite s(loadedArt->flame.texture);
            s.setOrigin({ 110.0f, 88.0f });
            s.setPosition({ x + (Hash01(i * 5) - 0.5f) * 86.0f * (1.0f - 0.35f * u) + sway, y });
            s.setRotation(degrees(-114.0f + sin(time * 7.0f + i) * 9.0f));   // the picture's tip points up
            s.setScale({ k, k * (i % 2 == 0 ? 1.0f : -1.0f) });
            if (i % 2 == 1) s.setRotation(degrees(-66.0f + sin(time * 7.0f + i) * 9.0f));
            s.setColor(Color(255, 255, 255, (uint8_t)(255 * min(1.0f, (1.0f - u) * 3.0f))));
            window.draw(s);
        }
    }
    else
        for (int i = 0; i < 6; i++)
        {
            float h = groundY + 40.0f * sin(time * 8.0f + i * 1.7f);
            DrawBox(window, { x - 66.0f + i * 22.0f, groundY - h }, { 22.0f, h }, (i % 2 == 0) ? Color(255, 140, 50, 220) : Color(255, 200, 80, 200));
        }
    for (int i = 0; i < 18; i++)   // embers
    {
        float u = fmod(time * 0.6f + Hash01(i * 13), 1.0f);
        DrawGlow(window, { x + (Hash01(i * 2) - 0.5f) * 170.0f + sin(time * 2.0f + i) * 14.0f, groundY - u * 420.0f }, 6.0f, 6.0f, Color(255, 190, 90, (uint8_t)(255 * (1.0f - u))));
    }
}

// ============================================================
// DRAWING - backgrounds (screen space, Project 13 parallax idea)
// ============================================================

// Width of the visible area, set at the start of DrawEnvironment from the camera
static float viewW = SCREEN_W;

// One parallax layer in screen space: a repeating picture that scrolls at "parallax" x the camera speed.
// scale = screen pixels per picture pixel, top = its top edge on the screen. x0..x1 = which part of the
// screen to cover (the whole width, or only the part where the cave is).
static void DrawParallaxLayer(RenderTarget& window, const ArtImage& art, float camLeft, float parallax, float scale,
    float top, float x0, float x1, Color tint = Color::White)
{
    if (!art.loaded || x1 <= x0) return;
    Vector2u size = art.texture.getSize();
    float texX = fmod((x0 + camLeft * parallax) / scale, (float)size.x);
    if (texX < 0.0f) texX += size.x;
    // Two triangles with exact picture positions (a Sprite only takes whole pixels: slow layers would jitter)
    float texW = (x1 - x0) / scale, texH = (float)size.y, bottom = top + texH * scale;
    VertexArray layer(PrimitiveType::TriangleStrip, 4);
    layer[0] = Vertex{ { x0, top }, tint, { texX, 0.5f } };
    layer[1] = Vertex{ { x1, top }, tint, { texX + texW, 0.5f } };
    layer[2] = Vertex{ { x0, bottom }, tint, { texX, texH - 0.5f } };
    layer[3] = Vertex{ { x1, bottom }, tint, { texX + texW, texH - 0.5f } };
    window.draw(layer, RenderStates(&art.texture));
}

// The painted sky: the farthest layer. It hardly moves with the camera, and the clouds drift by themselves.
static void DrawSky(RenderTarget& window, const EnvironmentTextures& textures, float camLeft, float time)
{
    for (int i = 0; i < 30; i++)   // a gradient behind it (all there is without the picture)
    {
        float t = i / 29.0f;
        DrawBox(window, { 0.0f, i * SCREEN_H / 30.0f }, { viewW, SCREEN_H / 30.0f + 1.0f },
            MixColor(Color(93, 160, 199), Color(170, 226, 254), t));
    }
    if (textures.sky.loaded)
        DrawParallaxLayer(window, textures.sky, camLeft + time * 160.0f, 0.03f, SCREEN_H / textures.sky.texture.getSize().y, 0.0f, 0.0f, viewW);
}

static void DrawClouds(RenderTarget& window, const EnvironmentTextures& textures, float camLeft, float time)
{
    const float span = viewW + 900.0f;
    for (int i = 0; i < 3; i++)
    {
        // distance = speed x time, plus a tiny bit of camera parallax; fmod wraps it around
        float x = fmod(i * 480.0f - camLeft * (0.03f + i * 0.01f) + time * (8.0f + i * 4.0f), span);
        if (x < 0.0f) x += span;
        x -= 450.0f;
        float y = 20.0f + (i % 3) * 50.0f;
        float scale = 0.45f + (i % 2) * 0.15f;

        const ArtImage& art = (i % 2 == 0) ? textures.cloud : textures.cloud2;
        if (art.loaded)
        {
            Sprite cloud(art.texture);
            cloud.setScale({ scale, scale });
            cloud.setPosition({ x, y });
            cloud.setColor(Color(255, 255, 255, 105));   // (soft: the sky picture has its own clouds)
            window.draw(cloud);
        }
        else
        {
            Color c(240, 245, 250, 200);
            DrawCircle(window, { x + 80.0f, y + 50.0f }, 30.0f, c);
            DrawCircle(window, { x + 120.0f, y + 40.0f }, 40.0f, c);
            DrawCircle(window, { x + 165.0f, y + 52.0f }, 28.0f, c);
            DrawBox(window, { x + 80.0f, y + 50.0f }, { 85.0f, 30.0f }, c);
        }
    }
}

static void DrawMountains(RenderTarget& window, const EnvironmentTextures& textures, float camLeft, float giantness)
{
    // Two ranges at two distances: the dark peaks far away, and in front of them the big snowy mountains.
    // In Level 2 a third, much bigger and closer range fades in: "you are tiny".
    if (textures.mountains.loaded && textures.farPeaks.loaded)
    {
        DrawParallaxLayer(window, textures.farPeaks, camLeft + 260.0f, 0.07f, 0.80f, 138.0f, 0.0f, viewW);
        DrawFade(window, 0.0f, 250.0f, viewW, 560.0f, Color(196, 214, 246, 0), Color(196, 214, 246, 190), false);   // air between the ranges
        DrawParallaxLayer(window, textures.mountains, camLeft, 0.16f, 0.85f, 150.0f, 0.0f, viewW);
        if (giantness > 0.01f)
            DrawParallaxLayer(window, textures.mountains, camLeft + 700.0f, 0.27f, 1.30f, -40.0f, 0.0f, viewW,
                Color(232, 236, 255, (uint8_t)(255 * giantness)));
        DrawFade(window, 0.0f, 380.0f, viewW, SCREEN_H, Color(214, 224, 248, 0), Color(214, 224, 248, 205), false);   // snowy haze at their feet
        return;
    }

    // Fallback: a repeating row of triangle peaks
    float heightScale = 1.0f + 0.35f * giantness;
    float spacing = 260.0f;
    float offset = fmod(camLeft * 0.15f, spacing);
    for (int i = -1; i < (int)(viewW / spacing) + 3; i++)
    {
        float x = i * spacing - offset;
        float h = (220.0f + 60.0f * ((i + (int)(camLeft * 0.15f / spacing)) % 3)) * heightScale;
        DrawTriangle(window, { x - spacing * 0.7f, 560.0f }, { x + spacing * 0.7f, 560.0f }, { x, 560.0f - h },
            Color(160, 175, 205));
        DrawTriangle(window, { x - 30.0f, 560.0f - h + 45.0f }, { x + 30.0f, 560.0f - h + 45.0f }, { x, 560.0f - h },
            Color(230, 238, 248));
    }
}

// Slanted beams of daylight in the cave (screen space, added light), each one breathing slowly
static void DrawCaveBeams(RenderTarget& window, float camLeft, float parallax, float x0, float x1, float time, float strength)
{
    const float SPACING = 760.0f;
    float shift = camLeft * parallax;
    for (int n = (int)floor((shift + x0 - 700.0f) / SPACING); n * SPACING - shift < x1; n++)
    {
        float x = n * SPACING - shift + Hash01(n * 7) * 260.0f;
        float width = 90.0f + 70.0f * Hash01(n * 3);
        float light = strength * (0.75f + 0.25f * sin(time * 0.7f + n * 2.1f));
        Color top(120, 160, 205, (uint8_t)(120 * light)), foot(120, 160, 205, (uint8_t)(50 * light)), none(120, 160, 205, 0);
        const float across[4] = { 0.0f, 0.18f, 0.82f, 1.0f };   // soft edges
        VertexArray beam(PrimitiveType::TriangleStrip);
        for (int i = 0; i < 4; i++)
        {
            bool edge = (i == 0 || i == 3);
            // cut the beam at the cave's end, so it never shows over the snow outside
            float xTop = min(x1, max(x0, x + across[i] * width)), xFoot = min(x1, max(x0, x + 215.0f + across[i] * width * 1.9f));
            beam.append(Vertex{ { xTop, 60.0f }, edge ? none : top });
            beam.append(Vertex{ { xFoot, 510.0f }, edge ? none : foot });
        }
        window.draw(beam, BlendAdd);
    }
}

// Mid-distance pine forest silhouettes (parallax 0.45). Taller in Level 2.
static void DrawForestLayer(RenderTarget& window, const EnvironmentTextures& textures, float camLeft, float giantness)
{
    // Far-away trees between the mountains and the play area (small and pale = far)
    float shelfTop = 495.0f;
    const float parallax = 0.3f;
    const float spacing = 230.0f;
    float shifted = camLeft * parallax;
    int first = (int)floor(shifted / spacing) - 2;
    for (int i = first; i < first + (int)(viewW / spacing) + 5; i++)
    {
        if (Hash01(i * 13) < 0.35f) continue;   // gaps between the trees
        float x = i * spacing - shifted + Hash01(i) * 60.0f;
        float h = (190.0f + Hash01(i * 5) * 90.0f) * (1.0f + giantness * 0.4f);   // even far trees dwarf the prince
        const ArtImage& tree = (Hash01(i * 3) < 0.5f) ? textures.treeTall : textures.treeBranchy;
        if (tree.loaded)
            DrawArtFeet(window, tree, { x, shelfTop + 30.0f }, h, Hash01(i * 17) < 0.5f, Color(175, 195, 225, 230));
        else
            DrawTriangle(window, { x - h * 0.3f, shelfTop + 30.0f }, { x + h * 0.3f, shelfTop + 30.0f }, { x, shelfTop + 30.0f - h },
                Color(150, 170, 200));
    }
}

static void DrawSnowfall(RenderTarget& window, const LevelEnvironment& env, float camLeft)
{
    for (int i = 0; i < 80; i++)
    {
        float speed = 30.0f + Hash01(i * 3) * 50.0f;
        float x = fmod(Hash01(i) * 1000.0f - camLeft * 0.8f + sin(env.time + i) * 15.0f, viewW);
        if (x < 0.0f) x += viewW;
        float y = fmod(Hash01(i * 5) * SCREEN_H + env.time * speed, SCREEN_H);

        float worldX = camLeft + x;
        if (worldX > env.caveStartX + 40.0f && worldX < env.caveEndX - 40.0f) continue;   // no snow in the cave

        DrawCircle(window, { x, y }, 1.2f + Hash01(i * 7) * 1.8f, Color(255, 255, 255, 200));
    }
}

// ============================================================
// DRAWING - the whole environment
// ============================================================
void DrawEnvironment(RenderTarget& window, const View& camera, const LevelEnvironment& env,
    const EnvironmentTextures& textures)
{
    // The camera can be any width (800 in the test main, ~1067 in the UI's 16:9 game screen).
    // Backgrounds are drawn in "screen" coordinates that are always SCREEN_H tall, so they still fill
    // the screen when the camera zooms out (e.g. in the ending cutscene). At normal zoom nothing changes.
    float worldW = camera.getSize().x;
    viewW = worldW * SCREEN_H / camera.getSize().y;
    View screenView(FloatRect({ 0.0f, 0.0f }, { viewW, SCREEN_H }));

    float camLeft = camera.getCenter().x - worldW * 0.5f;
    float camRight = camLeft + worldW;

    // How deep into Level 2 the camera is (fades the giant mountains in and out)
    float giant = 0.0f;
    float camMid = camera.getCenter().x;
    if (camMid > LEVEL2_START - 400.0f && camMid < LEVEL3_START + 400.0f)
        giant = min(1.0f, min(camMid - (LEVEL2_START - 400.0f), (LEVEL3_START + 400.0f) - camMid) / 600.0f);

    // ---------- A. PARALLAX BACKGROUND (fixed screen coordinates) ----------
    window.setView(screenView);
    DrawSky(window, textures, camLeft, env.time);

    // Level 3 is tense: the sky darkens a little
    float dusk = max(0.0f, min(1.0f, (camMid - (LEVEL3_START - 300.0f)) / 800.0f));
    if (dusk > 0.0f)
        DrawBox(window, { 0.0f, 0.0f }, { viewW, SCREEN_H }, Color(60, 40, 90, (uint8_t)(70 * dusk)));

    // (no moon in the game sky: the moon is only on the title screen)
    DrawClouds(window, textures, camLeft, env.time);
    DrawMountains(window, textures, camLeft, giant);
    (void)DrawForestLayer;   // (the far tree row looked like trees floating in the air: not drawn any more)

    // Inside the cave the sky is hidden by the artists' cave parallax: the far wall, then rock pillars
    // (only on the part of the screen where the cave is)
    float toScreen = viewW / worldW;
    float caveX0 = max(0.0f, (env.caveStartX - camLeft) * toScreen);
    float caveX1 = min(viewW, (env.caveEndX - camLeft) * toScreen);
    if (caveX1 > caveX0 && textures.caveBack.loaded && !env.caveHidden)
    {
        // Four layers at four distances: the sky (drawn above) shows through the holes of the far wall, then
        // the rock pillars, then the rocks close to the player. Beams of light fall between them.
        const float s = 0.777f;   // the painted floor line sits at the real floor (y 505)
        DrawParallaxLayer(window, textures.caveBack, camLeft, 0.10f, s, 0.0f, caveX0, caveX1);
        DrawCaveBeams(window, camLeft, 0.18f, caveX0, caveX1, env.time, 1.0f);
        DrawParallaxLayer(window, textures.cavePillars, camLeft, 0.30f, s, 0.0f, caveX0, caveX1);
        DrawCaveBeams(window, camLeft + 500.0f, 0.38f, caveX0, caveX1, env.time + 9.0f, 0.55f);
        DrawFade(window, caveX0, 330.0f, caveX1, 505.0f, Color(70, 110, 170, 0), Color(70, 110, 170, 120), false);   // cold mist
        DrawParallaxLayer(window, textures.caveMounds, camLeft, 0.48f, s, 430.0f * s, caveX0, caveX1);
        DrawFade(window, caveX0, 0.0f, caveX1, 240.0f, Color(20, 8, 40, 190), Color(20, 8, 40, 0), false);

        // Daylight reaches in from the exit: the closer to the snow, the brighter the cave
        float exitX = (env.caveEndX - camLeft) * toScreen, reach = 520.0f * toScreen;
        DrawFade(window, exitX - reach, 0.0f, exitX, SCREEN_H, Color(170, 200, 245, 0), Color(170, 200, 245, 120), true);
    }

    // ---------- B. WORLD (moves with the camera) ----------
    window.setView(camera);

    // Cave interior: dark air + soft fade at the entrance and exit
    if (camRight > env.caveStartX && camLeft < env.caveEndX && !textures.caveBack.loaded && !env.caveHidden)
    {
        if (!textures.caveBack.loaded)
            DrawBox(window, { env.caveStartX, 0.0f }, { env.caveEndX - env.caveStartX, SCREEN_H }, Color(0x1C, 0x24, 0x3A));
        for (int i = 0; i < 8 && !textures.caveBack.loaded; i++)
        {
            uint8_t a = (uint8_t)(30 * (8 - i));
            DrawBox(window, { env.caveStartX - (i + 1) * 12.0f, 0.0f }, { 12.0f, SCREEN_H }, Color(0x1C, 0x24, 0x3A, a));
            DrawBox(window, { env.caveEndX + i * 12.0f, 0.0f }, { 12.0f, SCREEN_H }, Color(0x1C, 0x24, 0x3A, a));
        }
        // faint glowing crystals in the back wall (only without the artists' cave art)
        for (float x = env.caveStartX + 150.0f; x < env.caveEndX - 100.0f && !textures.caveBack.loaded; x += 330.0f)
            if (x > camLeft - 100.0f && x < camRight + 100.0f)
                DrawCrystalCluster(window, { x, 260.0f + Hash01((int)x) * 120.0f }, 0.45f, env.time, textures);
    }

    // Decoration behind everything solid
    for (const Decor& d : env.decor)
    {
        if (d.position.x < camLeft - 400.0f || d.position.x > camRight + 400.0f) continue;
        switch (d.type)
        {
        case DecorType::Pine:           DrawPine(window, d.position, d.scale, Color(70, 110, 150), PAL_SNOW); break;
        case DecorType::CrashedShip:    DrawShip(window, d.position, true, false, env.time); break;
        case DecorType::RepairedShip:
        {
            bool allParts = true;
            for (const ShipPart& p : env.parts) if (!p.collected) allParts = false;
            DrawShip(window, d.position, false, allParts, env.time);
            break;
        }
        case DecorType::Signpost:       DrawSignpost(window, d.position, textures); break;
        case DecorType::Friend:         DrawFriend(window, d.position, d.scale, 220, false, env.time); break;
        case DecorType::CrystalCluster: DrawCrystalCluster(window, d.position, d.scale, env.time, textures); break;
        case DecorType::TreeTall:
            if (textures.treeTall.loaded) DrawArtFeet(window, textures.treeTall, { d.position.x, d.position.y + 14.0f }, 300.0f * d.scale * TREE_SCALE, d.flip);
            else DrawPine(window, d.position, 2.5f * d.scale, Color(70, 110, 150), PAL_SNOW);
            break;
        case DecorType::TreeBranchy:
            if (textures.treeBranchy.loaded) DrawArtFeet(window, textures.treeBranchy, { d.position.x, d.position.y + 14.0f }, 340.0f * d.scale * TREE_SCALE, d.flip);
            else DrawPine(window, d.position, 2.8f * d.scale, Color(70, 110, 150), PAL_SNOW);
            break;
        case DecorType::Igloo:
            if (textures.igloo.loaded) DrawArtFeet(window, textures.igloo, { d.position.x, d.position.y + 6.0f }, 170.0f * d.scale);
            break;
        }
    }

    // Level 1 friend: pinned by the ice. Once freed it warms up, hops for joy twice,
    // then runs off to the right and fades away (it comes back in Level 3).
    const float FRIEND_HOP_TIME = 0.8f;
    const float FRIEND_RUN_TIME = 2.8f;
    if (env.friendCrystalIndex >= 0 && env.friendRunTimer < FRIEND_RUN_TIME)
    {
        float t = env.friendRunTimer;
        Vector2f pos = env.friendPos;
        uint8_t a = 255;
        if (env.friendFreed)
        {
            if (t < FRIEND_HOP_TIME)
                pos.y -= fabs(sin(t * 3.14159f / (FRIEND_HOP_TIME * 0.5f))) * 26.0f * FRIEND_SCALE;   // two hops
            else
            {
                float run = t - FRIEND_HOP_TIME;
                pos.x += run * 230.0f;
                pos.y -= fabs(sin(run * 12.0f)) * 7.0f;                            // bouncy little steps
            }
            if (t > FRIEND_RUN_TIME - 0.7f)
                a = (uint8_t)(255 * (FRIEND_RUN_TIME - t) / 0.7f);

            // Sparkles burst out when it is freed
            for (int i = 0; i < 8 && t < 1.2f; i++)
            {
                float ang = i * 0.785f;
                float d = 20.0f + t * 70.0f;
                Vector2f p = { env.friendPos.x + cos(ang) * d * FRIEND_SCALE, env.friendPos.y - 30.0f * FRIEND_SCALE + sin(ang) * d * 0.7f * FRIEND_SCALE };
                CircleShape spark(5.0f * (1.2f - t) + 1.0f);
                spark.setOrigin({ spark.getRadius(), spark.getRadius() });
                spark.setPosition(p);
                spark.setFillColor(Color(255, 210, 110, (uint8_t)(255 * (1.0f - t / 1.2f))));
                window.draw(spark, BlendAdd);
            }
        }
        DrawFriend(window, pos, FRIEND_SCALE, a, !env.friendFreed, env.time, env.friendFreed ? 2.4f : 1.0f);
    }

    // Gates first (they slide down behind the ground)
    for (const Gate& g : env.gates)
        if (g.style == GateStyle::Pillar && g.openAmount < 1.0f) DrawGate(window, g, textures, env.time);

    // The cave's rock first, then the arch where it opens to the snow
    for (const SolidBlock& b : env.solidBlocks)
    {
        if (b.type != BlockType::CaveWall || b.position.x > camRight + 10.0f || b.position.x + b.size.x < camLeft - 10.0f) continue;
        bool inCave = b.position.x < env.caveEndX && b.position.x + b.size.x > env.caveStartX;
        if (inCave && !env.caveHidden) DrawCaveWall(window, b, textures);
        if (!inCave && textures.platforms[1].loaded)   // a rock ledge out in the snow is snow and ice
        {
            Vector2u t = textures.platforms[1].texture.getSize();
            DrawArtBox(window, textures.platforms[1], { b.position.x - 5.0f, b.position.y - 7.0f }, { b.size.x + 14.0f, b.size.y * t.y / 92.0f });
        }
        else if (!inCave) DrawCaveWall(window, b, textures);
    }
    if (textures.caveExit.loaded && !env.caveHidden && camRight > env.caveEndX - 160.0f && camLeft < env.caveEndX + 240.0f)
        DrawArtBox(window, textures.caveExit, { env.caveEndX - 150.0f, -20.0f }, { 380.0f, 420.0f });

    // Small holes in the cave floor are dark inside (not sky)
    for (const FloatRect& p : env.pits)
        if (!env.caveHidden) DrawFade(window, p.position.x, p.position.y, p.position.x + p.size.x, p.position.y + p.size.y,
            Color(40, 52, 92), Color(18, 16, 40), false);

    // The rest of the static blocks
    for (const SolidBlock& b : env.solidBlocks)
    {
        if (b.position.x > camRight || b.position.x + b.size.x < camLeft) continue;   // off screen
        switch (b.type)
        {
        case BlockType::SnowGround:  DrawSnowGround(window, b, textures, env); break;
        case BlockType::IcePlatform: DrawIcePlatform(window, b.position, b.size, textures); break;
        case BlockType::HeavyRock:   DrawHeavyRock(window, b, textures); break;
        case BlockType::CaveWall:    break;
        }
    }

    // Sunlight falls in on the ledge under the arch
    if (!env.caveHidden && camRight > env.caveEndX - 420.0f && camLeft < env.caveEndX + 100.0f)
    {
        DrawGlow(window, { env.caveEndX + 20.0f, 340.0f }, 420.0f, 210.0f, Color(120, 165, 190, 120));
    }

    for (const MovingPlatform& p : env.movingPlatforms)
        DrawIcePlatform(window, p.position, p.size, textures);

    for (const Hazard& h : env.hazards)
    {
        if (h.position.x > camRight || h.position.x + h.size.x < camLeft) continue;
        if (h.isFalling && env.caveHidden) continue;
        if (h.isFalling) DrawFallingCrystal(window, h, env.time, textures);
        else DrawSpikes(window, h, textures);
    }

    for (const Button& btn : env.buttons)        DrawButton(window, btn, textures, env.time);
    for (const Gate& g : env.gates)              // ice bridges and ice walls (in front of the ground)
        if (g.style != GateStyle::Pillar) DrawGate(window, g, textures, env.time);
    for (const PushableObject& obj : env.pushables) DrawPushable(window, obj, textures);
    for (const Checkpoint& c : env.checkpoints)  DrawCheckpoint(window, c, env.time, textures);
    for (const ShipPart& p : env.parts)          DrawShipPart(window, p, env.time);

    // From outside the cave is inside a snowy mountain, with the igloo at its foot
    if (env.caveHidden && textures.snowMountain.loaded && camRight > env.caveStartX - 140.0f && camLeft < env.caveEndX + 210.0f)
        DrawArtBox(window, textures.snowMountain, { env.caveStartX - 140.0f, -260.0f }, { 3300.0f, 764.0f });

    // Level 3 ending: fire wall + the friend who made it
    if (env.fireWallOn)
    {
        DrawFireWall(window, env.fireWallX, 460.0f, env.time);
        if (!env.outroDrawsFriend)
            DrawFriend(window, { env.fireWallX + 95.0f, 460.0f }, FRIEND_RIDE_SCALE, 255, false, env.time, 1.6f, true);   // (it faces the beast)
    }

    for (const ChaseWall& c : env.chasers)
        if (c.active) DrawChaseWall(window, c, env, env.time);

    // Foreground snow (screen space again)
    window.setView(screenView);
    DrawSnowfall(window, env, camLeft);
    window.setView(camera);

}

// The warm friend at any position and size (used by the menu and the ending)
void DrawFriendSprite(RenderTarget& window, Vector2f feet, float scale, float time, float flapSpeed, bool flip)
{
    DrawFriend(window, feet, scale, 255, false, time, flapSpeed, flip);
}

// The ship at any position (used by the opening cutscene, src/Gameplay/Intro.h)
void DrawShipSprite(RenderTarget& window, Vector2f base, bool crashed, float time)
{
    DrawShip(window, base, crashed, false, time);
}

// Screen-space extras: the three part slots and the level banner
static float IglooWidth(const LevelEnvironment& env)
{
    const ArtImage* igloo = (loadedArt != nullptr && loadedArt->igloo.loaded) ? &loadedArt->igloo : nullptr;
    Vector2u t = igloo ? igloo->texture.getSize() : Vector2u(414, 305);
    return env.iglooHeight * t.x / (float)t.y;
}

bool UpdateIglooDoor(LevelEnvironment& env, const FloatRect& playerBounds, float dt, Vector2f& teleportTo)
{
    if (!env.hasIgloo) return false;
    const float CLOSE_TIME = 0.85f, DARK_TIME = 0.15f, OPEN_TIME = 0.95f;   // slow and soft
    float px = playerBounds.position.x + playerBounds.size.x * 0.5f;
    float doorX = env.iglooFeet.x + IglooWidth(env) * 0.135f;   // the door is on the left of the picture

    if (env.doorStage == 0)
    {
        bool atDoor = px > doorX && px < env.iglooFeet.x + IglooWidth(env) && playerBounds.position.y + playerBounds.size.y > env.iglooFeet.y - 40.0f;
        if (atDoor) env.doorStage = 1;
        return false;
    }
    if (env.doorStage == 1)
    {
        env.doorFade += dt / CLOSE_TIME;   // (a little past 1 = a moment of dark)
        if (env.doorFade >= 1.0f + DARK_TIME / CLOSE_TIME)
        {
            env.doorStage = 2;
            env.doorFade = 1.0f;
            teleportTo = { env.iglooExit.x, env.iglooExit.y - PRINCE_H - 1.0f };
            return true;
        }
        return false;
    }
    env.doorFade = max(0.0f, env.doorFade - dt / OPEN_TIME);
    if (env.doorFade <= 0.0f) env.doorStage = 0;
    return false;
}

float GetIglooCameraMinLeft(const LevelEnvironment& env, float playerX)
{
    // Inside the cave the camera never shows the igloo and the snow outside: it feels like a new place
    if (!env.hasIgloo || playerX < env.iglooExit.x - 20.0f || playerX > env.caveEndX) return -100000.0f;
    return env.iglooExit.x - 30.0f;
}

// The igloo at the cave entrance, drawn after the prince so he walks in through its door.
// While he is behind it, it turns see-through so the player never loses him.
void DrawEnvironmentForeground(RenderTarget& window, const View& camera, const LevelEnvironment& env,
    const EnvironmentTextures& textures, FloatRect playerBounds)
{
    if (!env.hasIgloo) return;
    window.setView(camera);
    if (!env.caveHidden)
    {
        // Inside: the way he came in is a small opening full of daylight, at the left edge of the cave
        if (camera.getCenter().x - camera.getSize().x * 0.5f < env.iglooExit.x + 200.0f)
        {
            DrawGlow(window, { env.iglooExit.x - 24.0f, env.iglooExit.y - 46.0f }, 150.0f, 130.0f, Color(170, 215, 255, 190));
            DrawGlow(window, { env.iglooExit.x - 24.0f, env.iglooExit.y - 40.0f }, 52.0f, 74.0f, Color(235, 248, 255, 230));
        }
        return;   // (the igloo itself is outside)
    }
    const ArtImage& igloo = textures.igloo;
    Vector2u t = igloo.loaded ? igloo.texture.getSize() : Vector2u(414, 305);
    float width = env.iglooHeight * t.x / (float)t.y;
    FloatRect body({ env.iglooFeet.x, env.iglooFeet.y - env.iglooHeight }, { width, env.iglooHeight });
    if (body.position.x > camera.getCenter().x + viewW || body.position.x + width < camera.getCenter().x - viewW) return;

    uint8_t alpha = 255;   // solid: he really goes inside (the screen fades to black, then he is in the cave)

    if (igloo.loaded)
        DrawArtFeet(window, igloo, { body.position.x + width * 0.5f, env.iglooFeet.y + 6.0f }, env.iglooHeight, false,
            Color(255, 255, 255, alpha));
    else
    {
        CircleShape dome(width * 0.5f, 40);
        dome.setScale({ 1.0f, env.iglooHeight / (width * 0.5f) * 0.5f });
        dome.setPosition(body.position);
        dome.setFillColor(Color(225, 235, 245, alpha));
        window.draw(dome);
    }
}

void DrawEnvironmentOverlay(RenderTarget& window, const LevelEnvironment& env, const EnvironmentTextures& textures)
{
    window.setView(View(FloatRect({ 0.0f, 0.0f }, { viewW, SCREEN_H })));

    // Part slots (top-left): crystal, gear, fin
    for (int i = 0; i < (int)env.parts.size() && i < 3; i++)
    {
        Vector2f slot = { 30.0f + i * 50.0f, 30.0f };
        DrawCircle(window, slot, 20.0f, Color(20, 30, 50, 140));
        if (env.parts[i].collected)
        {
            ShipPart icon = env.parts[i];
            icon.collected = false;
            icon.position = slot;
            DrawShipPart(window, icon, 0.0f);
        }
        else
        {
            DrawCircle(window, slot, 5.0f, Color(255, 255, 255, 80));
        }
    }

    // "LEVEL 2 - The Giant Mountains" fades in and out when you enter a level
    if (env.bannerTimer > 0.0f && textures.hasFont)
    {
        float t = env.bannerTimer;
        float alpha = min(1.0f, min(t, 3.0f - t) * 2.0f);
        Text text(textures.font, GetLevelName(env.levelNumber), 30);
        text.setFillColor(Color(255, 255, 255, (uint8_t)(255 * alpha)));
        text.setOutlineThickness(3.0f);
        text.setOutlineColor(Color(32, 37, 53, (uint8_t)(255 * alpha)));
        FloatRect bounds = text.getLocalBounds();
        text.setPosition({ (viewW - bounds.size.x) * 0.5f, 90.0f });
        window.draw(text);
    }

    if (env.gameCompleted && textures.hasFont)
    {
        Text text(textures.font, "Fly me to the moon!", 40);
        text.setFillColor(Color(255, 230, 150));
        text.setOutlineThickness(3.0f);
        text.setOutlineColor(PAL_NIGHT);
        FloatRect bounds = text.getLocalBounds();
        text.setPosition({ (viewW - bounds.size.x) * 0.5f, 200.0f });
        window.draw(text);
    }
}
