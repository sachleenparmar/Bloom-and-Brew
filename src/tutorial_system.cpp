#include "tutorial_system.hpp"

static const int STEP_COUNT = 12;

void TutorialSystem::start()
{
    step_index = 0;
    active = true;
}

void TutorialSystem::next()
{
    if (!active) return;
    if (step_index >= STEP_COUNT - 1){
        skip();
        return;
    } else {
        step_index++;
    }
}
    

void TutorialSystem::skip()
{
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

TEXTURE_ASSET_ID TutorialSystem::current_texture() const
{
    return tutorial_textures[current_step_index()];
}
