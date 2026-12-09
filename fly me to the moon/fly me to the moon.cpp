//#include <SFML/Graphics.hpp>
//#include <optional>
//#include <algorithm>
//#include "Environment.h"
//
//using namespace std;
//using namespace sf;
//
//int main()
//{
//    RenderWindow window(VideoMode({ 800, 600 }), "Fly Me to the Moon - Environment");
//    window.setFramerateLimit(60);
//
//    // Camera showing an 800x600 slice of the level
//    View camera(FloatRect({ 0.0f, 0.0f }, { 800.0f, 600.0f }));
//
//    LevelEnvironment env;
//    LoadLevel(env, 1);
//
//    Clock clock;
//    float accumulator = 0.0f;
//    const float FIXED_DT = 1.0f / 120.0f;
//
//    while (window.isOpen())
//    {
//        float frameTime = min(clock.restart().asSeconds(), 0.05f);
//
//        // 1) Events (switch levels with keys 1, 2, 3)
//        while (const optional event = window.pollEvent())
//        {
//            if (event->is<Event::Closed>())
//                window.close();
//            else if (const auto* key = event->getIf<Event::KeyPressed>())
//            {
//                if (key->code == Keyboard::Key::Num1) { LoadLevel(env, 1); camera.setCenter({ 400.0f, 300.0f }); }
//                if (key->code == Keyboard::Key::Num2) { LoadLevel(env, 2); camera.setCenter({ 400.0f, 300.0f }); }
//                if (key->code == Keyboard::Key::Num3) { LoadLevel(env, 3); camera.setCenter({ 400.0f, 300.0f }); }
//            }
//        }
//
//        // 2) Move camera left/right with Arrow keys (for inspecting your levels)
//        float camSpeed = 400.0f;
//        if (Keyboard::isKeyPressed(Keyboard::Key::Right))
//            camera.move({ camSpeed * frameTime, 0.0f });
//        if (Keyboard::isKeyPressed(Keyboard::Key::Left))
//            camera.move({ -camSpeed * frameTime, 0.0f });
//
//        // Don't let camera scroll past the left edge (x < 0)
//        if (camera.getCenter().x < 400.0f)
//            camera.setCenter({ 400.0f, 300.0f });
//
//        // 3) Fixed-timestep physics/environment update
//        accumulator += frameTime;
//        while (accumulator >= FIXED_DT)
//        {
//            UpdateEnvironment(env, FIXED_DT);
//            accumulator -= FIXED_DT;
//        }
//
//        // 4) Draw
//        window.clear(env.skyColor);
//        window.setView(camera);
//        DrawEnvironment(window, env);
//        window.display();
//    }
//}