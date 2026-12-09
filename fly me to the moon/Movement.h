#pragma once
#include <SFML/Graphics.hpp>
#include "Environment.h"

struct Player
{
    sf::RectangleShape shape;
    sf::Vector2f velocity{ 0.f, 0.f };
    float moveSpeed = 300.f;
    float jumpForce = -550.f;
    float gravity = 1500.f;
    bool isGrounded = false;
};

void InitPlayer(Player& player, sf::Vector2f spawnPos);
void UpdatePlayer(Player& player, LevelEnvironment& env, float dt);
