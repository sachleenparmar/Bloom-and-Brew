#include "tutorial_system.hpp"
#include "tiny_ecs_registry.hpp"

static const int STEP_COUNT = 12;

void TutorialSystem::start()
{
    done.fill(false);
    advance_timer_ms = 0.f;
    step_index = 0;
    active = true;
    phase = TutorialPhase::INSTRUCTION;
}

void TutorialSystem::next()
{
    if (!active) {
        return;
    }
    advance_timer_ms = 0.f;
    if (step_index >= STEP_COUNT - 1){
        skip();
        return;
    } else {
        step_index++;
    }
}

void TutorialSystem::back()
{
    if (!active || step_index == 0) {
        return;
    }

    advance_timer_ms = 0.f;
    --step_index;
}

void TutorialSystem::skip()
{
    advance_timer_ms = 0.f;
    active = false;
}

bool TutorialSystem::is_active() const
{
    return active;
}

int TutorialSystem::current_step_index() const
{
    return step_index;
}

bool TutorialSystem::is_showing_instruction() const
{
    return active && (phase == TutorialPhase::INSTRUCTION);
}

bool TutorialSystem::is_practicing() const
{
    return active && (phase == TutorialPhase::PRACTICE);
}

TEXTURE_ASSET_ID TutorialSystem::current_texture() const
{
    return tutorial_textures[current_step_index()];
}

TEXTURE_ASSET_ID TutorialSystem::current_goal_texture() const
{
    return tutorial_goal_textures[current_step_index()];
}

void TutorialSystem::begin_practice()
{
    phase = TutorialPhase::PRACTICE;
}

void TutorialSystem::show_instruction()
{
    phase = TutorialPhase::INSTRUCTION;
}

void TutorialSystem::mark_done()
{
    if (!active || done[step_index]) {
        return;
    } else {
        done[step_index] = true;
        advance_timer_ms = ADVANCE_TIMER_MS;
    }
}

bool TutorialSystem::is_done() const
{
    return done[step_index];
}

bool TutorialSystem::ready_to_advance(float elapsed_ms)
{
    if (!active || advance_timer_ms <= 0.f) {
        return false;
    } else {
        advance_timer_ms -= elapsed_ms;
        return advance_timer_ms <= 0.f;
    }
}

void TutorialSystem::reset_checks()
{
    rock_placed = false;
    hidden_seed_collected = false;
    open_inventory = false;
    seed_plant = false;
    planted_seed = Entity{0};
    harvested = false;
    crafted = false;
    shoo_eater = false;
    sleep_digger = false;
}

int TutorialSystem::elements_grown(GrowthStage at_least) const
{
    bool grown[4] = {false, false, false, false};
    const Element elements[4] = {Element::WATER, Element::FIRE, Element::LIGHTNING, Element::ICE};

    for (const Flower &flower : registry.flowers.components)
    {
        if (flower.stage < at_least)
            continue;
        for (int i = 0; i < 4; i++)
            if (flower.required_element == elements[i])
                grown[i] = true;
    }

    int count = 0;
    for (bool g : grown)
        if (g)
            count++;
    return count;
}