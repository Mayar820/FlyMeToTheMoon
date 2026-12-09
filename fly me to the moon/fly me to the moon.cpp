#include <SFML/Graphics.hpp>
#include <optional>
#include <algorithm>
#include <string>
#include "Environment.h"

using namespace std;
using namespace sf;

int main()
{
    RenderWindow window(VideoMode({ 800, 600 }), "Fly Me to the Moon - Level 1");
    window.setFramerateLimit(60);

    View camera(FloatRect({ 0.0f, 0.0f }, { 800.0f, 600.0f }));

    LevelEnvironment env;
    LoadLevel(env, 1);

    EnvironmentTextures textures;
    LoadEnvironmentTextures(textures); // Falls back to colored boxes if a PNG is missing
    bool showHitboxes = false;

    // Temporary test marker (stand-in for your Prince until player code is added)
    RectangleShape testMarker({ 30.0f, 45.0f });
    testMarker.setFillColor(Color(255, 220, 90));
    testMarker.setOutlineThickness(-2.0f);
    testMarker.setOutlineColor(Color::Black);
    testMarker.setPosition(env.spawnPoint);

    Clock clock;
    float accumulator = 0.0f;
    const float FIXED_DT = 1.0f / 120.0f;

    while (window.isOpen())
    {
        float frameTime = min(clock.restart().asSeconds(), 0.05f);

        // 1) Events (optional quick jump with 1, 2, 3)
        while (const optional event = window.pollEvent())
        {
            if (event->is<Event::Closed>())
                window.close();
            else if (const auto* key = event->getIf<Event::KeyPressed>())
            {
                if (key->code == Keyboard::Key::Num1) { LoadLevel(env, 1); testMarker.setPosition(env.spawnPoint); }
                if (key->code == Keyboard::Key::Num2) { LoadLevel(env, 2); testMarker.setPosition(env.spawnPoint); }
                if (key->code == Keyboard::Key::Num3) { LoadLevel(env, 3); testMarker.setPosition(env.spawnPoint); }
                if (key->code == Keyboard::Key::H) showHitboxes = !showHitboxes;
            }
        }

        // 2) Move test marker with Arrow keys to fly through the levels
        float moveSpeed = 450.0f;
        if (Keyboard::isKeyPressed(Keyboard::Key::Right)) testMarker.move({ moveSpeed * frameTime, 0.0f });
        if (Keyboard::isKeyPressed(Keyboard::Key::Left))  testMarker.move({ -moveSpeed * frameTime, 0.0f });
        if (Keyboard::isKeyPressed(Keyboard::Key::Up))    testMarker.move({ 0.0f, -moveSpeed * frameTime });
        if (Keyboard::isKeyPressed(Keyboard::Key::Down))  testMarker.move({ 0.0f, moveSpeed * frameTime });

        // Keep marker from going off the left edge
        if (testMarker.getPosition().x < 0.0f)
            testMarker.setPosition({ 0.0f, testMarker.getPosition().y });

        // 3) Fixed-timestep environment update
        accumulator += frameTime;
        while (accumulator >= FIXED_DT)
        {
            UpdateEnvironment(env, FIXED_DT);
            accumulator -= FIXED_DT;
        }

        // 4) Continuous level check: did we reach the gold exit zone?
        if (!env.gameCompleted && IsAtLevelExit(env, testMarker.getGlobalBounds()))
        {
            if (AdvanceToNextLevel(env))
            {
                testMarker.setPosition(env.spawnPoint);
                window.setTitle("Fly Me to the Moon - Level " + to_string(env.levelNumber));
            }
            else
            {
                window.setTitle("Fly Me to the Moon - All 3 Levels Complete! (Press 1 to restart)");
            }
        }

        // 5) Camera follows the marker horizontally
        float camX = max(400.0f, testMarker.getPosition().x + 100.0f);
        camera.setCenter({ camX, 300.0f });

        // 6) Draw
        window.clear(env.skyColor);
        DrawEnvironment(window, camera, env, textures, showHitboxes);
        window.draw(testMarker);
        window.display();
    }
}