#include "Movement.h"
#include <algorithm>
#include <cmath>

constexpr float DeathY = 650.f;
constexpr float InvulnTime = 1.0f;     // seconds of invincibility after a hit or respawn
constexpr float StunTime = 0.25f;      // seconds the player can't steer after a hit
constexpr float KnockbackX = 200.f;
constexpr float KnockbackY = -300.f;

void InitPlayer(Player& player, sf::Vector2f spawnPos)
{
    player.shape.setSize({ 35.f, 45.f });
    player.shape.setFillColor(sf::Color(255, 220, 90));
    player.shape.setOutlineThickness(-2.0f);
    player.shape.setOutlineColor(sf::Color::Black);
    player.shape.setPosition(spawnPos);
    player.velocity = { 0.f, 0.f };
    player.isGrounded = false;

    player.facing = 1.f;
    player.hp = player.maxHp;
    player.invulnTimer = 0.f;
    player.stunTimer = 0.f;
    player.isDying = false;
    player.deathTimer = 0.f;
    player.inputLocked = false;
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

// Back to the last checkpoint with full health.
static void RespawnPlayer(Player& player, LevelEnvironment& env)
{
    player.shape.setPosition(env.spawnPoint);
    player.velocity = { 0.f, 0.f };
    player.isGrounded = false;
    player.hp = player.maxHp;
    player.invulnTimer = InvulnTime;
    player.stunTimer = 0.f;
    player.isDying = false;
    player.deathTimer = 0.f;
    OnPlayerRespawn(env);
}

// One point of damage + knockback + invincibility. Ignored while invulnerable.
static void HurtPlayer(Player& player)
{
    if (player.invulnTimer > 0.f || player.isDying) return;

    player.hp--;
    if (player.hp <= 0)
    {
        player.isDying = true;
        player.deathTimer = PlayerDeathTime;
        player.velocity.x = 0.f;
        return;
    }

    player.invulnTimer = InvulnTime;
    player.stunTimer = StunTime;
    player.velocity = { -player.facing * KnockbackX, KnockbackY };
    player.isGrounded = false;
}

void UpdatePlayer(Player& player, LevelEnvironment& env, float dt)
{
    // Tick the animation / hurt timers.
    player.invulnTimer = std::max(0.f, player.invulnTimer - dt);
    player.stunTimer = std::max(0.f, player.stunTimer - dt);

    if (player.isDying)
    {
        player.deathTimer -= dt;
        if (player.deathTimer <= 0.f)
            RespawnPlayer(player, env);
    }

    const bool canAct = !player.inputLocked && player.stunTimer <= 0.f && !player.isDying;

    // 1. Horizontal input (A/D or Left/Right)
    float dir = 0.f;
    if (canAct)
    {
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))
            dir -= 1.f;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right))
            dir += 1.f;
    }

    if (canAct && dir != 0.f)
        player.facing = dir;

    // While stunned keep the knockback velocity instead of overwriting it from input.
    if (player.stunTimer <= 0.f)
        player.velocity.x = player.isDying ? 0.f : dir * player.moveSpeed;

    // 2. Jump (W, Up, or Space when grounded)
    if (canAct && player.isGrounded &&
        (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ||
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up) ||
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space)))
    {
        player.velocity.y = player.jumpForce;
        player.isGrounded = false;
    }

    // 3. Move horizontally and resolve wall collisions
    sf::FloatRect oldBox = player.shape.getGlobalBounds();
    bool pullHeld = canAct &&
        (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E) ||
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift));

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
    for (int i = 0; i < (int)env.pushables.size(); i++)
    {
        if (i == pulledIndex) continue;
        sf::FloatRect pBox = player.shape.getGlobalBounds();
        sf::FloatRect o = env.pushables[i].getBounds();
        if (!pBox.findIntersection(o)) continue;
        if (player.velocity.x > 0.f)
            MovePushable(env, i, (pBox.position.x + pBox.size.x) - o.position.x);
        else if (player.velocity.x < 0.f)
            MovePushable(env, i, pBox.position.x - (o.position.x + o.size.x));
        ResolveHorizontal(player, env.pushables[i].getBounds());
    }

    for (const SolidBlock& b : env.solidBlocks)
        ResolveHorizontal(player, b.getBounds());
    for (const Gate& g : env.gates)
    {
        if (!g.isOpen)
            ResolveHorizontal(player, g.getBounds());
    }

    // The pulled object follows the player by however far the player really moved
    if (pulledIndex >= 0)
    {
        float moved = player.shape.getPosition().x - oldBox.position.x;
        MovePushable(env, pulledIndex, moved);
    }

    // 4. Apply gravity, move vertically, and resolve floor/ceiling collisions
    player.velocity.y += player.gravity * dt;
    player.shape.move({ 0.f, player.velocity.y * dt });
    player.isGrounded = false;

    for (const SolidBlock& b : env.solidBlocks)
        ResolveVertical(player, b.getBounds());
    for (const MovingPlatform& mp : env.movingPlatforms)
        ResolveVertical(player, mp.getBounds(), mp.lastDelta);
    for (const PushableObject& obj : env.pushables)
        ResolveVertical(player, obj.getBounds());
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

    // 6. Falling off the world respawns immediately. Touching spikes / crystals / the
    //    ice wave / the beast costs 1 HP, with knockback and a short invincibility window.
    if (player.shape.getPosition().y > DeathY)
    {
        RespawnPlayer(player, env);
    }
    else if (TouchesDeadlyEnvironment(env, pBox))
    {
        HurtPlayer(player);
    }
}
