#pragma once
#include <SFML/Graphics.hpp>
#include <vector>

using namespace std;
using namespace sf;

// 1. Kinds of static blocks across all 3 levels
enum class BlockType
{
    SnowGround,     // Main snow/ice floor (uses your artist's ground texture later)
    IcePlatform,    // Floating static ice platforms (L1 Zone B, L2, L3)
    CaveWall,       // Dark cave walls & low ceilings (L1 Zone B/C, L3 Zone B)
    HeavyRock       // Climbable rock (L1 Zone B)
};

// Texture container for the 3-layer environment art
struct EnvironmentTextures
{
    Texture sky;
    Texture mountains;
    Texture snowGround;
    bool loaded = false;
};
// 2. A static block (hitbox + visual info)
struct SolidBlock
{
    Vector2f position;
    Vector2f size;
    BlockType type;
    Color color;

    FloatRect getBounds() const { return FloatRect(position, size); }
};

// 3. A moving platform (L2 & L3) - moves smoothly from startPos to endPos
struct MovingPlatform
{
    Vector2f position;
    Vector2f size;
    Color color;
    Vector2f startPos;
    Vector2f endPos;
    float speed = 100.0f;
    float progress = 0.0f;   // 0.0 = at startPos, 1.0 = at endPos
    int direction = 1;       // 1 = going to endPos, -1 = returning to startPos
    Vector2f lastDelta = { 0.0f, 0.0f };

    FloatRect getBounds() const { return FloatRect(position, size); }
};

// 4. Hazards: valley spikes (L1, L2, L3) and falling crystals (L1 Zone B)
struct Hazard
{
    Vector2f position;
    Vector2f size;
    bool isFalling = false;  // true = ceiling crystal that drops on a rhythm
    float startY = 0.0f;
    float maxY = 0.0f;
    float speed = 250.0f;
    float timer = 0.0f;      // delay before dropping again

    FloatRect getBounds() const { return FloatRect(position, size); }
};

// 5. Push/Pull objects (rocks & crates in L1 & L3)
struct PushableObject
{
    Vector2f position;
    Vector2f size;
    Color color;
    bool canPull = false;    // false = push only (L1 Zone B rock), true = pullable (crate/crystal)

    FloatRect getBounds() const { return FloatRect(position, size); }
};

// 6. Buttons & Gates (L3 Zone B & Zone D)
struct Button
{
    Vector2f position;
    Vector2f size;
    int targetId = 0;        // matches the Gate (or event) it triggers
    bool isPressed = false;

    FloatRect getBounds() const { return FloatRect(position, size); }
};

struct Gate
{
    Vector2f position;
    Vector2f size;
    int id = 0;
    bool isOpen = false;

    FloatRect getBounds() const { return FloatRect(position, size); }
};

// 7. Holds everything for whichever level is currently loaded
struct LevelEnvironment
{
    int levelNumber = 1;
    bool gameCompleted = false;
    Color skyColor = Color(150, 210, 250);

    Vector2f spawnPoint = { 100.0f, 450.0f };
    FloatRect exitZone = FloatRect({ 3400.0f, 300.0f }, { 60.0f, 110.0f });
    vector<FloatRect> caveZones;
    vector<SolidBlock> solidBlocks;
    vector<MovingPlatform> movingPlatforms;
    vector<Hazard> hazards;
    vector<PushableObject> pushables;
    vector<Button> buttons;
    vector<Gate> gates;
};

// Functions implemented in Environment.cpp
bool LoadEnvironmentTextures(EnvironmentTextures& textures);
void LoadLevel(LevelEnvironment& env, int levelNumber);
bool AdvanceToNextLevel(LevelEnvironment& env);
bool IsAtLevelExit(const LevelEnvironment& env, const FloatRect& playerBounds);
bool IsInCave(const LevelEnvironment& env, const FloatRect& playerBounds);
void UpdateEnvironment(LevelEnvironment& env, float dt);
void DrawEnvironment(RenderWindow& window, const View& camera, const LevelEnvironment& env,
                     const EnvironmentTextures& textures, bool showHitboxes = false);
