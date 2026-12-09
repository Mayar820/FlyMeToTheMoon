#include "Environment.h"
#include <cmath>

// Helper to wipe the old level before loading a new one
static void ClearEnvironment(LevelEnvironment& env)
{
    env.solidBlocks.clear();
    env.movingPlatforms.clear();
    env.hazards.clear();
    env.pushables.clear();
    env.buttons.clear();
    env.gates.clear();
}

// Helper to build Level 1 (start small, then add all zones from your diagram!)
static void BuildLevel1(LevelEnvironment& env)
{
    env.skyColor = Color(165, 215, 250); // Bright icy sky for Zone A

    // --- ZONE A: Crash + Chase (x = 0 to 1200) ---
    // Snow ground (y = 500) before the first spike pit
    env.solidBlocks.push_back({ { 0.0f, 500.0f }, { 650.0f, 100.0f }, BlockType::SnowGround, Color(70, 130, 180) });
    // Jump rock (1)
    env.solidBlocks.push_back({ { 320.0f, 455.0f }, { 55.0f, 45.0f }, BlockType::HeavyRock, Color(110, 125, 145) });
    // Spike pit floor (2) + spikes inside the gap
    env.solidBlocks.push_back({ { 650.0f, 565.0f }, { 130.0f, 35.0f }, BlockType::SnowGround, Color(50, 90, 130) });
    env.hazards.push_back({ { 655.0f, 540.0f }, { 120.0f, 25.0f }, false });
    // Snow ground after the pit
    env.solidBlocks.push_back({ { 780.0f, 500.0f }, { 420.0f, 100.0f }, BlockType::SnowGround, Color(70, 130, 180) });

    // --- ZONE B: Crystal Cave (x = 1200 to 2500) ---
    // Cave ceiling across Zone B
    env.solidBlocks.push_back({ { 1200.0f, 0.0f }, { 1300.0f, 120.0f }, BlockType::CaveWall, Color(30, 45, 75) });
    // Cave floor before dip
    env.solidBlocks.push_back({ { 1200.0f, 500.0f }, { 550.0f, 100.0f }, BlockType::SnowGround, Color(60, 105, 155) });
    // Pushable rock (4)
    env.pushables.push_back({ { 1500.0f, 450.0f }, { 50.0f, 50.0f }, Color(160, 175, 195), false });
    // Dip (4) with spike hazard at bottom
    env.solidBlocks.push_back({ { 1750.0f, 555.0f }, { 90.0f, 45.0f }, BlockType::SnowGround, Color(50, 90, 130) });
    env.hazards.push_back({ { 1755.0f, 530.0f }, { 80.0f, 25.0f }, false });
    // Falling ceiling crystal (3)
    env.hazards.push_back({ { 1420.0f, 120.0f }, { 35.0f, 55.0f }, true, 120.0f, 445.0f, 280.0f, 0.0f });

    // TODO (Your turn!): Add the rest of Zone B (low ceiling, heavy rock, Part 1 shelf)
    // and Zone C (friend's crystal, pull crate, exit step) following your diagram!
}

void LoadLevel(LevelEnvironment& env, int levelNumber)
{
    ClearEnvironment(env);
    env.levelNumber = levelNumber;

    if (levelNumber == 1)
        BuildLevel1(env);
    // TODO: add else if (levelNumber == 2) BuildLevel2(env);
    // TODO: add else if (levelNumber == 3) BuildLevel3(env);
}

void UpdateEnvironment(LevelEnvironment& env, float dt)
{
    // 1. Move every MovingPlatform between startPos and endPos (like Target in Project 2)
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

            p.position = p.startPos + diff * p.progress;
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
                h.position.y = h.startY; // Reset back to ceiling
                h.timer = 1.2f;          // Wait 1.2 seconds before falling again
            }
        }
    }
}

// Helper to draw any rectangle with an inner outline (like Body in Project 6)
static void DrawBox(RenderWindow& window, Vector2f pos, Vector2f size, Color fill)
{
    RectangleShape rect(size);
    rect.setPosition(pos);
    rect.setFillColor(fill);
    rect.setOutlineThickness(-2.0f);
    rect.setOutlineColor(Color(20, 25, 40));
    window.draw(rect);
}

void DrawEnvironment(RenderWindow& window, const LevelEnvironment& env)
{
    // 1. If Level 1, draw dark cave backdrop behind Zones B & C (x >= 1200)
    if (env.levelNumber == 1)
    {
        RectangleShape caveBg({ 2400.0f, 600.0f });
        caveBg.setPosition({ 1200.0f, 0.0f });
        caveBg.setFillColor(Color(18, 24, 46));
        window.draw(caveBg);
    }

    // 2. Draw static blocks
    for (const SolidBlock& b : env.solidBlocks)
        DrawBox(window, b.position, b.size, b.color);

    // 3. Draw moving platforms
    for (const MovingPlatform& p : env.movingPlatforms)
        DrawBox(window, p.position, p.size, p.color);

    // 4. Draw hazards (red = spikes/crystals)
    for (const Hazard& h : env.hazards)
        DrawBox(window, h.position, h.size, Color(210, 65, 85));

    // 5. Draw pushables (orange/brown = crate/rock)
    for (const PushableObject& obj : env.pushables)
        DrawBox(window, obj.position, obj.size, obj.color);

    // 6. Draw buttons & closed gates
    for (const Button& btn : env.buttons)
        DrawBox(window, btn.position, btn.size, btn.isPressed ? Color::Green : Color::Yellow);

    for (const Gate& g : env.gates)
    {
        if (!g.isOpen)
            DrawBox(window, g.position, g.size, Color(120, 200, 235));
    }
}