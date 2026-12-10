#include <SFML/Graphics.hpp>
#include <optional>
#include <algorithm>
#include <string>
#include "Environment.h"
#include "Movement.h"
#include "Audio.h"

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

    GameAudio audio;
    InitAudio(audio);
    StartGameplayMusic(audio); // Plays Background.mp3 + wind right away while testing without the UI branch

    Player player;
    InitPlayer(player, env.spawnPoint);

    Clock clock;
    float accumulator = 0.0f;
    const float FIXED_DT = 1.0f / 120.0f;

    while (window.isOpen())
    {
        float frameTime = min(clock.restart().asSeconds(), 0.05f);

        // 1) Events (optional quick jump with 1, 2, 3; H toggles hitboxes; M tests ending song)
        while (const optional event = window.pollEvent())
        {
            if (event->is<Event::Closed>())
                window.close();
            else if (const auto* key = event->getIf<Event::KeyPressed>())
            {
                if (key->code == Keyboard::Key::Num1) { LoadLevel(env, 1); InitPlayer(player, env.spawnPoint); StartGameplayMusic(audio); window.setTitle("Fly Me to the Moon - Level 1"); }
                if (key->code == Keyboard::Key::Num2) { LoadLevel(env, 2); InitPlayer(player, env.spawnPoint); window.setTitle("Fly Me to the Moon - Level 2"); }
                if (key->code == Keyboard::Key::Num3) { LoadLevel(env, 3); InitPlayer(player, env.spawnPoint); window.setTitle("Fly Me to the Moon - Level 3"); }
                if (key->code == Keyboard::Key::H) showHitboxes = !showHitboxes;
                if (key->code == Keyboard::Key::M) StartEndSong(audio);
            }
        }

        // 2) Fixed-timestep environment + player movement update
        accumulator += frameTime;
        while (accumulator >= FIXED_DT)
        {
            UpdateEnvironment(env, FIXED_DT);
            UpdatePlayer(player, env, audio, FIXED_DT);
            accumulator -= FIXED_DT;
        }

        // 3) Update gameplay song, wind cave-fades, dragging loop, and footsteps once per frame
        bool inCave = IsInCave(env, player.shape.getGlobalBounds());
        UpdateAudio(audio, frameTime, inCave, player.isWalking, player.onIce, player.isDragging);

        // 4) Continuous level check: did the player reach the gold exit zone?
        if (!env.gameCompleted && IsAtLevelExit(env, player.shape.getGlobalBounds()))
        {
            PlayPartCollectSound(audio);
            if (AdvanceToNextLevel(env))
            {
                InitPlayer(player, env.spawnPoint);
                window.setTitle("Fly Me to the Moon - Level " + to_string(env.levelNumber));
            }
            else
            {
                window.setTitle("Fly Me to the Moon - All 3 Levels Complete! (Press 1 to restart)");
            }
        }

        // 5) Camera follows the player horizontally
        float camX = max(400.0f, player.shape.getPosition().x + 100.0f);
        camera.setCenter({ camX, 300.0f });

        // 6) Draw
        window.clear(env.skyColor);
        DrawEnvironment(window, camera, env, textures, showHitboxes);
        window.draw(player.shape);
        window.display();
    }
}
