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
};

// Call once each time F is PRESSED (from the event loop, not isKeyPressed):
//  - dialogue open     -> advance to the next line / close it
//  - lever in range    -> toggle it and open/close the matching gate
//  - ship part in range-> collect it
//  - dialogue zone     -> open the dialogue
void HandleInteract(const Player& player, LevelEnvironment& env, DialogueState& dlg);

// True if something interactable (unused part, lever, dialogue zone) is within reach.
bool IsNearInteractable(const Player& player, const LevelEnvironment& env);

// Draws the "Press F" prompt, the dialogue box and a small HP readout in screen space.
// Switches the target to its default view, so call it AFTER the world has been drawn.
void DrawInteractionUI(sf::RenderTarget& target, const sf::Font& font, const Player& player,
    const LevelEnvironment& env, const DialogueState& dlg);
