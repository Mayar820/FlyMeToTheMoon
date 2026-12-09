#include <SFML/Graphics.hpp>
#include <optional>
#include <algorithm>
#include <string>
#include "Environment.h"
#include "Movement.h"

using namespace std;
using namespace sf;

int main()
{
    RenderWindow window(VideoMode({ 800, 600 }), "Fly Me to the Moon - " + GetLevelName(1));
    window.setFramerateLimit(60);

    View camera(FloatRect({ 0.0f, 0.0f }, { SCREEN_W, SCREEN_H }));

    // All three levels live in one long world: walking off the end of a level
    // walks straight into the next one.
    LevelEnvironment env;
    LoadLevel(env, 1);

    EnvironmentTextures textures;
    LoadEnvironmentTextures(textures); // Falls back to simple shapes if a PNG is missing
    bool showHitboxes = false;

    Player player;
    InitPlayer(player, env.spawnPoint);

    Clock clock;
    float accumulator = 0.0f;
    const float FIXED_DT = 1.0f / 120.0f;
    int shownLevel = env.levelNumber;
    float camX = SCREEN_W * 0.5f;

    while (window.isOpen())
    {
        float frameTime = min(clock.restart().asSeconds(), 0.05f);

        // 1) Events: 1/2/3 jump to a level (testing), H toggles hitboxes, R respawns at the last lantern
        while (const optional event = window.pollEvent())
        {
            if (event->is<Event::Closed>())
                window.close();
            else if (const auto* key = event->getIf<Event::KeyPressed>())
            {
                int jumpTo = 0;
                if (key->code == Keyboard::Key::Num1) jumpTo = 1;
                if (key->code == Keyboard::Key::Num2) jumpTo = 2;
                if (key->code == Keyboard::Key::Num3) jumpTo = 3;
                if (jumpTo > 0)
                {
                    LoadLevel(env, jumpTo);
                    InitPlayer(player, env.spawnPoint);
                    camX = env.spawnPoint.x + 100.0f;
                }
                if (key->code == Keyboard::Key::H) showHitboxes = !showHitboxes;
                if (key->code == Keyboard::Key::R)
                {
                    InitPlayer(player, env.spawnPoint);
                    OnPlayerRespawn(env);
                }
            }
        }

        // 2) Fixed-timestep environment + player update
        accumulator += frameTime;
        while (accumulator >= FIXED_DT)
        {
            UpdateEnvironment(env, FIXED_DT);
            if (!env.gameCompleted)
                UpdatePlayer(player, env, FIXED_DT);
            UpdateEnvironmentForPlayer(env, player.shape.getGlobalBounds());
            accumulator -= FIXED_DT;
        }

        // 3) Continuous levels: the title just follows whichever level we are standing in
        if (env.levelNumber != shownLevel)
        {
            shownLevel = env.levelNumber;
            window.setTitle("Fly Me to the Moon - " + GetLevelName(shownLevel));
        }
        if (env.gameCompleted)
            window.setTitle("Fly Me to the Moon - Ship repaired! Press 1 to play again");

        // 4) Camera follows the player smoothly, a little ahead, and stays inside the world
        float targetX = player.shape.getPosition().x + 120.0f;
        camX += (targetX - camX) * min(1.0f, frameTime * 6.0f);
        camX = max(SCREEN_W * 0.5f, min(camX, WORLD_END - SCREEN_W * 0.5f));
        camera.setCenter({ camX, SCREEN_H * 0.5f });

        // 5) Draw
        window.clear(env.skyColor);
        DrawEnvironment(window, camera, env, textures, showHitboxes);
        window.setView(camera);
        window.draw(player.shape);
        DrawEnvironmentOverlay(window, env, textures);
        window.display();
    }
}
