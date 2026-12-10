#include "Movement.h"
#include <cmath>

void InitPlayer(Player& player, sf::Vector2f spawnPos)
{
    player.shape.setSize({ 35.f, 45.f });
    player.shape.setFillColor(sf::Color(255, 220, 90));
    player.shape.setOutlineThickness(-2.0f);
    player.shape.setOutlineColor(sf::Color::Black);
    player.shape.setPosition(spawnPos);
    player.velocity = { 0.f, 0.f };
    player.isGrounded = false;
    player.isWalking = false;
    player.isDragging = false;
    player.onIce = false;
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

// Returns true ONLY when the player lands on top of this box (not when bonking a ceiling)
static bool ResolveVertical(Player& player, const sf::FloatRect& box, sf::Vector2f carryDelta = { 0.f, 0.f })
{
    sf::FloatRect pBox = player.shape.getGlobalBounds();
    if (pBox.findIntersection(box))
    {
        if (player.velocity.y >= 0.f)
        {
            player.shape.setPosition({ pBox.position.x + carryDelta.x, box.position.y - pBox.size.y });
            player.velocity.y = 0.f;
            player.isGrounded = true;
            return true;
        }
        else
        {
            player.shape.setPosition({ pBox.position.x, box.position.y + box.size.y });
            player.velocity.y = 0.f;
        }
    }
    return false;
}

void UpdatePlayer(Player& player, LevelEnvironment& env, GameAudio& audio, float dt)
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
        PlayJumpSound(audio);
    }

    // 3. Move horizontally and resolve wall collisions
    float xBeforeMove = player.shape.getPosition().x;
    sf::FloatRect oldBox = player.shape.getGlobalBounds();
    bool pullHeld = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift);

    // Holding E / Shift while walking AWAY from a pullable object grabs it (PULL)
    int pulledIndex = -1;
    if (pullHeld && player.velocity.x != 0.f)
    {
        for (int i = 0; i < (int)env.pushables.size(); i++)
        {
            const PushableObject& obj = env.pushables[i];
            if (!obj.canPull) continue;
            sf::FloatRect o = obj.getBounds();
            bool sameHeight = oldBox.position.y + oldBox.size.y > o.position.y + 2.f &&
                oldBox.position.y < o.position.y + o.size.y - 2.f;
            bool objOnRight = fabs(o.position.x - (oldBox.position.x + oldBox.size.x)) < 4.f;
            bool objOnLeft = fabs((o.position.x + o.size.x) - oldBox.position.x) < 4.f;
            if (sameHeight && ((player.velocity.x < 0.f && objOnRight) || (player.velocity.x > 0.f && objOnLeft)))
            {
                pulledIndex = i;
                player.velocity.x *= 0.6f;   // pulling is slow and heavy
                break;
            }
        }
    }

    player.shape.move({ player.velocity.x * dt, 0.f });
    if (player.shape.getPosition().x < 0.f)
        player.shape.setPosition({ 0.f, player.shape.getPosition().y });

    // Walking into a pushable shoves it (PUSH); it stops at walls
    bool pushedObject = false;
    for (int i = 0; i < (int)env.pushables.size(); i++)
    {
        if (i == pulledIndex) continue;
        sf::FloatRect pBox = player.shape.getGlobalBounds();
        sf::FloatRect o = env.pushables[i].getBounds();
        if (!pBox.findIntersection(o)) continue;
        if (player.velocity.x > 0.f)
        {
            MovePushable(env, i, (pBox.position.x + pBox.size.x) - o.position.x);
            pushedObject = true;
        }
        else if (player.velocity.x < 0.f)
        {
            MovePushable(env, i, pBox.position.x - (o.position.x + o.size.x));
            pushedObject = true;
        }
        ResolveHorizontal(player, env.pushables[i].getBounds());
    }

    for (const SolidBlock& b : env.solidBlocks)
        ResolveHorizontal(player, b.getBounds());
    for (const Gate& g : env.gates)
    {
        if (!g.isOpen)
            ResolveHorizontal(player, g.getBounds());
    }
    bool movedHorizontally = std::abs(player.shape.getPosition().x - xBeforeMove) > 0.01f;

    // The pulled object follows the player by however far the player really moved
    if (pulledIndex >= 0)
    {
        float moved = player.shape.getPosition().x - oldBox.position.x;
        MovePushable(env, pulledIndex, moved);
    }

    // 4. Apply gravity, resolve floors, and record whether the surface is ice or snow
    bool wasGrounded = player.isGrounded;
    player.velocity.y += player.gravity * dt;
    float fallSpeed = player.velocity.y;
    player.shape.move({ 0.f, player.velocity.y * dt });
    player.isGrounded = false;

    for (const SolidBlock& b : env.solidBlocks)
    {
        if (ResolveVertical(player, b.getBounds()))
            player.onIce = (b.type == BlockType::IcePlatform);
    }
    for (const MovingPlatform& mp : env.movingPlatforms)
    {
        if (ResolveVertical(player, mp.getBounds(), mp.lastDelta))
            player.onIce = true; // All moving platforms are ice
    }
    for (const PushableObject& obj : env.pushables)
    {
        if (ResolveVertical(player, obj.getBounds()))
            player.onIce = false; // Rocks and crates are snow/wood
    }
    for (const Gate& g : env.gates)
    {
        if (!g.isOpen && ResolveVertical(player, g.getBounds()))
            player.onIce = true;
    }

    // Trigger the right landing sound (ice vs. snow) when touching down from a fall
    if (!wasGrounded && player.isGrounded && fallSpeed > 150.f)
        PlayLandSound(audio, player.onIce);

    player.isWalking = player.isGrounded && movedHorizontally;
    player.isDragging = (pulledIndex >= 0) || pushedObject;

    // 5. Trigger buttons once when stepped on (targetId 2 = final mystical summoning button)
    sf::FloatRect pBox = player.shape.getGlobalBounds();
    for (Button& btn : env.buttons)
    {
        if (!btn.isPressed && pBox.findIntersection(btn.getBounds()))
        {
            btn.isPressed = true;
            if (btn.targetId == 2)
                PlaySummonButtonSound(audio);
            else
                PlayButtonSound(audio);
        }
    }

    // 6. Respawn at level start if touching spikes/crystals or falling off the world
    // (spikes, falling crystals, the ice wave and the beast all count; respawn = last lit lantern)
    bool hitHazard = (player.shape.getPosition().y > 650.f);
    bool hitIceHazard = false;

    for (const Hazard& h : env.hazards)
    {
        if (pBox.findIntersection(h.getBounds()))
        {
            if (h.isFalling)
                hitIceHazard = true; // Falling ceiling ice crystals play IceDmg.wav
            break;
        }
    }
    if (TouchesDeadlyEnvironment(env, pBox))
        hitHazard = true;

    if (hitHazard)
    {
        if (hitIceHazard)
            PlayIceDmgSound(audio);
        else
            PlayHitSound(audio);

        player.shape.setPosition(env.spawnPoint);
        player.velocity = { 0.f, 0.f };
        player.isGrounded = false;
        player.isWalking = false;
        player.isDragging = false;
        player.onIce = false;
        OnPlayerRespawn(env);
    }
}
