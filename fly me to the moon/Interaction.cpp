#include "Interaction.h"
#include "src/UI/SpeechBox.h"
#include <cmath>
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
        // F while the letters still appear shows the whole line first
        if (dlg.index >= 0 && dlg.index < static_cast<int>(env.dialogues.size()) && dlg.line < env.dialogues[dlg.index].lines.size() &&
            dlg.time < SpeechTypingTime(env.dialogues[dlg.index].lines[dlg.line]))
        {
            dlg.time = 60.f;
            return;
        }
        ++dlg.line;
        dlg.time = 0.f;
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
        dlg.time = 0.f;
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

// The ice or crate he could pull from where he stands, if any
static bool IsNextToPullable(const Player& player, const LevelEnvironment& env)
{
    sf::FloatRect reach = player.shape.getGlobalBounds();
    reach.position.x -= 14.f;
    reach.size.x += 28.f;
    for (int i = 0; i < static_cast<int>(env.pushables.size()); ++i)
    {
        const PushableObject& o = env.pushables[i];
        if (!o.canPull || std::abs(o.position.x - o.startPos.x) > 70.f) continue;   // pulled already: he knows
        sf::FloatRect box = o.getBounds();
        if (reach.position.y + reach.size.y > box.position.y + 4.f && reach.findIntersection(box)) return true;
    }
    return false;
}

void DrawInteractionUI(sf::RenderTarget& target, const Player& player, const LevelEnvironment& env, const DialogueState& dlg)
{
    // Screen space: the world view (camera) is left behind.
    target.setView(target.getDefaultView());
    const float screenH = static_cast<float>(target.getSize().y);

    if (dlg.active && dlg.index >= 0 && dlg.index < static_cast<int>(env.dialogues.size()) &&
        dlg.line < env.dialogues[dlg.index].lines.size())
    {
        DrawSpeechBox(target, env.dialogues[dlg.index].lines[dlg.line], dlg.time, 1.f, screenH - 8.f, true);
        return;
    }
    if (player.isDying) return;

    // Keys that do something here
    if (IsNextToPullable(player, env))
        DrawKeyHint(target, "E", player.isPushingOrPulling ? "PULL!" : "HOLD, AND WALK AWAY TO PULL", screenH - 62.f, env.time);
    else if (IsNearInteractable(player, env))
        DrawKeyHint(target, "F", "TALK", screenH - 62.f, env.time);
}
