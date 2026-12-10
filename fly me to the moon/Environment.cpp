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

static void ClearEnvironment(LevelEnvironment& env)
{
    env.solidBlocks.clear();
    env.movingPlatforms.clear();
    env.hazards.clear();
    env.pushables.clear();
    env.buttons.clear();
    env.gates.clear();
    env.checkpoints.clear();
    env.parts.clear();
    env.chasers.clear();
    env.decor.clear();
    env.friendFreed = false;
    env.friendRunTimer = 0.0f;
    env.friendCrystalIndex = -1;
    env.fireWallOn = false;
    env.gameCompleted = false;
}

// ============================================================
//  LEVEL BUILDING HELPERS (all positions are world pixels)
//  Player: 35 x 45, jumps ~100 px high and ~200 px far.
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

static void AddGate(LevelEnvironment& env, float x, float groundY, float h, int id)
{
    Gate g;
    g.position = { x, groundY - h };
    g.size = { 32.0f, h };
    g.id = id;
    env.gates.push_back(g);
}

static void AddDecor(LevelEnvironment& env, float x, float groundY, DecorType type, float scale = 1.0f)
{
    env.decor.push_back({ { x, groundY }, type, scale });
}

// A row of snowy pines between x0 and x1 (spacing varies a little)
static void AddPines(LevelEnvironment& env, float x0, float x1, float groundY, float scale = 1.0f)
{
    int i = (int)x0;
    for (float x = x0; x < x1; x += 140.0f + Hash01(i++) * 120.0f)
        AddDecor(env, x, groundY, DecorType::Pine, scale * (0.7f + Hash01(i * 7) * 0.6f));
}

// ============================================================
// LEVEL 1: Crash Site & Crystal Cave   (x = 0 .. 5400)
// teaches: run, jump, PUSH, PULL
// ============================================================
static void BuildLevel1(LevelEnvironment& env)
{
    const float o = LEVEL1_START;

    // ---------------- ZONE A: crash site + run-up (x 0 .. 2100) ----------------
    // A long, safe run first: nothing dangerous until x = 1300 (about 3 seconds of running).
    AddGround(env, o + 0.0f, 500.0f, 1600.0f);
    AddDecor(env, o + 150.0f, 500.0f, DecorType::CrashedShip);
    AddCheckpoint(env, o + 300.0f, 500.0f, true);            // start lantern (already lit)
    AddPines(env, o + 420.0f, o + 1250.0f, 500.0f);

    // The slow scripted ice wave: starts behind you once you begin running
    ChaseWall wave;
    wave.startX = o - 250.0f;
    wave.x = wave.startX;
    wave.triggerX = o + 450.0f;
    wave.stopX = o + 2080.0f;    // breaks on the cave entrance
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
    AddPines(env, o + 1800.0f, o + 2000.0f, 500.0f, 0.8f);

    // ---------------- ZONE B: Crystal Cave, PUSH + climb -> PART 1 (x 2100 .. 3800) ----------------
    env.caveStartX = o + 2100.0f;
    env.caveEndX = o + 4850.0f;
    AddBlock(env, o + 2100.0f, -100.0f, 2750.0f, 220.0f, BlockType::CaveWall);   // cave ceiling (y up to 120)
    AddCheckpoint(env, o + 2200.0f, 500.0f);                                     // cave entrance lantern

    AddGround(env, o + 2160.0f, 500.0f, 660.0f);                                 // floor up to the dip

    // (3) Crystals fall on a fixed rhythm: watch, then go
    AddFallingCrystal(env, o + 2380.0f, 120.0f, 500.0f, 0.4f, 1.5f);
    AddFallingCrystal(env, o + 2470.0f, 120.0f, 500.0f, 1.2f, 1.5f);

    // (4) Push the rock into the dip. (5) The ceiling is too low to jump over the dip.
    AddPushable(env, o + 2580.0f, 500.0f, 90.0f, 50.0f, PushStyle::Rock, false);
    AddBlock(env, o + 2720.0f, 120.0f, 300.0f, 325.0f, BlockType::CaveWall);     // low ceiling: bottom at y 445
    // The dip is only 2 px wider than the rock, so once the rock drops in it fills the hole
    // and its top is level with the floor (50 deep = rock height).
    AddGround(env, o + 2820.0f, 550.0f, 92.0f);                                  // dip floor
    AddSpikesOnFloor(env, o + 2822.0f, 550.0f, 88.0f);                           // crystal spikes inside the dip
    AddDecor(env, o + 2866.0f, 550.0f, DecorType::CrystalCluster, 0.6f);
    AddGround(env, o + 2912.0f, 500.0f, 1888.0f);                                // floor after the dip (to x 4800)

    AddCheckpoint(env, o + 3070.0f, 500.0f);                                     // after the tunnel

    // (6) Second rhythm of crystals, then the heavy rock you climb (can't push it)
    AddFallingCrystal(env, o + 3160.0f, 120.0f, 500.0f, 0.0f, 1.7f);
    AddFallingCrystal(env, o + 3240.0f, 120.0f, 500.0f, 0.8f, 1.7f);
    AddBlock(env, o + 3330.0f, 430.0f, 75.0f, 70.0f, BlockType::HeavyRock);
    // (7) PART 1 (crystal) on the high shelf: floor -> heavy rock -> shelf
    AddIcePlatform(env, o + 3440.0f, 345.0f, 230.0f);
    env.parts.push_back({ { o + 3600.0f, 315.0f }, PartType::Crystal });
    AddDecor(env, o + 3500.0f, 345.0f, DecorType::CrystalCluster, 0.5f);

    // ---------------- ZONE C: free the friend (PULL) + exit (x 3800 .. 5400) ----------------
    AddCheckpoint(env, o + 3900.0f, 500.0f);

    // (8) Friend pinned by a crystal: PULL the crystal off its leg (left)
    env.friendCrystalIndex = AddPushable(env, o + 4100.0f, 500.0f, 45.0f, 60.0f, PushStyle::Crystal, true);
    env.friendCrystalStartX = o + 4100.0f;
    env.friendPos = { o + 4172.0f, 500.0f };   // close enough that the crystal sits on its leg

    // (10) Crate stuck in a recess under the exit ledge: PULL it out, use it as a step.
    //      Ledge top is 130 px above the floor (too high), crate top to ledge is only 80.
    AddBlock(env, o + 4640.0f, 370.0f, 70.0f, 70.0f, BlockType::CaveWall);      // overhang (bottom at y 440)
    AddGround(env, o + 4710.0f, 370.0f, 990.0f);                                 // exit ledge (to x 5700)
    AddPushable(env, o + 4652.0f, 500.0f, 55.0f, 55.0f, PushStyle::Crate, true);

    // (11) Lantern checkpoint + sign -> Level 2 (out of the cave)
    AddCheckpoint(env, o + 5000.0f, 370.0f);
    AddDecor(env, o + 5150.0f, 370.0f, DecorType::Signpost);
    AddPines(env, o + 5220.0f, o + 5400.0f, 370.0f, 0.9f);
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
    AddCheckpoint(env, o + 200.0f, 370.0f);           // (1) checkpoint lantern
    AddPines(env, o + 350.0f, o + 680.0f, 370.0f, 1.2f);

    // Spikes cover the whole valley floor
    AddSpikeValley(env, o + 700.0f, 1650.0f);

    AddIcePlatform(env, o + 820.0f, 350.0f, 140.0f);                              // (2) easy static
    AddMovingPlatform(env, o + 1060.0f, 330.0f, 120.0f, o + 1300.0f, 330.0f, 110.0f); // (3) moves left-right
    AddIcePlatform(env, o + 1480.0f, 300.0f, 55.0f);                              // (4) tiny, precise
    AddMovingPlatform(env, o + 1610.0f, 240.0f, 130.0f, o + 2010.0f, 240.0f, 140.0f); // (5) catch it at its far LEFT
    AddMovingPlatform(env, o + 2200.0f, 200.0f, 80.0f, o + 2200.0f, 390.0f, 90.0f);   // (6) up-down

    // (7) Far cliff with PART 2 (gear) - visible high on the right
    AddGround(env, o + 2350.0f, 230.0f, 750.0f);
    env.parts.push_back({ { o + 2700.0f, 195.0f }, PartType::Gear });
    AddDecor(env, o + 2560.0f, 230.0f, DecorType::Pine, 1.3f);
    AddDecor(env, o + 2880.0f, 230.0f, DecorType::Pine, 1.5f);

    // Background beat: the friend glimpsed far away
    AddDecor(env, o + 3020.0f, 230.0f, DecorType::Friend, 0.45f);
}

// ============================================================
// LEVEL 3: The Chase   (x = 8500 .. 13300)
// uses everything: jump, PUSH, PULL, BUTTON
// ============================================================
static void BuildLevel3(LevelEnvironment& env)
{
    const float o = LEVEL3_START;

    // Drop down from the mountain cliff onto the run-up ground
    AddGround(env, o + 0.0f, 460.0f, 700.0f);
    AddCheckpoint(env, o + 120.0f, 460.0f);           // touching the beast = back here
    AddPines(env, o + 200.0f, o + 650.0f, 460.0f);

    // The ice beast: spawns on the left and moves right at a fixed speed (no AI)
    ChaseWall beast;
    beast.isBeast = true;
    beast.startX = o - 300.0f;
    beast.x = beast.startX;
    beast.triggerX = o + 260.0f;
    beast.stopX = WORLD_END;
    beast.speed = 120.0f;      // tune in playtest
    beast.width = 170.0f;
    beast.top = 300.0f;
    beast.bottom = 600.0f;
    env.chasers.push_back(beast);

    // ---------------- A: moving platforms over spikes ----------------
    AddSpikeValley(env, o + 700.0f, 900.0f);
    AddMovingPlatform(env, o + 760.0f, 420.0f, 110.0f, o + 940.0f, 420.0f, 110.0f);   // left-right
    AddMovingPlatform(env, o + 1070.0f, 300.0f, 90.0f, o + 1070.0f, 450.0f, 95.0f, 0.5f); // up-down
    AddMovingPlatform(env, o + 1230.0f, 380.0f, 110.0f, o + 1450.0f, 380.0f, 125.0f); // left-right

    // ---------------- B: button gate + PULL step ----------------
    AddGround(env, o + 1600.0f, 500.0f, 700.0f);
    AddButton(env, o + 1720.0f, 500.0f, 50.0f, 1);    // (2) stand on BUTTON: gate opens (taught here)
    AddGate(env, o + 1950.0f, 500.0f, 170.0f, 1);     // too tall to jump

    // (3) crate hidden under a ledge: PULL it out, jump on it to climb the wall
    AddBlock(env, o + 2180.0f, 370.0f, 120.0f, 50.0f, BlockType::CaveWall);   // overhang (bottom at y 420)
    AddGround(env, o + 2300.0f, 370.0f, 400.0f);                               // tall wall, top 130 above the floor
    AddPushable(env, o + 2235.0f, 500.0f, 55.0f, 55.0f, PushStyle::Crate, true);

    // ---------------- C: last jumps (small hops, beast close behind) ----------------
    AddSpikeValley(env, o + 2700.0f, 750.0f);
    AddIcePlatform(env, o + 2810.0f, 380.0f, 65.0f);
    AddIcePlatform(env, o + 2970.0f, 330.0f, 65.0f);
    AddIcePlatform(env, o + 3130.0f, 380.0f, 65.0f);
    AddIcePlatform(env, o + 3290.0f, 350.0f, 65.0f);

    // ---------------- D: trapped - the friend returns ----------------
    AddGround(env, o + 3450.0f, 460.0f, 1350.0f);
    AddButton(env, o + 3700.0f, 460.0f, 80.0f, 2);     // (5) big BUTTON calls the friend
    env.fireButtonId = 2;
    env.fireWallX = o + 3540.0f;                       // FIRE wall stops the beast here
    AddGate(env, o + 3950.0f, 460.0f, 330.0f, 2);      // dead end until the friend comes

    env.parts.push_back({ { o + 4150.0f, 420.0f }, PartType::Fin });   // (6) PART 3: fin
    AddDecor(env, o + 4450.0f, 460.0f, DecorType::RepairedShip);
    env.exitZone = FloatRect({ o + 4380.0f, 360.0f }, { 140.0f, 100.0f });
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
            env.spawnPoint = { c.position.x - 17.5f, c.position.y - 46.0f };
            break;
        }
    }
    // Earlier parts count as collected when you skip ahead
    for (ShipPart& p : env.parts)
        p.collected = (p.position.x < levelStart);

    env.levelNumber = levelNumber;
    env.bannerTimer = 3.0f;
}

bool IsAtLevelExit(const LevelEnvironment& env, const FloatRect& playerBounds)
{
    for (const ShipPart& p : env.parts)
        if (!p.collected) return false;   // the ship needs all three parts
    return env.exitZone.findIntersection(playerBounds).has_value();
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
        if (!g.isOpen && box.findIntersection(g.getBounds())) return true;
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
                if (!g.isOpen && next.findIntersection(g.getBounds())) landY = min(landY, g.position.y);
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

        if (btn.isPressed)
            for (Gate& g : env.gates)
                if (g.id == btn.targetId) g.isOpen = true;

        if (btn.isPressed && btn.targetId == env.fireButtonId)
            env.fireWallOn = true;
    }
    for (Gate& g : env.gates)
        if (g.isOpen) g.openAmount = min(1.0f, g.openAmount + dt * 1.5f);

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
                env.spawnPoint = { c.position.x - 17.5f, c.position.y - 46.0f };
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

    // Friend is free once its crystal has been moved off its leg (pulled away, or pushed)
    if (!env.friendFreed && env.friendCrystalIndex >= 0)
    {
        if (fabs(env.pushables[env.friendCrystalIndex].position.x - env.friendCrystalStartX) > 30.0f)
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
bool LoadEnvironmentTextures(EnvironmentTextures& textures)
{
    textures.hasSky = textures.sky.loadFromFile(SKY_FILE);
    textures.hasCloud = textures.cloud.loadFromFile(CLOUD_FILE);
    textures.hasMountains = textures.mountains.loadFromFile(MOUNTAINS_FILE);
    textures.hasGround = textures.snowGround.loadFromFile(GROUND_FILE);

    if (!textures.hasSky) cout << "Could not load " << SKY_FILE << " (drawing a gradient instead)\n";
    if (!textures.hasCloud) cout << "Could not load " << CLOUD_FILE << " (drawing circle clouds instead)\n";
    if (!textures.hasMountains) cout << "Could not load " << MOUNTAINS_FILE << " (drawing triangle mountains instead)\n";
    if (!textures.hasGround) cout << "Could not load " << GROUND_FILE << " (drawing coloured ground instead)\n";

    // Repeat horizontally so long floors and the parallax can loop (Project 13 idea)
    textures.mountains.setRepeated(true);
    textures.snowGround.setRepeated(true);
    textures.mountains.setSmooth(true);
    textures.snowGround.setSmooth(true);
    textures.cloud.setSmooth(true);
    textures.sky.setSmooth(true);

    // Optional font for the level banner
    const string fonts[] = { "C:/Windows/Fonts/arialbd.ttf", "C:/Windows/Fonts/arial.ttf", "arial.ttf",
                             "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf" };
    for (const string& f : fonts)
    {
        if (textures.font.openFromFile(f)) { textures.hasFont = true; break; }
    }

    return textures.hasSky && textures.hasMountains && textures.hasGround;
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
static void DrawSnowGround(RenderTarget& window, const SolidBlock& b, const EnvironmentTextures& textures)
{
    // Ice body (also fills below the texture strip)
    DrawBox(window, b.position, b.size, Color(80, 146, 172));

    if (textures.hasGround)
    {
        const float scale = 0.6f;
        const int cropTop = 360;   // where the snow starts in ground.png
        Vector2u gSize = textures.snowGround.getSize();
        int cropHeight = min((int)gSize.y - cropTop, (int)((b.size.y + 8.0f) / scale));
        float tileW = gSize.x * scale;   // one copy of the picture, in world pixels

        // The picture's left and right edges don't match, so every second copy is
        // mirrored: then the edges always touch their own mirror image (no seam).
        // Tiles are counted from world x = 0 so neighbouring blocks line up.
        int firstTile = (int)floor(b.position.x / tileW);
        int lastTile = (int)floor((b.position.x + b.size.x - 0.01f) / tileW);
        for (int k = firstTile; k <= lastTile; k++)
        {
            float tileLeft = k * tileW;
            float a = max(b.position.x, tileLeft);                    // visible part of this tile
            float e = min(b.position.x + b.size.x, tileLeft + tileW);
            int width = max(1, (int)ceil((e - a) / scale));

            Sprite ground(textures.snowGround);
            if (k % 2 == 0)
            {
                ground.setTextureRect(IntRect({ (int)((a - tileLeft) / scale), cropTop }, { width, cropHeight }));
                ground.setScale({ scale, scale });
                ground.setPosition({ a, b.position.y - 8.0f });
            }
            else
            {
                int texLeft = (int)gSize.x - (int)ceil((e - tileLeft) / scale);
                ground.setTextureRect(IntRect({ max(0, texLeft), cropTop }, { width, cropHeight }));
                ground.setScale({ -scale, scale });                   // mirrored copy
                ground.setPosition({ e, b.position.y - 8.0f });
            }
            window.draw(ground);
        }
    }
    else
    {
        DrawBox(window, b.position, b.size, PAL_ICE);
        // a few darker cracks for texture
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
}

static void DrawIcePlatform(RenderTarget& window, Vector2f pos, Vector2f size, bool moving, float time)
{
    DrawIcicles(window, pos.x, pos.y + size.y - 2.0f, size.x, 14.0f, 14.0f, PAL_SKYICE);
    DrawBox(window, pos, size, PAL_SKYICE, 2.0f, PAL_ICE);
    DrawBox(window, { pos.x, pos.y - 3.0f }, { size.x, 8.0f }, PAL_SNOW);
    // shine
    DrawBox(window, { pos.x + 8.0f, pos.y + 9.0f }, { size.x * 0.35f, 3.0f }, Color(255, 255, 255, 120));

    if (moving)   // glowing rune dots so players learn "this one moves"
    {
        uint8_t a = (uint8_t)(150 + 100 * sin(time * 4.0f));
        for (float x = pos.x + 12.0f; x < pos.x + size.x - 8.0f; x += 24.0f)
            DrawCircle(window, { x, pos.y + 15.0f }, 3.0f, Color(255, 240, 160, a));
    }
}

static void DrawCaveWall(RenderTarget& window, const SolidBlock& b)
{
    DrawBox(window, b.position, b.size, PAL_DEEP);
    // rocky blobs
    int i = (int)(b.position.x + b.position.y);
    for (float x = b.position.x + 15.0f; x < b.position.x + b.size.x - 10.0f; x += 45.0f)
    {
        for (float y = b.position.y + 15.0f; y < b.position.y + b.size.y - 10.0f; y += 40.0f)
        {
            float r = 8.0f + Hash01(i) * 10.0f;
            float dx = Hash01(i + 1) * 15.0f;
            float dy = Hash01(i + 2) * 10.0f;
            i += 3;
            DrawCircle(window, { x + dx, y + dy }, r, Color(0x3A, 0x4E, 0x70));
        }
    }
    // icicles hanging from the bottom edge
    DrawIcicles(window, b.position.x, b.position.y + b.size.y, b.size.x, 22.0f, 22.0f, PAL_SKYICE);
}

static void DrawHeavyRock(RenderTarget& window, const SolidBlock& b)
{
    DrawBox(window, b.position, b.size, PAL_MAUVE, 3.0f, Color(0x6E, 0x60, 0x6A));
    DrawBox(window, { b.position.x + 6.0f, b.position.y + 6.0f }, { b.size.x * 0.4f, 6.0f }, Color(0xB8, 0xA8, 0xB0));
    DrawBox(window, { b.position.x, b.position.y - 4.0f }, { b.size.x, 8.0f }, PAL_SNOW);
}

static void DrawSpikes(RenderTarget& window, const Hazard& h)
{
    // Drawn a little taller than the hitbox so near-misses feel fair
    float baseY = h.position.y + h.size.y;
    float spikeH = h.size.y + 8.0f;
    int i = (int)h.position.x;
    for (float x = h.position.x; x < h.position.x + h.size.x - 4.0f; x += 16.0f)
    {
        float tall = spikeH * (0.75f + Hash01(i++) * 0.35f);
        DrawTriangle(window, { x, baseY }, { x + 16.0f, baseY }, { x + 8.0f, baseY - tall }, PAL_SKYICE);
        DrawTriangle(window, { x + 5.0f, baseY }, { x + 9.0f, baseY }, { x + 8.0f, baseY - tall + 4.0f }, PAL_SNOW);
    }
}

static void DrawFallingCrystal(RenderTarget& window, const Hazard& h, float time)
{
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

static void DrawPushable(RenderTarget& window, const PushableObject& obj)
{
    Vector2f p = obj.position, s = obj.size;
    if (obj.style == PushStyle::Rock)
    {
        DrawBox(window, p, s, Color(0x8A, 0x7A, 0x86), 3.0f, Color(0x5E, 0x52, 0x5C));
        DrawBox(window, { p.x + 10.0f, p.y + 8.0f }, { s.x * 0.5f, 6.0f }, Color(0xB0, 0xA0, 0xAA));
        DrawBox(window, { p.x + s.x * 0.6f, p.y + s.y * 0.5f }, { 3.0f, s.y * 0.4f }, Color(0x5E, 0x52, 0x5C));
        DrawBox(window, { p.x + 4.0f, p.y - 3.0f }, { s.x - 8.0f, 6.0f }, PAL_SNOW);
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

static void DrawButton(RenderTarget& window, const Button& btn)
{
    float capH = btn.isPressed ? 4.0f : btn.size.y;
    Color cap = btn.isPressed ? Color(120, 230, 140) : Color(255, 200, 70);
    DrawBox(window, { btn.position.x + 6.0f, btn.position.y + btn.size.y - capH }, { btn.size.x - 12.0f, capH }, cap,
        2.0f, Color(90, 70, 40));
    DrawBox(window, { btn.position.x, btn.position.y + btn.size.y - 4.0f }, { btn.size.x, 4.0f }, Color(70, 60, 60));
}

static void DrawGate(RenderTarget& window, const Gate& g)
{
    // Slides down into the ground when open (the ground is drawn after it, hiding the bottom)
    float drop = g.size.y * g.openAmount;
    Vector2f p = { g.position.x, g.position.y + drop };
    DrawBox(window, p, g.size, Color(120, 200, 235, 220), 3.0f, PAL_SNOW);
    for (float y = p.y + 30.0f; y < p.y + g.size.y; y += 40.0f)
    {
        DrawBox(window, { p.x + 4.0f, y }, { g.size.x - 8.0f, 3.0f }, PAL_SNOW);
        DrawCircle(window, { p.x + g.size.x * 0.5f, y + 18.0f }, 4.0f, Color(255, 210, 90));
    }
}

static void DrawCheckpoint(RenderTarget& window, const Checkpoint& c, float time)
{
    Vector2f b = c.position;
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
    DrawCircle(window, p, 26.0f, Color(255, 240, 180, 50));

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

// The small friend (same kind as the ice beast, but tiny and warm).
// pinned = stuck under the crystal: cold pale fur, sad face, struggles now and then, one leg stretched left.
// Otherwise warm: cream fur, orange inner glow, happy face.
static void DrawFriend(RenderTarget& window, Vector2f base, float scale, uint8_t alpha = 255,
    bool pinned = false, float time = 0.0f)
{
    float s = scale;
    Color fur = pinned ? Color(205, 220, 238) : Color(255, 238, 218);
    Color furShade = pinned ? Color(165, 185, 210) : Color(240, 200, 165);
    Color dark = Color(60, 45, 55);

    // Struggle in short bursts: a quick shiver, then rest
    float shiver = 0.0f;
    if (pinned && fmod(time, 1.8f) < 0.6f) shiver = sin(time * 45.0f) * 2.0f * s;
    Vector2f c = { base.x + shiver, base.y - 27.0f * s };   // body centre

    // Warm glow around it (the friend's "fire skin"). Added light, so it also glows in the dark cave.
    if (!pinned)
    {
        for (int i = 0; i < 7; i++)   // many faint rings = soft light that fades out at the edge
        {
            CircleShape glow((52.0f - i * 6.0f) * s);
            glow.setOrigin({ glow.getRadius(), glow.getRadius() });
            glow.setPosition(c);
            glow.setFillColor(WithAlpha(Color(28, 17, 5), alpha));
            window.draw(glow, BlendAdd);
        }
    }

    // Feet (the left one is stretched out under the crystal while pinned)
    if (pinned)
        DrawOval(window, { base.x - 30.0f * s, base.y - 6.0f * s }, 15.0f * s, 6.0f * s, WithAlpha(furShade, alpha));
    else
        DrawOval(window, { c.x - 12.0f * s, base.y - 5.0f * s }, 10.0f * s, 6.0f * s, WithAlpha(furShade, alpha));
    DrawOval(window, { c.x + 12.0f * s, base.y - 5.0f * s }, 10.0f * s, 6.0f * s, WithAlpha(furShade, alpha));

    // Ears, body and fluffy tufts on top
    DrawTriangle(window, { c.x - 20.0f * s, c.y - 16.0f * s }, { c.x - 8.0f * s, c.y - 22.0f * s },
        { c.x - 20.0f * s, c.y - 34.0f * s }, WithAlpha(pinned ? furShade : Color(250, 150, 70), alpha));
    DrawTriangle(window, { c.x + 20.0f * s, c.y - 16.0f * s }, { c.x + 8.0f * s, c.y - 22.0f * s },
        { c.x + 20.0f * s, c.y - 34.0f * s }, WithAlpha(pinned ? furShade : Color(250, 150, 70), alpha));
    DrawOval(window, c, 26.0f * s, 25.0f * s, WithAlpha(fur, alpha), 0.0f, 2.0f * s, WithAlpha(furShade, alpha));
    for (int i = -1; i <= 1; i++)
        DrawCircle(window, { c.x + i * 9.0f * s, c.y - 23.0f * s }, 6.0f * s, WithAlpha(fur, alpha));

    // Orange belly glow (only once it is free and warm)
    if (!pinned)
        DrawOval(window, { c.x, c.y + 8.0f * s }, 14.0f * s, 11.0f * s, WithAlpha(Color(255, 180, 100), alpha));

    // Face
    float eyeY = c.y - 6.0f * s;
    if (pinned)
    {
        // sad eyes with worried brows, and a tear now and then
        DrawCircle(window, { c.x - 9.0f * s, eyeY }, 4.0f * s, WithAlpha(dark, alpha));
        DrawCircle(window, { c.x + 9.0f * s, eyeY }, 4.0f * s, WithAlpha(dark, alpha));
        DrawCircle(window, { c.x - 8.0f * s, eyeY - 1.5f * s }, 1.3f * s, WithAlpha(Color::White, alpha));
        DrawCircle(window, { c.x + 10.0f * s, eyeY - 1.5f * s }, 1.3f * s, WithAlpha(Color::White, alpha));
        RectangleShape brow({ 9.0f * s, 2.0f * s });
        brow.setFillColor(WithAlpha(dark, alpha));
        brow.setPosition({ c.x - 14.0f * s, eyeY - 7.0f * s });
        brow.setRotation(degrees(-18.0f));
        window.draw(brow);
        brow.setPosition({ c.x + 6.0f * s, eyeY - 10.0f * s });
        brow.setRotation(degrees(18.0f));
        window.draw(brow);
        DrawBox(window, { c.x - 4.0f * s, c.y + 6.0f * s }, { 8.0f * s, 2.0f * s }, WithAlpha(dark, alpha));
        float tear = fmod(time * 0.8f, 1.0f);
        DrawCircle(window, { c.x + 12.0f * s, eyeY + 6.0f * s + tear * 14.0f * s }, 2.2f * s,
            WithAlpha(Color(140, 210, 255, (uint8_t)(220 * (1.0f - tear))), alpha));
    }
    else
    {
        // happy closed eyes (^ ^), rosy cheeks, little open smile
        for (int side = -1; side <= 1; side += 2)
        {
            float ex = c.x + side * 9.0f * s;
            DrawTriangle(window, { ex - 5.0f * s, eyeY + 2.0f * s }, { ex + 5.0f * s, eyeY + 2.0f * s },
                { ex, eyeY - 4.0f * s }, WithAlpha(dark, alpha));
            DrawTriangle(window, { ex - 3.0f * s, eyeY + 2.5f * s }, { ex + 3.0f * s, eyeY + 2.5f * s },
                { ex, eyeY - 1.0f * s }, WithAlpha(fur, alpha));
            DrawCircle(window, { ex + side * 4.0f * s, eyeY + 7.0f * s }, 3.5f * s, WithAlpha(Color(255, 150, 120, 160), alpha));
        }
        DrawOval(window, { c.x, c.y + 6.0f * s }, 4.0f * s, 3.0f * s, WithAlpha(Color(200, 80, 60), alpha));
    }
}

// The ice beast: a big white fluffy yeti with glowing blue eyes, running right and breathing frost.
// roaring = it has been stopped (cave entrance, fire wall): arms up, mouth wide open.
static void DrawYeti(RenderTarget& window, Vector2f base, float height, float time, bool roaring)
{
    float s = height / 150.0f;
    Color fur(238, 244, 250), furShade(196, 212, 230), outline(150, 175, 200);
    Color face(150, 180, 212), dark(40, 50, 80);

    float stride = roaring ? 0.0f : sin(time * 9.0f);
    float bob = roaring ? sin(time * 30.0f) * 1.5f * s : -fabs(stride) * 6.0f * s;
    Vector2f c = { base.x, base.y - 72.0f * s + bob };   // body centre

    // Back arm, legs
    float swing = roaring ? -150.0f : stride * 35.0f;
    DrawOval(window, { c.x - 44.0f * s, c.y + 4.0f * s }, 14.0f * s, 32.0f * s, furShade, -swing * 0.6f);
    DrawOval(window, { base.x - 20.0f * s - stride * 12.0f * s, base.y - 12.0f * s }, 18.0f * s, 13.0f * s, furShade);
    DrawOval(window, { base.x + 20.0f * s + stride * 12.0f * s, base.y - 12.0f * s }, 18.0f * s, 13.0f * s, furShade);

    // Body with fluffy tufts around the top and back
    DrawOval(window, c, 58.0f * s, 64.0f * s, fur, 0.0f, 3.0f * s, outline);
    for (int i = 0; i < 9; i++)
    {
        float ang = 3.14159f * (0.85f + i * 0.12f);   // from the back, over the top
        DrawCircle(window, { c.x + cos(ang) * 54.0f * s, c.y + sin(ang) * 60.0f * s }, 11.0f * s, fur);
    }
    DrawOval(window, { c.x + 4.0f * s, c.y + 22.0f * s }, 34.0f * s, 30.0f * s, Color(248, 251, 253));

    // Horns
    DrawTriangle(window, { c.x - 22.0f * s, c.y - 52.0f * s }, { c.x - 6.0f * s, c.y - 58.0f * s },
        { c.x - 26.0f * s, c.y - 84.0f * s }, Color(205, 215, 230));
    DrawTriangle(window, { c.x + 10.0f * s, c.y - 58.0f * s }, { c.x + 26.0f * s, c.y - 52.0f * s },
        { c.x + 24.0f * s, c.y - 84.0f * s }, Color(205, 215, 230));

    // Face (looking right, where it runs)
    Vector2f f = { c.x + 20.0f * s, c.y - 22.0f * s };
    DrawOval(window, f, 30.0f * s, 25.0f * s, face);
    for (int i = 0; i < 2; i++)
    {
        Vector2f e = { f.x - 10.0f * s + i * 22.0f * s, f.y - 6.0f * s };
        DrawCircle(window, e, 10.0f * s, Color(90, 200, 255, 80));   // glow
        DrawCircle(window, e, 5.5f * s, Color(60, 170, 230));
        DrawCircle(window, { e.x + 1.5f * s, e.y - 1.5f * s }, 2.0f * s, Color::White);
        RectangleShape brow({ 16.0f * s, 4.0f * s });
        brow.setFillColor(dark);
        brow.setPosition({ e.x - 8.0f * s, e.y - (i == 0 ? 12.0f : 6.0f) * s });
        brow.setRotation(degrees(i == 0 ? 20.0f : -20.0f));
        window.draw(brow);
    }
    float mouthH = roaring ? 14.0f + 3.0f * sin(time * 20.0f) : 6.0f;
    Vector2f m = { f.x + 6.0f * s, f.y + 12.0f * s };
    DrawOval(window, m, 13.0f * s, mouthH * s, dark);
    DrawTriangle(window, { m.x - 9.0f * s, m.y - mouthH * s * 0.8f }, { m.x - 3.0f * s, m.y - mouthH * s * 0.8f },
        { m.x - 6.0f * s, m.y }, Color::White);
    DrawTriangle(window, { m.x + 3.0f * s, m.y - mouthH * s * 0.8f }, { m.x + 9.0f * s, m.y - mouthH * s * 0.8f },
        { m.x + 6.0f * s, m.y }, Color::White);

    // Front arm (swings while running, raised while roaring)
    DrawOval(window, { c.x + 40.0f * s, c.y + 10.0f * s }, 15.0f * s, 32.0f * s, fur, swing, 2.0f * s, outline);

    // Frost breath: puffs drift out of the mouth, grow and fade (cyan = ice, like the team's fireworks idea)
    int puffs = roaring ? 18 : 10;
    float reach = (roaring ? 110.0f : 60.0f) * s;
    for (int i = 0; i < puffs; i++)
    {
        float u = fmod(time * 1.8f + i / (float)puffs, 1.0f);
        Vector2f p = { m.x + 10.0f * s + u * reach, m.y + sin(time * 4.0f + i * 1.7f) * 8.0f * s * u - u * 10.0f * s };
        DrawCircle(window, p, (3.0f + u * 9.0f) * s, Color(205, 240, 255, (uint8_t)(170 * (1.0f - u))));
    }
}

static void DrawShip(RenderTarget& window, Vector2f base, bool crashed, bool glowing, float time)
{
    if (glowing)
        DrawCircle(window, { base.x, base.y - 40.0f }, 90.0f + 6.0f * sin(time * 4.0f), Color(255, 240, 170, 50));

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

static void DrawSignpost(RenderTarget& window, Vector2f base)
{
    DrawBox(window, { base.x - 3.0f, base.y - 70.0f }, { 6.0f, 70.0f }, Color(110, 75, 50));
    ConvexShape arrow(5);
    arrow.setPoint(0, { base.x - 26.0f, base.y - 70.0f });
    arrow.setPoint(1, { base.x + 22.0f, base.y - 70.0f });
    arrow.setPoint(2, { base.x + 36.0f, base.y - 58.0f });
    arrow.setPoint(3, { base.x + 22.0f, base.y - 46.0f });
    arrow.setPoint(4, { base.x - 26.0f, base.y - 46.0f });
    arrow.setFillColor(Color(170, 115, 65));
    arrow.setOutlineThickness(2.0f);
    arrow.setOutlineColor(Color(110, 70, 40));
    window.draw(arrow);
    DrawBox(window, { base.x - 26.0f, base.y - 74.0f }, { 48.0f, 5.0f }, PAL_SNOW);
}

static void DrawCrystalCluster(RenderTarget& window, Vector2f base, float scale, float time)
{
    uint8_t glow = (uint8_t)(50 + 30 * sin(time * 2.0f + base.x));
    DrawCircle(window, { base.x, base.y - 20.0f * scale }, 50.0f * scale, Color(120, 220, 255, glow));
    float offsets[] = { -18.0f, 0.0f, 16.0f };
    float heights[] = { 40.0f, 65.0f, 45.0f };
    for (int i = 0; i < 3; i++)
    {
        float x = base.x + offsets[i] * scale;
        DrawTriangle(window, { x - 9.0f * scale, base.y }, { x + 9.0f * scale, base.y }, { x, base.y - heights[i] * scale },
            Color(130, 225, 255, 220));
    }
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
    bool stopped = (c.x >= c.stopX - 0.5f) || (c.isBeast && env.fireWallOn && c.x >= env.fireWallX - 10.5f);
    Vector2f beastFeet = { c.x - 64.0f, GroundYAt(env, c.x - 64.0f) };

    if (!c.isBeast)
    {
        // Ice wave: a rolling wall of frost with a curling crest
        DrawBox(window, r.position, r.size, Color(200, 225, 240, 200));
        for (int i = 0; i < 8; i++)
        {
            float x = r.position.x + r.size.x - 20.0f - i * 40.0f;
            float bob = sin(time * 5.0f + i) * 6.0f;
            DrawCircle(window, { x, r.position.y + bob }, 24.0f - i * 1.5f, Color(235, 245, 250, 220));
        }
        DrawCircle(window, { r.position.x + r.size.x, r.position.y + 25.0f }, 28.0f, Color(245, 250, 255, 230));

        // Level 1: the ice beast rides at the front of its wave
        DrawYeti(window, beastFeet, 140.0f, time, stopped);
    }
    else
    {
        // Level 3: the ice beast itself (placeholder art until the artists' sprite arrives)
        DrawYeti(window, beastFeet, 155.0f, time, stopped);
    }
}

static void DrawFireWall(RenderTarget& window, float x, float groundY, float time)
{
    for (int i = 0; i < 6; i++)
    {
        float h = 160.0f + 50.0f * sin(time * 8.0f + i * 1.7f);
        float w = 22.0f;
        Color c = (i % 2 == 0) ? Color(255, 140, 50, 220) : Color(255, 200, 80, 200);
        DrawBox(window, { x - 66.0f + i * w, groundY - h }, { w, h }, c);
    }
    DrawCircle(window, { x - 5.0f, groundY - 100.0f }, 90.0f, Color(255, 150, 60, 50));
}

// ============================================================
// DRAWING - backgrounds (screen space, Project 13 parallax idea)
// ============================================================

// Width of the visible area, set at the start of DrawEnvironment from the camera
static float viewW = SCREEN_W;

static void DrawSky(RenderTarget& window, const EnvironmentTextures& textures)
{
    if (textures.hasSky)
    {
        Sprite sky(textures.sky);
        Vector2u s = textures.sky.getSize();
        sky.setScale({ viewW / (float)s.x, SCREEN_H / (float)s.y });
        window.draw(sky);
        return;
    }
    // Fallback: gradient made of thin bands
    for (int i = 0; i < 30; i++)
    {
        float t = i / 29.0f;
        DrawBox(window, { 0.0f, i * SCREEN_H / 30.0f }, { viewW, SCREEN_H / 30.0f + 1.0f },
            MixColor(Color(93, 160, 199), Color(170, 226, 254), t));
    }
}

static void DrawClouds(RenderTarget& window, const EnvironmentTextures& textures, float camLeft, float time)
{
    const float span = viewW + 900.0f;
    for (int i = 0; i < 3; i++)
    {
        // distance = speed x time, plus a tiny bit of camera parallax; fmod wraps it around
        float x = fmod(i * 600.0f - camLeft * 0.05f + time * (8.0f + i * 4.0f), span);
        if (x < 0.0f) x += span;
        x -= 450.0f;
        float y = 30.0f + i * 55.0f;
        float scale = 0.22f + i * 0.05f;

        if (textures.hasCloud)
        {
            Sprite cloud(textures.cloud);
            cloud.setScale({ scale, scale });
            cloud.setPosition({ x, y });
            cloud.setColor(Color(255, 255, 255, 220));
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
    // giantness 0 -> normal, 1 -> Level 2's "you are tiny" mountains
    float heightScale = 1.0f + 0.35f * giantness;

    if (textures.hasMountains)
    {
        Vector2u s = textures.mountains.getSize();
        float scaleX = viewW / (float)s.x * heightScale;
        float scaleY = SCREEN_H / (float)s.y * 0.85f * heightScale;
        float scroll = fmod(camLeft * 0.15f / scaleX, (float)s.x);

        Sprite mtn(textures.mountains);
        mtn.setTextureRect(IntRect({ (int)scroll, 0 }, { (int)(viewW / scaleX) + 2, (int)s.y }));
        mtn.setScale({ scaleX, scaleY });
        mtn.setPosition({ 0.0f, SCREEN_H - s.y * scaleY + 40.0f });
        window.draw(mtn);
        return;
    }

    // Fallback: a repeating row of triangle peaks
    float spacing = 260.0f * heightScale;
    float offset = fmod(camLeft * 0.15f, spacing);
    for (int i = -1; i < 6; i++)
    {
        float x = i * spacing - offset;
        float h = (220.0f + 60.0f * ((i + (int)(camLeft * 0.15f / spacing)) % 3)) * heightScale;
        DrawTriangle(window, { x - spacing * 0.7f, 560.0f }, { x + spacing * 0.7f, 560.0f }, { x, 560.0f - h },
            Color(160, 175, 205));
        DrawTriangle(window, { x - 30.0f, 560.0f - h + 45.0f }, { x + 30.0f, 560.0f - h + 45.0f }, { x, 560.0f - h },
            Color(230, 238, 248));
    }
}

// Mid-distance pine forest silhouettes (parallax 0.45). Taller in Level 2.
static void DrawForestLayer(RenderTarget& window, float camLeft, float giantness)
{
    const float parallax = 0.45f;
    const float spacing = 55.0f;
    float shifted = camLeft * parallax;
    int first = (int)floor(shifted / spacing) - 2;
    Color body = MixColor(Color(150, 170, 200), Color(135, 155, 195), giantness);
    for (int i = first; i < first + (int)(viewW / spacing) + 5; i++)
    {
        float x = i * spacing - shifted;
        float h = (60.0f + Hash01(i) * 70.0f) * (1.0f + giantness * 0.9f);
        float w = h * 0.32f;
        float baseY = 520.0f;
        DrawTriangle(window, { x - w, baseY }, { x + w, baseY }, { x, baseY - h }, body);
    }
    DrawBox(window, { 0.0f, 518.0f }, { viewW, 90.0f }, body);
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
    const EnvironmentTextures& textures, bool showHitboxes)
{
    // The camera can be any width (800 in the test main, ~1067 in the UI's 16:9 game screen).
    // Backgrounds are drawn in "screen" coordinates of that same size.
    viewW = camera.getSize().x;
    View screenView(FloatRect({ 0.0f, 0.0f }, camera.getSize()));

    float camLeft = camera.getCenter().x - viewW * 0.5f;
    float camRight = camLeft + viewW;

    // How deep into Level 2 the camera is (fades the giant mountains in and out)
    float giant = 0.0f;
    float camMid = camera.getCenter().x;
    if (camMid > LEVEL2_START - 400.0f && camMid < LEVEL3_START + 400.0f)
        giant = min(1.0f, min(camMid - (LEVEL2_START - 400.0f), (LEVEL3_START + 400.0f) - camMid) / 600.0f);

    // ---------- A. PARALLAX BACKGROUND (fixed screen coordinates) ----------
    window.setView(screenView);
    DrawSky(window, textures);

    // Level 3 is tense: the sky darkens a little
    float dusk = max(0.0f, min(1.0f, (camMid - (LEVEL3_START - 300.0f)) / 800.0f));
    if (dusk > 0.0f)
        DrawBox(window, { 0.0f, 0.0f }, { viewW, SCREEN_H }, Color(60, 40, 90, (uint8_t)(70 * dusk)));

    DrawClouds(window, textures, camLeft, env.time);
    DrawMountains(window, textures, camLeft, giant);
    DrawForestLayer(window, camLeft, giant);

    // ---------- B. WORLD (moves with the camera) ----------
    window.setView(camera);

    // Cave interior: dark air + soft fade at the entrance and exit
    if (camRight > env.caveStartX && camLeft < env.caveEndX)
    {
        DrawBox(window, { env.caveStartX, 0.0f }, { env.caveEndX - env.caveStartX, SCREEN_H }, Color(0x1C, 0x24, 0x3A));
        for (int i = 0; i < 8; i++)
        {
            uint8_t a = (uint8_t)(30 * (8 - i));
            DrawBox(window, { env.caveStartX - (i + 1) * 12.0f, 0.0f }, { 12.0f, SCREEN_H }, Color(0x1C, 0x24, 0x3A, a));
            DrawBox(window, { env.caveEndX + i * 12.0f, 0.0f }, { 12.0f, SCREEN_H }, Color(0x1C, 0x24, 0x3A, a));
        }
        // faint glowing crystals in the back wall
        for (float x = env.caveStartX + 150.0f; x < env.caveEndX - 100.0f; x += 330.0f)
            if (x > camLeft - 100.0f && x < camRight + 100.0f)
                DrawCrystalCluster(window, { x, 260.0f + Hash01((int)x) * 120.0f }, 0.45f, env.time);
    }

    // Decoration behind everything solid
    for (const Decor& d : env.decor)
    {
        if (d.position.x < camLeft - 200.0f || d.position.x > camRight + 200.0f) continue;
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
        case DecorType::Signpost:       DrawSignpost(window, d.position); break;
        case DecorType::Friend:         DrawFriend(window, d.position, d.scale, 200); break;
        case DecorType::CrystalCluster: DrawCrystalCluster(window, d.position, d.scale, env.time); break;
        }
    }

    // Level 1 friend: pinned under the crystal. Once freed it warms up, hops for joy twice,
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
                pos.y -= fabs(sin(t * 3.14159f / (FRIEND_HOP_TIME * 0.5f))) * 26.0f;   // two hops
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
                Vector2f p = { env.friendPos.x + cos(ang) * d, env.friendPos.y - 30.0f + sin(ang) * d * 0.7f };
                CircleShape spark(5.0f * (1.2f - t) + 1.0f);
                spark.setOrigin({ spark.getRadius(), spark.getRadius() });
                spark.setPosition(p);
                spark.setFillColor(Color(255, 210, 110, (uint8_t)(255 * (1.0f - t / 1.2f))));
                window.draw(spark, BlendAdd);
            }
        }
        DrawFriend(window, pos, 1.0f, a, !env.friendFreed, env.time);
    }

    // Gates first (they slide down behind the ground)
    for (const Gate& g : env.gates)
        if (g.openAmount < 1.0f) DrawGate(window, g);

    // Static blocks
    for (const SolidBlock& b : env.solidBlocks)
    {
        if (b.position.x > camRight || b.position.x + b.size.x < camLeft) continue;   // off screen
        switch (b.type)
        {
        case BlockType::SnowGround:  DrawSnowGround(window, b, textures); break;
        case BlockType::IcePlatform: DrawIcePlatform(window, b.position, b.size, false, env.time); break;
        case BlockType::CaveWall:    DrawCaveWall(window, b); break;
        case BlockType::HeavyRock:   DrawHeavyRock(window, b); break;
        }
    }

    for (const MovingPlatform& p : env.movingPlatforms)
        DrawIcePlatform(window, p.position, p.size, true, env.time);

    for (const Hazard& h : env.hazards)
    {
        if (h.position.x > camRight || h.position.x + h.size.x < camLeft) continue;
        if (h.isFalling) DrawFallingCrystal(window, h, env.time);
        else DrawSpikes(window, h);
    }

    for (const Button& btn : env.buttons)        DrawButton(window, btn);
    for (const PushableObject& obj : env.pushables) DrawPushable(window, obj);
    for (const Checkpoint& c : env.checkpoints)  DrawCheckpoint(window, c, env.time);
    for (const ShipPart& p : env.parts)          DrawShipPart(window, p, env.time);

    // Level 3 ending: fire wall + the friend who made it
    if (env.fireWallOn)
    {
        DrawFireWall(window, env.fireWallX, 460.0f, env.time);
        DrawFriend(window, { env.fireWallX + 50.0f, 460.0f }, 1.1f);
    }

    for (const ChaseWall& c : env.chasers)
        if (c.active) DrawChaseWall(window, c, env, env.time);

    // Foreground snow (screen space again)
    window.setView(screenView);
    DrawSnowfall(window, env, camLeft);
    window.setView(camera);

    // Debug hitboxes (press H)
    if (showHitboxes)
    {
        Color hit(0, 255, 120, 70), danger(255, 0, 0, 90);
        for (const SolidBlock& b : env.solidBlocks) DrawBox(window, b.position, b.size, hit, 1.0f, Color::Green);
        for (const MovingPlatform& p : env.movingPlatforms) DrawBox(window, p.position, p.size, hit, 1.0f, Color::Green);
        for (const PushableObject& o : env.pushables) DrawBox(window, o.position, o.size, hit, 1.0f, Color::Cyan);
        for (const Gate& g : env.gates) if (!g.isOpen) DrawBox(window, g.position, g.size, hit, 1.0f, Color::Green);
        for (const Hazard& h : env.hazards) DrawBox(window, h.position, h.size, danger, 1.0f, Color::Red);
        for (const ChaseWall& c : env.chasers) if (c.active) DrawBox(window, c.getBounds().position, c.getBounds().size, danger);
        DrawBox(window, env.exitZone.position, env.exitZone.size, Color(255, 230, 0, 80), 1.0f, Color::Yellow);
    }
}

// Screen-space extras: the three part slots and the level banner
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
