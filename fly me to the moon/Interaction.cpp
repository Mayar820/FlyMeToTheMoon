#include "Interaction.h"
#include <string>

constexpr float InteractReach = 20.f;   // how far outside an object's box the player can still use it

// Grow a rectangle on all sides so the "near" area is bigger than the object itself.
static sf::FloatRect Grow(const sf::FloatRect& r, float m)
{
    return sf::FloatRect({ r.position.x - m, r.position.y - m }, { r.size.x + 2.f * m, r.size.y + 2.f * m });
}

static bool Near(const sf::FloatRect& playerBox, const sf::FloatRect& zone)
{
    return playerBox.findIntersection(zone).has_value();
}

void HandleInteract(const Player& player, LevelEnvironment& env, DialogueState& dlg)
{
    // 1) A dialogue is open: F moves to the next line, then closes it.
    if (dlg.active)
    {
        ++dlg.line;
        if (dlg.index < 0 || dlg.index >= static_cast<int>(env.dialogues.size()) ||
            dlg.line >= env.dialogues[dlg.index].lines.size())
        {
            dlg = DialogueState{};
        }
        return;
    }

    const sf::FloatRect pBox = player.shape.getGlobalBounds();

    // 2) Levers: toggle, then set every gate with the matching id to the lever's state.
    for (Lever& lv : env.levers)
    {
        if (!Near(pBox, Grow(lv.getBounds(), InteractReach))) continue;
        lv.isOn = !lv.isOn;
        for (Gate& g : env.gates)
            if (g.id == lv.targetId)
                g.isOpen = lv.isOn;
        return;
    }

    // 3) Ship parts: collect once. (The environment also auto-collects on touch;
    //    this gives the F interaction the same result.)
    for (ShipPart& sp : env.parts)
    {
        if (sp.collected || !Near(pBox, Grow(sp.getBounds(), InteractReach))) continue;
        sp.collected = true;
        return;
    }

    // 4) Dialogue zones: open the first one we are standing in.
    for (int i = 0; i < static_cast<int>(env.dialogues.size()); ++i)
    {
        if (env.dialogues[i].lines.empty() || !Near(pBox, env.dialogues[i].zone)) continue;
        dlg.active = true;
        dlg.index = i;
        dlg.line = 0;
        return;
    }
}

bool IsNearInteractable(const Player& player, const LevelEnvironment& env)
{
    const sf::FloatRect pBox = player.shape.getGlobalBounds();

    for (const Lever& lv : env.levers)
        if (Near(pBox, Grow(lv.getBounds(), InteractReach))) return true;
    for (const ShipPart& sp : env.parts)
        if (!sp.collected && Near(pBox, Grow(sp.getBounds(), InteractReach))) return true;
    for (const DialogueTrigger& d : env.dialogues)
        if (!d.lines.empty() && Near(pBox, d.zone)) return true;
    return false;
}

void DrawInteractionUI(sf::RenderTarget& target, const sf::Font& font, const Player& player,
    const LevelEnvironment& env, const DialogueState& dlg)
{
    // Screen space: the world view (camera) is left behind.
    target.setView(target.getDefaultView());

    const sf::Vector2u size = target.getSize();
    const float screenW = static_cast<float>(size.x);
    const float screenH = static_cast<float>(size.y);

    // ---- HP readout, below the top-left part slots of the HUD ----
    sf::Text hpText(font, "HP: " + std::to_string(player.hp) + "/" + std::to_string(player.maxHp), 20);
    hpText.setPosition({ 20.f, 98.f });
    hpText.setFillColor(sf::Color::White);
    hpText.setOutlineThickness(2.f);
    hpText.setOutlineColor(sf::Color::Black);
    target.draw(hpText);

    // ---- Dialogue box (bottom) ----
    if (dlg.active && dlg.index >= 0 && dlg.index < static_cast<int>(env.dialogues.size()) &&
        dlg.line < env.dialogues[dlg.index].lines.size())
    {
        const float boxW = screenW - 80.f;
        const float boxH = 110.f;
        sf::RectangleShape box({ boxW, boxH });
        box.setPosition({ 40.f, screenH - boxH - 40.f });
        box.setFillColor(sf::Color(10, 15, 35, 225));
        box.setOutlineThickness(3.f);
        box.setOutlineColor(sf::Color(140, 220, 250));
        target.draw(box);

        sf::Text line(font, env.dialogues[dlg.index].lines[dlg.line], 22);
        line.setPosition({ 60.f, screenH - boxH - 18.f });
        line.setFillColor(sf::Color::White);
        target.draw(line);

        sf::Text hint(font, "[F] continue", 16);
        hint.setPosition({ screenW - 160.f, screenH - 65.f });
        hint.setFillColor(sf::Color(160, 170, 190));
        target.draw(hint);
        return;
    }

    // ---- "Press F" prompt (only when something is in reach) ----
    if (IsNearInteractable(player, env))
    {
        sf::Text prompt(font, "Press F", 22);
        const sf::FloatRect tb = prompt.getLocalBounds();
        prompt.setPosition({ screenW / 2.f - tb.size.x / 2.f, screenH - 72.f });
        prompt.setFillColor(sf::Color(255, 240, 150));
        prompt.setOutlineThickness(2.f);
        prompt.setOutlineColor(sf::Color::Black);
        target.draw(prompt);
    }
}
