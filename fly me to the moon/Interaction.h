#pragma once
#include <SFML/Graphics.hpp>
#include "Environment.h"
#include "Movement.h"

// Interact key is F (E is already the grab key in Movement.cpp).

// Which dialogue is open right now (index into env.dialogues) and which line it is on.
struct DialogueState
{
    bool   active = false;
    int    index = -1;
    size_t line = 0;
    float  time = 0.f;       // seconds since this line opened (letters appear one by one)
};

// Call once each time F is PRESSED (from the event loop, not isKeyPressed):
//  - dialogue open     -> advance to the next line / close it
//  - lever in range    -> toggle it and open/close the matching gate
//  - ship part in range-> collect it
//  - dialogue zone     -> open the dialogue
void HandleInteract(const Player& player, LevelEnvironment& env, DialogueState& dlg);

// True if something interactable (unused part, lever, dialogue zone) is within reach.
bool IsNearInteractable(const Player& player, const LevelEnvironment& env);

// Draws the key prompts (F = talk, E = pull) and the dialogue box in screen space.
// Switches the target to its default view, so call it AFTER the world has been drawn.
void DrawInteractionUI(sf::RenderTarget& target, const Player& player, const LevelEnvironment& env, const DialogueState& dlg);
