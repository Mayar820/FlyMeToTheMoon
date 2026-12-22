#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <string>

using namespace std;
using namespace sf;

// ============================================================
//  FLY ME TO THE MOON - ENVIRONMENT
//  All three levels are built side by side in ONE long world:
//    Level 1 (Crash Site & Crystal Cave)  x =     0 .. 5400
//    Level 2 (The Giant Mountains)        x =  5400 .. 8500
//    Level 3 (The Chase)                  x =  8500 .. 13300
//  The camera just keeps scrolling right, so when one level ends
//  the next one is already there. No loading screen, no jump.
// ============================================================

// ---------- Art files (change the names here when the artists send new art) ----------
// All environment art lives in assets/environment/ (paths are relative to the .vcxproj folder).
// If a file is missing the game still runs and draws simple coloured shapes instead.
const string ENV_ART = "assets/environment/";
const string SKY_FILE = ENV_ART + "bg_sky.png";           // the final background in 3 layers: sky and clouds,
const string FAR_PEAKS_FILE = ENV_ART + "bg_far.png";     // the dark peaks far away (each picture + its mirror: no seam)
const string MOON_FILE = ENV_ART + "moon.png";            // the moon (home): only on the title screen now
const string PART_FILES[3] = { ENV_ART + "part_crystal.png", ENV_ART + "part_gear.png", ENV_ART + "part_fin.png" };   // ship parts (also the HUD icons)
const string CLOUD_FILE = ENV_ART + "cloud1.png";         // clouds with a transparent background
const string CLOUD2_FILE = ENV_ART + "cloud2.png";
const string MOUNTAINS_FILE = ENV_ART + "bg_near.png";    // and the big snowy mountains
const string GROUND_FILE = ENV_ART + "ground_strip.png";  // painted snow + ice ground (outside)
const string CAVE_FLOOR_FILE = ENV_ART + "ground_strip.png";// painted snow + dark ice ground (inside the cave)
const string LAMP_OFF_FILE = ENV_ART + "lamp_off.png";    // checkpoint lantern
const string LAMP_ON_FILE = ENV_ART + "lamp_on.png";
const string ROCK_BIG_FILE = ENV_ART + "rock_big.png";    // rocks you climb
const string ROCK_SMALL_FILE = ENV_ART + "rock_small.png";// rocks you push
const string ICICLE1_FILE = ENV_ART + "icicle1.png";      // falling ceiling crystals
const string ICICLE2_FILE = ENV_ART + "icicle2.png";
const string CAVE_ICICLES_FILE = ENV_ART + "cave_icicles.png"; // where the falling crystals hang from
const string SPIKES_FILE = ENV_ART + "spikes.png";        // ice spikes (pit crystals)
const string PLATFORM_FILES[3] = { ENV_ART + "ice_platform_s.png", ENV_ART + "ice_platform_m.png", ENV_ART + "ice_platform_l.png" };   // floating ice, 3 widths
const string BRIDGE_FILE = ENV_ART + "ice_bridge.png";
const string ICE_WALL_FILE = ENV_ART + "ice_wall.png";
const string ICE_CHUNK_FILE = ENV_ART + "ice_chunk.png";  // the ice you pull (off the friend, out of the recess)
const string ICE_SHARD_FILE = ENV_ART + "ice_shard.png";  // the ice the beast breathes out
const string FLAME_FILE = ENV_ART + "flame.png";          // the friend's fire
const string CRATE_FILE = ENV_ART + "crate.png";
const string SIGNPOST_FILE = ENV_ART + "signpost.png";
const string CRYSTALS_FILE = ENV_ART + "crystals.png";
const string GLOW_FILE = ENV_ART + "glow.png";            // a soft round light
const string BUTTON_STAR_FILE = ENV_ART + "button_star.png";  // ice-star button, in 3 layers so it can move:
const string BUTTON_DUST_FILE = ENV_ART + "button_dust.png";  // the crystals, the ring of sparkles
const string BUTTON_ORB_FILE = ENV_ART + "button_orb.png";    // and the ball in the middle
const string TREE_TALL_FILE = ENV_ART + "tree_tall.png";
const string TREE_BRANCHY_FILE = ENV_ART + "tree_branchy.png";
const string IGLOO_FILE = ENV_ART + "igloo.png";
const string CAVE_BACK_FILE = ENV_ART + "cave_back.png";      // cave parallax: far wall
const string CAVE_PILLARS_FILE = ENV_ART + "cave_pillars.png";// cave parallax: rock pillars in the middle
const string CAVE_CEILING_FILE = ENV_ART + "cave_ceiling.png";// stalactites under the cave ceiling
const string CAVE_ROCK_FILE = ENV_ART + "cave_rock.png";      // purple cave rock (fills ceiling blocks)
const string CAVE_MOUNDS_FILE = ENV_ART + "cave_mounds.png";  // rocks close to the player
const string CAVE_EXIT_FILE = ENV_ART + "cave_exit.png";      // the arch where the cave opens to the snow
const string SNOW_MOUNTAIN_FILE = ENV_ART + "snow_mountain.png"; // what the cave looks like from outside
const string SHIP_CRASHED_FILE = ENV_ART + "ship_crashed.png";
const string SHIP_REPAIRED_FILE = ENV_ART + "ship_repaired.png";
// Creatures are cut in two pictures (body + wing) with the same size and position, so the wing can flap.
const string FRIEND_FILE = ENV_ART + "friend";            // friend_body.png, friend_wing.png
const string FRIEND_SICK_FILE = ENV_ART + "friend_sick";  // the friend while the ice pins it
const string BEAST_FILE = ENV_ART + "beast";

// ---------- Sizes that set how tiny the prince is ----------
// "Tiny World, Giant Problems": the prince is small next to everything else.
// His hitbox (the jump height stays about 100 px, so the levels still work).
constexpr float PRINCE_W = 28.0f;
constexpr float PRINCE_H = 40.0f;   // (the lowest tunnel is 52 high)
constexpr float PRINCE_DRAW_HEIGHT = 46.0f;   // how tall his sprite is drawn
const float TREE_SCALE = 1.35f;           // all trees (about 9 to 13 times the prince's height)
const float FRIEND_SCALE = 3.1f;          // the friend in Level 1 (more than 3 times the prince's height)

// Window / world sizes
const float SCREEN_W = 800.0f;
const float SCREEN_H = 600.0f;

const float LEVEL1_START = 0.0f;
const float LEVEL2_START = 5400.0f;
const float LEVEL3_START = 8500.0f;
const float WORLD_END = 13300.0f;

// The frozen-world palette from the moodboard
const Color PAL_NIGHT = Color(0x20, 0x25, 0x35); // #202535 darkest (cave air)
const Color PAL_DEEP = Color(0x43, 0x59, 0x7D); // #43597D cave rock
const Color PAL_ICE = Color(0x45, 0x89, 0xC0); // #4589C0 ice body
const Color PAL_MAUVE = Color(0x9D, 0x8B, 0x95); // #9D8B95 rocks / wood
const Color PAL_SKYICE = Color(0x81, 0xB6, 0xD9); // #81B6D9 light ice
const Color PAL_FROST = Color(0xC5, 0xD1, 0xDB); // #C5D1DB frost
const Color PAL_SNOW = Color(0xF6, 0xF8, 0xF8); // #F6F8F8 snow

// Size of the friend when it comes back in Level 3 and carries the prince (ride size).
// Change this one number when the artists' friend sprite arrives.
const float FRIEND_RIDE_SCALE = 2.7f;

// 1. Kinds of static blocks
enum class BlockType
{
    SnowGround,     // Main snow/ice floor (uses the artist's ground texture)
    IcePlatform,    // Floating static ice platforms
    CaveWall,       // Cave ceiling, low ceilings, overhangs
    HeavyRock       // Rock you can stand on / climb but never push
};

// One picture + whether it loaded
struct ArtImage
{
    Texture texture;
    bool loaded = false;
};

// A creature: the body, and the wing that turns around the shoulder behind it
struct CreatureArt
{
    ArtImage body, wing;
    bool loaded() const { return body.loaded && wing.loaded; }
};

// Texture container for the environment art
struct EnvironmentTextures
{
    ArtImage sky, moon, cloud, cloud2, mountains;
    ArtImage parts[3];   // crystal capsule, gear (nut), fin (compass)
    ArtImage ground, caveFloor;
    ArtImage lampOff, lampOn, rockBig, rockSmall;
    ArtImage icicle1, icicle2, caveIcicles, spikes;
    ArtImage platforms[3], bridge, iceWall, iceChunk, iceShard, flame, crate, signpost, crystals, glow;
    ArtImage buttonStar, buttonDust, buttonOrb;
    ArtImage treeTall, treeBranchy, igloo;
    ArtImage caveBack, cavePillars, caveMounds, farPeaks, caveCeiling, caveRock, caveExit, snowMountain;
    ArtImage shipCrashed, shipRepaired;
    CreatureArt friendArt, friendSick, beast;

    Font font;              // only for the "LEVEL 2" banner (optional)
    bool hasFont = false;
};

// 2. A static block (hitbox + look)
struct SolidBlock
{
    Vector2f position;
    Vector2f size;
    BlockType type;
    Color color;

    FloatRect getBounds() const { return FloatRect(position, size); }
};

// 3. A moving platform - slides smoothly between startPos and endPos
struct MovingPlatform
{
    Vector2f position;
    Vector2f size;
    Color color;
    Vector2f startPos;
    Vector2f endPos;
    float speed = 100.0f;
    float progress = 0.0f;   // 0.0 = at startPos, 1.0 = at endPos
    int direction = 1;       // 1 = going to endPos, -1 = coming back
    Vector2f lastDelta = { 0.0f, 0.0f }; // how far it moved this step (to carry the player)

    FloatRect getBounds() const { return FloatRect(position, size); }
};

// 4. Hazards: ice spikes (static) and ceiling crystals that fall on a rhythm
struct Hazard
{
    Vector2f position;
    Vector2f size;
    bool isFalling = false;  // true = ceiling crystal
    float startY = 0.0f;     // where the crystal hangs
    float maxY = 0.0f;       // where it shatters (the floor)
    float speed = 0.0f;      // current falling speed
    float timer = 0.0f;      // time left before the next drop
    float waitTime = 1.6f;   // how long it hangs between drops (the "rhythm")
    float shakeTime = 0.5f;  // it shakes this long before dropping (the warning)

    FloatRect getBounds() const { return FloatRect(position, size); }
};

// 5. Push / pull objects (rock, crystal, crates)
enum class PushStyle { Rock, Crate, Crystal };

struct PushableObject
{
    Vector2f position;
    Vector2f size;
    PushStyle style = PushStyle::Crate;
    bool canPull = false;    // false = push only (rock), true = can also be pulled
    Vector2f startPos;       // put back here when the player respawns behind it
    float velocityY = 0.0f;  // pushables fall (e.g. the rock drops into the dip)

    FloatRect getBounds() const { return FloatRect(position, size); }
};

// 6. Buttons & gates
struct Button
{
    Vector2f position;
    Vector2f size;
    int targetId = 0;        // opens every Gate with the same id
    bool isPressed = false;  // stays pressed once stepped on
    float pressTime = 0.0f;  // seconds since it was pressed (animation only)

    FloatRect getBounds() const { return FloatRect(position, size); }
};

// Pillar = tall door that sinks into the ground. Bridge = ice bridge that grows across a pit (solid once open).
// IceWall = a wall of ice that the friend's fire melts.
enum class GateStyle { Pillar, Bridge, IceWall };

struct Gate
{
    Vector2f position;
    Vector2f size;
    GateStyle style = GateStyle::Pillar;
    int id = 0;
    bool isOpen = false;
    float openAmount = 0.0f; // 0 = closed, 1 = fully slid into the ground (animation only)

    FloatRect getBounds() const { return FloatRect(position, size); }
    bool isSolid() const { return (style == GateStyle::Bridge) ? openAmount >= 1.0f : !isOpen; }
};

// 7. Lantern checkpoints: touching one makes it your respawn point
struct Checkpoint
{
    Vector2f position;       // bottom-centre of the lantern post
    bool isLit = false;

    // tall: passing over it with a jump lights it too
    FloatRect getBounds() const { return FloatRect({ position.x - 30.0f, position.y - 260.0f }, { 60.0f, 265.0f }); }
};

// 8. The three ship parts
enum class PartType { Crystal, Gear, Fin };

struct ShipPart
{
    Vector2f position;       // centre
    PartType type;
    bool collected = false;

    FloatRect getBounds() const { return FloatRect({ position.x - 22.0f, position.y - 22.0f }, { 44.0f, 44.0f }); }
};

// 8b. Interactables ported from the animation branch (press F nearby)
struct Lever
{
    Vector2f position;
    Vector2f size;
    int targetId = 0;        // toggles the Gate with this id
    bool isOn = false;

    FloatRect getBounds() const { return FloatRect(position, size); }
};

struct DialogueTrigger
{
    FloatRect zone;          // stand inside and press F
    vector<string> lines;
};

// 9. Something big that moves right at a fixed speed (no AI: x += speed * dt)
//    Level 1: the slow scripted ice wave.  Level 3: placeholder for the ice beast.
struct ChaseWall
{
    float x = 0.0f;          // right edge (the deadly front)
    float startX = 0.0f;     // where it starts when triggered
    float triggerX = 0.0f;   // starts moving when the player passes this x
    float stopX = 0.0f;      // never goes past this x
    float speed = 120.0f;
    float width = 260.0f;
    float top = 0.0f;
    float bottom = 600.0f;
    bool active = false;
    bool isBeast = false;    // only changes how it is drawn

    FloatRect getBounds() const { return FloatRect({ x - width, top }, { width, bottom - top }); }
};

// 10. Pure decoration (no collision)
enum class DecorType { Pine, CrashedShip, RepairedShip, Signpost, Friend, CrystalCluster, TreeTall, TreeBranchy, Igloo };

struct Decor
{
    Vector2f position;       // bottom-centre
    DecorType type;
    float scale = 1.0f;
    bool flip = false;       // mirrored (trees)
};

// 11. Everything in the world
struct LevelEnvironment
{
    int levelNumber = 1;           // which level the player is in right now
    bool gameCompleted = false;
    float time = 0.0f;             // seconds since start (animations)
    float bannerTimer = 0.0f;      // > 0 while the "LEVEL X" banner shows
    Color skyColor = Color(165, 215, 250);

    Vector2f spawnPoint = { 300.0f, 450.0f };
    FloatRect exitZone;            // (unused now: the game ends with the friend's ride, see Outro.h)

    // Cave interior (dark background, no sky) - Level 1 zones B & C
    float caveStartX = 0.0f;
    // Level 1: the igloo is the cave entrance. It is drawn in FRONT of the prince (he walks in through
    // its door) and turns see-through while he is inside it.
    bool hasIgloo = false;
    Vector2f iglooFeet;          // bottom-left corner of the igloo (its door is on the left)
    float iglooHeight = 230.0f;
    Vector2f iglooExit;          // where he comes out inside the cave (feet)
    int doorStage = 0;           // 0 = nothing, 1 = fading to black (walking in), 2 = fading back in (inside)
    float doorFade = 0.0f;       // 0 = clear .. 1 = dark (the dark closes in around the prince, then opens again)
    float caveEndX = 0.0f;
    bool caveHidden = false;     // seen from outside: a snowy mountain covers the cave

    // Level 1 friend: freed when the ice is pulled off it (to the left)
    int friendCrystalIndex = -1;   // index into pushables (the ice on its wing)
    float friendCrystalStartX = 0.0f;
    Vector2f friendPos;
    bool friendFreed = false;
    float friendRunTimer = 0.0f;

    // Level 3 ending: the big button calls the friend, its fire wall stops the beast
    bool fireWallOn = false;
    float fireWallX = 0.0f;
    int fireButtonId = 2;
    bool outroDrawsFriend = false;  // true while the ending cutscene (src/Gameplay/Outro.h) moves the friend itself

    vector<SolidBlock> solidBlocks;
    vector<MovingPlatform> movingPlatforms;
    vector<Hazard> hazards;
    vector<PushableObject> pushables;
    vector<Button> buttons;
    vector<Gate> gates;
    vector<Checkpoint> checkpoints;
    vector<ShipPart> parts;
    vector<Lever> levers;
    vector<DialogueTrigger> dialogues;
    vector<ChaseWall> chasers;
    vector<Decor> decor;
    vector<FloatRect> pits;        // small holes in the ground, drawn with the pit tile
};

// ---------- Functions implemented in Environment.cpp ----------

// Setup
bool LoadEnvironmentTextures(EnvironmentTextures& textures);
void LoadLevel(LevelEnvironment& env, int levelNumber);   // builds the whole world, starts you at that level

// Every fixed step
void UpdateEnvironment(LevelEnvironment& env, float dt);
void UpdateEnvironmentForPlayer(LevelEnvironment& env, const FloatRect& playerBounds); // checkpoints, parts, level changes, triggers
bool IsInCave(const LevelEnvironment& env, const FloatRect& playerBounds); // for the audio wind fade (level 1 cave)

// Helpers for the player code
bool TouchesDeadlyEnvironment(const LevelEnvironment& env, const FloatRect& playerBounds); // spikes, crystals, ice wave, beast
void OnPlayerRespawn(LevelEnvironment& env);              // call right after moving the player back to env.spawnPoint
float MovePushable(LevelEnvironment& env, int index, float dx); // returns how far it really moved
bool IsAtLevelExit(const LevelEnvironment& env, const FloatRect& playerBounds);
string GetLevelName(int levelNumber);
int GetLevelAt(float worldX);

// Drawing
void DrawEnvironment(RenderTarget& window, const View& camera, const LevelEnvironment& env,
    const EnvironmentTextures& textures);
// The igloo door: call every step. Returns true on the one step the prince must be moved to "teleportTo"
// (the screen is black then). While doorStage != 0 the player should not be steered.
bool UpdateIglooDoor(LevelEnvironment& env, const FloatRect& playerBounds, float dt, Vector2f& teleportTo);
float GetIglooCameraMinLeft(const LevelEnvironment& env, float playerX);   // inside the cave: hide the outside
void DrawEnvironmentForeground(RenderTarget& window, const View& camera, const LevelEnvironment& env,
    const EnvironmentTextures& textures, FloatRect playerBounds);   // things in front of the prince (the igloo)
void DrawEnvironmentOverlay(RenderTarget& window, const LevelEnvironment& env, const EnvironmentTextures& textures); // banner + parts (screen space)
// The (warm) friend, for the menu and the ending. flapSpeed: 1 = resting, 3 = flying. flip = looks left.
void DrawFriendSprite(RenderTarget& window, Vector2f feet, float scale, float time, float flapSpeed = 1.0f, bool flip = false, uint8_t alpha = 255);
void DrawShipSprite(RenderTarget& window, Vector2f base, bool crashed, float time);    // the ship, for the opening cutscene
