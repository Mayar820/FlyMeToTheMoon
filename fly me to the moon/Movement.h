#pragma once
#include <SFML/Graphics.hpp>
#include "Environment.h"
#include "Audio.h"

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
};

void InitPlayer(Player& player, sf::Vector2f spawnPos);
void UpdatePlayer(Player& player, LevelEnvironment& env, GameAudio& audio, float dt);
