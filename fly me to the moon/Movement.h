#pragma once
#include <SFML/Graphics.hpp>
#include "Environment.h"
#include "Audio.h"

constexpr float PlayerDeathTime = 0.8f;   // seconds the death animation plays before respawning

struct Player
{
    sf::RectangleShape shape;
    sf::Vector2f velocity{ 0.f, 0.f };
    float moveSpeed = 300.f;
    float jumpForce = -550.f;
    float gravity = 1500.f;
    bool isGrounded = false;
    bool isWalking = false;
    bool isDragging = false; // Set to true when push/pull physics are added
    bool onIce = false;      // Tracks whether the player is standing on ice or snow

    bool isPushingOrPulling = false;

    // ---- Animation / interaction state (ported from the animation branch) ----
    float facing = 1.f;
    int   hp = 1;                            // one hit and he is back at the last lantern
    int   maxHp = 1;
    float invulnTimer = 0.f;                 // seconds of invincibility (also drives the flash)
    float stunTimer = 0.f;                   // input is ignored briefly after a hit so knockback works
    bool  isDying = false;                   // playing the death animation, respawn when deathTimer ends
    float deathTimer = 0.f;
    bool  inputLocked = false;               // true while a dialogue is open

    
};

void InitPlayer(Player& player, sf::Vector2f spawnPos);
void UpdatePlayer(Player& player, LevelEnvironment& env, GameAudio& audio, float dt);
