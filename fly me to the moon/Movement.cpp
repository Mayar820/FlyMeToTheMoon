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
    player.shape.setSize({ PRINCE_W, PRINCE_H });   // tiny prince (sizes in Environment.h)
    player.shape.setFillColor(sf::Color(255, 220, 90));
    player.shape.setOutlineThickness(-2.0f);
    player.shape.setOutlineColor(sf::Color::Black);
    player.shape.setPosition(spawnPos);
    player.velocity = { 0.f, 0.f };
    player.isGrounded = false;
    player.isWalking = false;
    player.isDragging = false;
    player.onIce = false;
    player.isPushingOrPulling = false;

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

// Back to the last checkpoint with full health.
static void RespawnPlayer(Player& player, LevelEnvironment& env)
{
    player.shape.setPosition(env.spawnPoint);
    player.velocity = { 0.f, 0.f };
    player.isGrounded = false;
    player.isWalking = false;
    player.isDragging = false;
    player.onIce = false;
    player.hp = player.maxHp;
    player.invulnTimer = InvulnTime;
    player.stunTimer = 0.f;
    player.isDying = false;
    player.deathTimer = 0.f;
    OnPlayerRespawn(env);
}

// One point of damage + knockback + invincibility. Ignored while invulnerable.
// iceDamage picks the falling-crystal sound instead of the regular hit sound.
static void HurtPlayer(Player& player, GameAudio& audio, bool iceDamage)
{
    if (player.invulnTimer > 0.f || player.isDying) return;

    if (iceDamage)
        PlayIceDmgSound(audio);
    else
        PlayHitSound(audio);

    player.hp--;
    player.isWalking = false;
    player.isDragging = false;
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

void UpdatePlayer(Player& player, LevelEnvironment& env, GameAudio& audio, float dt)
{
    player.isPushingOrPulling = false;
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

    // 0. Ride moving platforms: if he was standing on one, move him with it (up, down and sideways).
    //    Without this, a platform going DOWN drops away from under his feet every step, so he
    //    keeps "falling", can't jump and flickers. Going up it pushed him instead of carrying him.
    if (player.isGrounded)
    {
        sf::FloatRect pBox = player.shape.getGlobalBounds();
        float feet = pBox.position.y + pBox.size.y;
        for (const MovingPlatform& mp : env.movingPlatforms)
        {
            float oldTop = mp.position.y - mp.lastDelta.y;
            float oldLeft = mp.position.x - mp.lastDelta.x;
            bool onTop = fabs(feet - oldTop) < 2.f;
            bool overlapsX = pBox.position.x + pBox.size.x > oldLeft && pBox.position.x < oldLeft + mp.size.x;
            if (onTop && overlapsX)
            {
                player.shape.move(mp.lastDelta);
                break;
            }
        }
    }

    // 1. Horizontal input (A/D or Left/Right)
    float dir = 0.f;
    if (canAct)
    {
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))
            dir -= 1.f;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right))
            dir += 1.f;
    }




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
        PlayJumpSound(audio);
    }

    // 3. Move horizontally and resolve wall collisions
    float xBeforeMove = player.shape.getPosition().x;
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

    if (canAct && dir != 0.f && pulledIndex < 0)
        player.facing = dir;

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

        float oldObjectX = env.pushables[i].getBounds().position.x;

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

        float newObjectX = env.pushables[i].getBounds().position.x;
        if (std::fabs(newObjectX - oldObjectX) > 0.01f)
            player.isPushingOrPulling = true;

        ResolveHorizontal(player, env.pushables[i].getBounds());
    }

    for (const SolidBlock& b : env.solidBlocks)
        ResolveHorizontal(player, b.getBounds());
    for (const Gate& g : env.gates)
    {
        if (g.isSolid())
            ResolveHorizontal(player, g.getBounds());
    }
    bool movedHorizontally = std::abs(player.shape.getPosition().x - xBeforeMove) > 0.01f;

    // The pulled object follows the player by however far the player really moved
    if (pulledIndex >= 0)
    {
        float moved = player.shape.getPosition().x - oldBox.position.x;

        float oldObjectX = env.pushables[pulledIndex].getBounds().position.x;

        MovePushable(env, pulledIndex, moved);

        float newObjectX = env.pushables[pulledIndex].getBounds().position.x;

        if (std::fabs(newObjectX - oldObjectX) > 0.01f)
            player.isPushingOrPulling = true;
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
        if (ResolveVertical(player, mp.getBounds()))
            player.onIce = true; // All moving platforms are ice
    }
    for (const PushableObject& obj : env.pushables)
    {
        if (ResolveVertical(player, obj.getBounds()))
            player.onIce = false; // Rocks and crates are snow/wood
    }
    for (const Gate& g : env.gates)
    {
        if (g.isSolid() && ResolveVertical(player, g.getBounds()))
            player.onIce = true;
    }

    // FIX: a platform moving DOWN drops faster than gravity pulls the player at first, so the feet end
    // up a hair above it, "grounded" flips to false and the jump/fall animation plays. If we were standing
    // last tick and the platform top is only a tiny gap below the feet, snap back onto it.
    if (wasGrounded && !player.isGrounded && player.velocity.y >= 0.f)
    {
        for (const MovingPlatform& mp : env.movingPlatforms)
        {
            const sf::FloatRect feetBox = player.shape.getGlobalBounds();
            const sf::FloatRect top = mp.getBounds();
            const bool overlapsX = feetBox.position.x + feetBox.size.x > top.position.x &&
                feetBox.position.x < top.position.x + top.size.x;
            const float gap = top.position.y - (feetBox.position.y + feetBox.size.y);   // > 0 = platform is below the feet
            const float maxGap = std::max(0.f, mp.lastDelta.y) + 2.f;                  // one tick of platform travel + margin
            if (overlapsX && gap >= -1.f && gap <= maxGap)
            {
                player.shape.setPosition({ feetBox.position.x + mp.lastDelta.x, top.position.y - feetBox.size.y });
                player.velocity.y = 0.f;
                player.isGrounded = true;
                break;
            }
        }
    }

    // Trigger the right landing sound (ice vs. snow) when touching down from a fall
    if (!wasGrounded && player.isGrounded && fallSpeed > 150.f)
        PlayLandSound(audio, player.onIce);

    player.isWalking = player.isGrounded && movedHorizontally && !player.isDying;
    player.isDragging = canAct && ((pulledIndex >= 0) || pushedObject);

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

    // 6. Falling off the world respawns immediately. Touching spikes / crystals / the
    //    ice wave / the beast costs 1 HP, with knockback and a short invincibility window.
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

    if (player.shape.getPosition().y > DeathY)
    {
        PlayHitSound(audio);
        RespawnPlayer(player, env);
    }
    else if (TouchesDeadlyEnvironment(env, pBox))
    {
        HurtPlayer(player, audio, hitIceHazard);
    }
}