#include "Movement.h"

void InitPlayer(Player& player, sf::Vector2f spawnPos)
{
    player.shape.setSize({ 35.f, 45.f });
    player.shape.setFillColor(sf::Color(255, 220, 90));
    player.shape.setOutlineThickness(-2.0f);
    player.shape.setOutlineColor(sf::Color::Black);
    player.shape.setPosition(spawnPos);
    player.velocity = { 0.f, 0.f };
    player.isGrounded = false;
}

static void ResolveHorizontal(Player& player, const sf::FloatRect& box)
{
    sf::FloatRect pBox = player.shape.getGlobalBounds();
    if (pBox.findIntersection(box))
    {
        if (player.velocity.x > 0.f)
            player.shape.setPosition({ box.position.x - pBox.size.x, pBox.position.y });
        else if (player.velocity.x < 0.f)
            player.shape.setPosition({ box.position.x + box.size.x, pBox.position.y });
    }
}

static void ResolveVertical(Player& player, const sf::FloatRect& box, sf::Vector2f carryDelta = { 0.f, 0.f })
{
    sf::FloatRect pBox = player.shape.getGlobalBounds();
    if (pBox.findIntersection(box))
    {
        if (player.velocity.y >= 0.f)
        {
            player.shape.setPosition({ pBox.position.x + carryDelta.x, box.position.y - pBox.size.y });
            player.velocity.y = 0.f;
            player.isGrounded = true;
        }
        else
        {
            player.shape.setPosition({ pBox.position.x, box.position.y + box.size.y });
            player.velocity.y = 0.f;
        }
    }
}

void UpdatePlayer(Player& player, LevelEnvironment& env, float dt)
{
    // 1. Horizontal input (A/D or Left/Right)
    player.velocity.x = 0.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))
        player.velocity.x -= player.moveSpeed;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right))
        player.velocity.x += player.moveSpeed;

    // 2. Jump (W, Up, or Space when grounded)
    if (player.isGrounded && (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space)))
    {
        player.velocity.y = player.jumpForce;
        player.isGrounded = false;
    }

    // 3. Move horizontally and resolve wall collisions
    player.shape.move({ player.velocity.x * dt, 0.f });
    if (player.shape.getPosition().x < 0.f)
        player.shape.setPosition({ 0.f, player.shape.getPosition().y });

    for (const SolidBlock& b : env.solidBlocks)
        ResolveHorizontal(player, b.getBounds());
    for (const Gate& g : env.gates)
    {
        if (!g.isOpen)
            ResolveHorizontal(player, g.getBounds());
    }

    // 4. Apply gravity, move vertically, and resolve floor/ceiling collisions
    player.velocity.y += player.gravity * dt;
    player.shape.move({ 0.f, player.velocity.y * dt });
    player.isGrounded = false;

    for (const SolidBlock& b : env.solidBlocks)
        ResolveVertical(player, b.getBounds());
    for (const MovingPlatform& mp : env.movingPlatforms)
        ResolveVertical(player, mp.getBounds(), mp.lastDelta);
    for (const Gate& g : env.gates)
    {
        if (!g.isOpen)
            ResolveVertical(player, g.getBounds());
    }

    // 5. Trigger buttons when stepped on
    sf::FloatRect pBox = player.shape.getGlobalBounds();
    for (Button& btn : env.buttons)
    {
        if (pBox.findIntersection(btn.getBounds()))
            btn.isPressed = true;
    }

    // 6. Respawn at level start if touching spikes/crystals or falling off the world
    bool hitHazard = (player.shape.getPosition().y > 650.f);
    for (const Hazard& h : env.hazards)
    {
        if (pBox.findIntersection(h.getBounds()))
        {
            hitHazard = true;
            break;
        }
    }

    if (hitHazard)
    {
        player.shape.setPosition(env.spawnPoint);
        player.velocity = { 0.f, 0.f };
        player.isGrounded = false;
    }
}
