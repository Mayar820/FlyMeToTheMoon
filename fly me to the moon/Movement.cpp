#include <SFML/Graphics.hpp>
#include <optional>



int main()
{
    sf::RenderWindow window(sf::VideoMode({ 800, 600 }), "Fly me to the moon");


    sf::RectangleShape player({ 50.f, 50.f });
    player.setFillColor(sf::Color::White);
    player.setPosition({ 375.f, 275.f });

    sf::RectangleShape ground({ 800.f, 100.f });
    ground.setFillColor(sf::Color::Cyan);
    ground.setPosition({ 0.f, 500.f });

    sf::Vector2f velocity(0.f, 0.f);
    float moveSpeed = 300.f;
    float jumpForce = -550.f;
    float gravity = 1500.f;
    bool isGrounded = false;

    sf::Clock clock;



    sf::Vector2f position(300, 200);

    while (window.isOpen())
    {
        float dt = clock.restart().asSeconds();
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();


        }

        velocity.x = 0.f;

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))
            velocity.x -= moveSpeed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right))
            velocity.x += moveSpeed;

        if (isGrounded && (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ||
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up) ||
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space))) {
            velocity.y = jumpForce;
            isGrounded = false;
        }

        velocity.y += gravity * dt;
        player.move(velocity * dt);

        isGrounded = false;
        if (player.getGlobalBounds().findIntersection(ground.getGlobalBounds())) {
            float groundTop = ground.getPosition().y;
            float playerHeight = player.getSize().y;
            player.setPosition({ player.getPosition().x, groundTop - playerHeight });

            velocity.y = 0.f;
            isGrounded = true;
        }


        window.clear(sf::Color(25, 25, 35));

        window.draw(ground);
        window.draw(player);
        window.display();
    }
    return 0;
}
