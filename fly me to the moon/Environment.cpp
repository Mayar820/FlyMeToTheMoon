#include "Environment.h"
#include <algorithm>
#include <cmath>
#include <iostream>

// Helper to wipe the old level before loading a new one
static void ClearEnvironment(LevelEnvironment& env)
{
    env.caveZones.clear();
    env.solidBlocks.clear();
    env.movingPlatforms.clear();
    env.hazards.clear();
    env.pushables.clear();
    env.buttons.clear();
    env.gates.clear();
}

// ============================================================
// LEVEL 1: Crash Site & Crystal Cave (x = 0 to 3600)
// ============================================================
static void BuildLevel1(LevelEnvironment& env)
{
    env.skyColor = Color(165, 215, 250);
    env.spawnPoint = { 120.0f, 455.0f };
    env.exitZone = FloatRect({ 3450.0f, 310.0f }, { 60.0f, 100.0f }); // Lantern exit
    env.caveZones.push_back(FloatRect({ 1200.0f, 0.0f }, { 2050.0f, 600.0f })); // Crystal Cave interior

    // --- ZONE A: Crash + Chase (x = 0 to 1200) ---
    env.solidBlocks.push_back({ { 0.0f, 500.0f }, { 650.0f, 100.0f }, BlockType::SnowGround, Color(70, 130, 180) });
    env.solidBlocks.push_back({ { 320.0f, 455.0f }, { 55.0f, 45.0f }, BlockType::HeavyRock, Color(110, 125, 145) }); // (1) Jump rock
    env.solidBlocks.push_back({ { 650.0f, 565.0f }, { 130.0f, 35.0f }, BlockType::SnowGround, Color(50, 90, 130) });  // (2) Pit floor
    env.hazards.push_back({ { 655.0f, 540.0f }, { 120.0f, 25.0f }, false });                                         // (2) Pit spikes
    env.solidBlocks.push_back({ { 780.0f, 500.0f }, { 420.0f, 100.0f }, BlockType::SnowGround, Color(70, 130, 180) });

    // --- ZONE B: Crystal Cave (x = 1200 to 2500) ---
    env.solidBlocks.push_back({ { 1200.0f, 0.0f }, { 1300.0f, 120.0f }, BlockType::CaveWall, Color(30, 45, 75) });   // Cave ceiling
    env.solidBlocks.push_back({ { 1200.0f, 500.0f }, { 550.0f, 100.0f }, BlockType::SnowGround, Color(60, 105, 155) });
    env.hazards.push_back({ { 1420.0f, 120.0f }, { 35.0f, 55.0f }, true, 120.0f, 445.0f, 280.0f, 0.0f });            // (3) Falling crystal 1
    env.pushables.push_back({ { 1500.0f, 450.0f }, { 50.0f, 50.0f }, Color(160, 175, 195), false });                 // (4) Pushable rock
    env.solidBlocks.push_back({ { 1750.0f, 555.0f }, { 90.0f, 45.0f }, BlockType::SnowGround, Color(50, 90, 130) });   // (4) Dip floor
    env.hazards.push_back({ { 1755.0f, 530.0f }, { 80.0f, 25.0f }, false });                                         // (4) Dip hazard
    env.solidBlocks.push_back({ { 1840.0f, 500.0f }, { 660.0f, 100.0f }, BlockType::SnowGround, Color(60, 105, 155) });
    env.solidBlocks.push_back({ { 1860.0f, 120.0f }, { 220.0f, 300.0f }, BlockType::CaveWall, Color(30, 45, 75) });  // (5) Low ceiling
    env.hazards.push_back({ { 2120.0f, 120.0f }, { 35.0f, 55.0f }, true, 120.0f, 445.0f, 280.0f, 0.7f });            // (3) Falling crystal 2
    env.solidBlocks.push_back({ { 2090.0f, 430.0f }, { 70.0f, 70.0f }, BlockType::HeavyRock, Color(110, 125, 145) });// (6) Heavy rock
    env.solidBlocks.push_back({ { 2220.0f, 340.0f }, { 220.0f, 25.0f }, BlockType::IcePlatform, Color(140, 220, 250) }); // (7) Part 1 shelf

    // --- ZONE C: Free the Friend + Exit (x = 2500 to 3600) ---
    env.solidBlocks.push_back({ { 2500.0f, 0.0f }, { 750.0f, 120.0f }, BlockType::CaveWall, Color(30, 45, 75) });    // Ceiling ends at cave mouth
    env.solidBlocks.push_back({ { 2500.0f, 500.0f }, { 700.0f, 100.0f }, BlockType::SnowGround, Color(60, 105, 155) });
    env.pushables.push_back({ { 2700.0f, 440.0f }, { 45.0f, 60.0f }, Color(130, 220, 255), true });                  // (8) Friend's crystal (PULL)
    env.pushables.push_back({ { 3080.0f, 450.0f }, { 50.0f, 50.0f }, Color(170, 115, 65), true });                   // (10) Crate (PULL)
    env.solidBlocks.push_back({ { 3200.0f, 410.0f }, { 400.0f, 190.0f }, BlockType::SnowGround, Color(70, 130, 180) }); // (11) Exit cliff
}

// ============================================================
// LEVEL 2: The Giant Mountains (x = 0 to 2600)
// ============================================================
static void BuildLevel2(LevelEnvironment& env)
{
    env.skyColor = Color(155, 210, 250);
    env.spawnPoint = { 120.0f, 405.0f };
    env.exitZone = FloatRect({ 2420.0f, 270.0f }, { 60.0f, 100.0f }); // Part 2 gear on far cliff

    // (1) Left starting cliff
    env.solidBlocks.push_back({ { 0.0f, 450.0f }, { 450.0f, 150.0f }, BlockType::SnowGround, Color(70, 130, 180) });

    // Valley floor + continuous spikes
    env.solidBlocks.push_back({ { 450.0f, 575.0f }, { 1600.0f, 25.0f }, BlockType::SnowGround, Color(50, 90, 130) });
    env.hazards.push_back({ { 450.0f, 550.0f }, { 1600.0f, 25.0f }, false });

    // (2) Easy static platform
    env.solidBlocks.push_back({ { 550.0f, 420.0f }, { 130.0f, 22.0f }, BlockType::IcePlatform, Color(140, 220, 250) });

    // (3) Moving L-R platform
    env.movingPlatforms.push_back({ { 740.0f, 380.0f }, { 120.0f, 22.0f }, Color(120, 210, 255), { 740.0f, 380.0f }, { 980.0f, 380.0f }, 110.0f });

    // (4) Tiny precise static platform
    env.solidBlocks.push_back({ { 1170.0f, 330.0f }, { 55.0f, 20.0f }, BlockType::IcePlatform, Color(140, 220, 250) });

    // (5) Wide Moving L-R platform (reachable at far left)
    env.movingPlatforms.push_back({ { 1300.0f, 280.0f }, { 130.0f, 22.0f }, Color(120, 210, 255), { 1300.0f, 280.0f }, { 1680.0f, 280.0f }, 140.0f });

    // (6) Moving Up-Down platform
    env.movingPlatforms.push_back({ { 1840.0f, 260.0f }, { 80.0f, 22.0f }, Color(120, 210, 255), { 1840.0f, 260.0f }, { 1840.0f, 440.0f }, 90.0f });

    // (7) Far right cliff
    env.solidBlocks.push_back({ { 2050.0f, 370.0f }, { 550.0f, 230.0f }, BlockType::SnowGround, Color(70, 130, 180) });
}

// ============================================================
// LEVEL 3: The Chase (x = 0 to 3500)
// ============================================================
static void BuildLevel3(LevelEnvironment& env)
{
    env.skyColor = Color(135, 185, 225);
    env.spawnPoint = { 120.0f, 415.0f };
    env.exitZone = FloatRect({ 3350.0f, 400.0f }, { 70.0f, 100.0f }); // Repaired ship / Part 3 fin

    // --- ZONE A: Moving platforms over spikes (x = 0 to 1100) ---
    env.solidBlocks.push_back({ { 0.0f, 460.0f }, { 250.0f, 140.0f }, BlockType::SnowGround, Color(70, 130, 180) });
    env.solidBlocks.push_back({ { 250.0f, 575.0f }, { 850.0f, 25.0f }, BlockType::SnowGround, Color(50, 90, 130) });
    env.hazards.push_back({ { 250.0f, 550.0f }, { 850.0f, 25.0f }, false });

    env.movingPlatforms.push_back({ { 300.0f, 440.0f }, { 110.0f, 22.0f }, Color(120, 210, 255), { 300.0f, 440.0f }, { 490.0f, 440.0f }, 110.0f });
    env.movingPlatforms.push_back({ { 570.0f, 320.0f }, { 90.0f, 22.0f }, Color(120, 210, 255), { 570.0f, 320.0f }, { 570.0f, 470.0f }, 95.0f });
    env.movingPlatforms.push_back({ { 720.0f, 400.0f }, { 110.0f, 22.0f }, Color(120, 210, 255), { 720.0f, 400.0f }, { 960.0f, 400.0f }, 125.0f });

    // --- ZONE B: Button Gate + PULL step (x = 1100 to 2000) ---
    env.solidBlocks.push_back({ { 1100.0f, 500.0f }, { 650.0f, 100.0f }, BlockType::SnowGround, Color(70, 130, 180) });
    env.buttons.push_back({ { 1220.0f, 485.0f }, { 50.0f, 15.0f }, 1 });                                              // (2) Button opens Gate 1
    env.gates.push_back({ { 1420.0f, 350.0f }, { 30.0f, 150.0f }, 1 });                                                // (2) Gate 1
    env.solidBlocks.push_back({ { 1520.0f, 340.0f }, { 230.0f, 80.0f }, BlockType::CaveWall, Color(30, 45, 75) });     // (3) Low overhang
    env.pushables.push_back({ { 1670.0f, 450.0f }, { 50.0f, 50.0f }, Color(170, 115, 65), true });                     // (3) Pull crate
    env.solidBlocks.push_back({ { 1750.0f, 400.0f }, { 250.0f, 200.0f }, BlockType::SnowGround, Color(70, 130, 180) });// Tall step wall

    // --- ZONE C: Last jumps (x = 2000 to 2600) ---
    env.solidBlocks.push_back({ { 2000.0f, 575.0f }, { 600.0f, 25.0f }, BlockType::SnowGround, Color(50, 90, 130) });
    env.hazards.push_back({ { 2000.0f, 550.0f }, { 600.0f, 25.0f }, false });
    env.solidBlocks.push_back({ { 2100.0f, 410.0f }, { 70.0f, 20.0f }, BlockType::IcePlatform, Color(140, 220, 250) });
    env.solidBlocks.push_back({ { 2270.0f, 340.0f }, { 70.0f, 20.0f }, BlockType::IcePlatform, Color(140, 220, 250) });
    env.solidBlocks.push_back({ { 2430.0f, 400.0f }, { 70.0f, 20.0f }, BlockType::IcePlatform, Color(140, 220, 250) });

    // --- ZONE D: Trapped / Friend returns (x = 2600 to 3500) ---
    env.solidBlocks.push_back({ { 2600.0f, 500.0f }, { 900.0f, 100.0f }, BlockType::SnowGround, Color(70, 130, 180) });
    env.buttons.push_back({ { 2850.0f, 485.0f }, { 70.0f, 15.0f }, 2 });                                               // (5) Big button calls friend
}

// ============================================================
// LEVEL MANAGEMENT & CONTINUOUS PROGRESSION
// ============================================================
void LoadLevel(LevelEnvironment& env, int levelNumber)
{
    ClearEnvironment(env);
    env.levelNumber = levelNumber;
    env.gameCompleted = false;

    if (levelNumber == 1)
        BuildLevel1(env);
    else if (levelNumber == 2)
        BuildLevel2(env);
    else if (levelNumber == 3)
        BuildLevel3(env);
}

bool AdvanceToNextLevel(LevelEnvironment& env)
{
    if (env.levelNumber < 3)
    {
        LoadLevel(env, env.levelNumber + 1);
        return true;
    }

    env.gameCompleted = true;
    return false;
}

bool IsAtLevelExit(const LevelEnvironment& env, const FloatRect& playerBounds)
{
    return env.exitZone.findIntersection(playerBounds).has_value();
}

bool IsInCave(const LevelEnvironment& env, const FloatRect& playerBounds)
{
    for (const FloatRect& zone : env.caveZones)
    {
        if (zone.findIntersection(playerBounds).has_value())
            return true;
    }
    return false;
}

// ============================================================
// UPDATE & DRAW
// ============================================================
void UpdateEnvironment(LevelEnvironment& env, float dt)
{
    // 1. Move every MovingPlatform between startPos and endPos
    for (MovingPlatform& p : env.movingPlatforms)
    {
        Vector2f diff = p.endPos - p.startPos;
        float dist = sqrt(diff.x * diff.x + diff.y * diff.y);

        if (dist > 0.001f)
        {
            p.progress += (p.speed / dist) * (float)p.direction * dt;

            if (p.progress >= 1.0f)
            {
                p.progress = 1.0f;
                p.direction = -1;
            }
            else if (p.progress <= 0.0f)
            {
                p.progress = 0.0f;
                p.direction = 1;
            }

            Vector2f oldPos = p.position;
            p.position = p.startPos + diff * p.progress;
            p.lastDelta = p.position - oldPos;
        }
    }

    // 2. Update falling ceiling crystals (L1 Zone B)
    for (Hazard& h : env.hazards)
    {
        if (!h.isFalling) continue;

        if (h.timer > 0.0f)
        {
            h.timer -= dt;
        }
        else
        {
            h.position.y += h.speed * dt;
            if (h.position.y >= h.maxY)
            {
                h.position.y = h.startY;
                h.timer = 1.2f;
            }
        }
    }

    // 3. Connect pressed buttons to matching gates (L3 Zone B)
    for (const Button& btn : env.buttons)
    {
        if (btn.isPressed)
        {
            for (Gate& g : env.gates)
            {
                if (g.id == btn.targetId)
                    g.isOpen = true;
            }
        }
    }
}

static void DrawBox(RenderWindow& window, Vector2f pos, Vector2f size, Color fill)
{
    RectangleShape rect(size);
    rect.setPosition(pos);
    rect.setFillColor(fill);
    rect.setOutlineThickness(-2.0f);
    rect.setOutlineColor(Color(20, 25, 40));
    window.draw(rect);
}

bool LoadEnvironmentTextures(EnvironmentTextures& textures)
{
    if (!textures.sky.loadFromFile("sky.png"))
    {
        cout << "Could not load sky.png (using colored boxes)\n";
        return false;
    }
    if (!textures.mountains.loadFromFile("mountains.png"))
    {
        cout << "Could not load mountains.png (using colored boxes)\n";
        return false;
    }
    if (!textures.snowGround.loadFromFile("ground.png"))
    {
        cout << "Could not load ground.png (using colored boxes)\n";
        return false;
    }

    // Tile horizontally for parallax & long snow floors (Project 13)
    textures.mountains.setRepeated(true);
    textures.snowGround.setRepeated(true);
    textures.loaded = true;
    return true;
}

void DrawEnvironment(RenderWindow& window, const View& camera, const LevelEnvironment& env,
                     const EnvironmentTextures& textures, bool showHitboxes)
{
    // --------------------------------------------------------
    // A. PARALLAX BACKGROUND (drawn in fixed screen coordinates)
    // --------------------------------------------------------
    if (textures.loaded)
    {
        window.setView(window.getDefaultView());

        // 1. Sky + cloud (fills 800x600 window)
        Sprite skySprite(textures.sky);
        Vector2u skySize = textures.sky.getSize();
        skySprite.setScale({ 800.0f / (float)skySize.x, 600.0f / (float)skySize.y });
        window.draw(skySprite);

        // 2. Mountains (scrolls slower than camera using fmod)
        Sprite mtnSprite(textures.mountains);
        Vector2u mtnSize = textures.mountains.getSize();
        float scrollX = fmod((camera.getCenter().x - 400.0f) * 0.35f, (float)mtnSize.x);
        mtnSprite.setTextureRect(IntRect({ (int)scrollX, 0 }, { (int)mtnSize.x, (int)mtnSize.y }));
        mtnSprite.setScale({ 800.0f / (float)mtnSize.x, 600.0f / (float)mtnSize.y });
        window.draw(mtnSprite);
    }

    // Switch back to the moving game camera for the level world
    window.setView(camera);

    // --------------------------------------------------------
    // B. WORLD ENVIRONMENT
    // --------------------------------------------------------
    // 1. Dark cave backdrop behind L1 Zones B & C (x = 1200 to 3250)
    if (env.levelNumber == 1)
    {
        RectangleShape caveBg({ 2050.0f, 600.0f });
        caveBg.setPosition({ 1200.0f, 0.0f });
        caveBg.setFillColor(Color(18, 24, 46));
        window.draw(caveBg);
    }

    // 2. Static blocks (use artist ground texture for SnowGround, boxes for the rest)
    for (const SolidBlock& b : env.solidBlocks)
    {
        if (b.type == BlockType::SnowGround && textures.loaded)
        {
            Vector2u gSize = textures.snowGround.getSize();
            float scale = 600.0f / (float)gSize.y;
            int cropTop = (int)(gSize.y * 0.59f);
            int cropHeight = (int)gSize.y - cropTop;
            int rectWidth = max(1, (int)(b.size.x / scale));

            Sprite groundSprite(textures.snowGround);
            groundSprite.setTextureRect(IntRect({ 0, cropTop }, { rectWidth, cropHeight }));
            groundSprite.setScale({ scale, scale });
            groundSprite.setPosition({ b.position.x, b.position.y - 6.0f });
            window.draw(groundSprite);

            if (showHitboxes)
                DrawBox(window, b.position, b.size, Color(0, 255, 120, 70));
        }
        else
        {
            DrawBox(window, b.position, b.size, b.color);
        }
    }

    // 3. Moving platforms
    for (const MovingPlatform& p : env.movingPlatforms)
        DrawBox(window, p.position, p.size, p.color);

    // 4. Hazards (red)
    for (const Hazard& h : env.hazards)
        DrawBox(window, h.position, h.size, Color(210, 65, 85));

    // 5. Pushables
    for (const PushableObject& obj : env.pushables)
        DrawBox(window, obj.position, obj.size, obj.color);

    // 6. Buttons & closed gates
    for (const Button& btn : env.buttons)
        DrawBox(window, btn.position, btn.size, btn.isPressed ? Color::Green : Color::Yellow);

    for (const Gate& g : env.gates)
    {
        if (!g.isOpen)
            DrawBox(window, g.position, g.size, Color(120, 200, 235));
    }

    // 7. Exit goal marker (gold glowing zone: Lantern / Gear / Ship)
    DrawBox(window, env.exitZone.position, env.exitZone.size, Color(252, 232, 131, 180));
}
