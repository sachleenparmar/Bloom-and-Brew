#pragma once

#include <array>

#include "common.hpp"
#include "components.hpp"

class TutorialSystem{
    public:
        void start();
        void next();
        void skip();

        // Getters
        bool is_active() const;
        int current_step_index() const;
        bool is_showing_instruction() const;
        bool is_practicing() const;

        TEXTURE_ASSET_ID current_texture() const;
        TEXTURE_ASSET_ID current_goal_texture() const;

        // Setters
        void begin_practice();
        void show_instruction();
        
    private:
        enum class TutorialPhase{
            INSTRUCTION,
            PRACTICE
        };

        const std::array<TEXTURE_ASSET_ID, 12> tutorial_textures = {
            TEXTURE_ASSET_ID::TUTORIAL_MOVE,
            TEXTURE_ASSET_ID::TUTORIAL_ROCK,
            TEXTURE_ASSET_ID::TUTORIAL_SEED_REVEAL,
            TEXTURE_ASSET_ID::TUTORIAL_INVENTORY,
            TEXTURE_ASSET_ID::TUTORIAL_SEED_PLANT,
            TEXTURE_ASSET_ID::TUTORIAL_ELEMENT_MATCHING,
            TEXTURE_ASSET_ID::TUTORIAL_POTION_THROWING,
            TEXTURE_ASSET_ID::TUTORIAL_GROWTH_STAGE,
            TEXTURE_ASSET_ID::TUTORIAL_HARVESTING,
            TEXTURE_ASSET_ID::TUTORIAL_CRAFTING_POTION,
            TEXTURE_ASSET_ID::TUTORIAL_ENEMIES,
            TEXTURE_ASSET_ID::TUTORIAL_GOAL,
        };

        const std::array<TEXTURE_ASSET_ID, 12> tutorial_goal_textures = {
            TEXTURE_ASSET_ID::TUTORIAL_GOAL_MOVE,
            TEXTURE_ASSET_ID::TUTORIAL_GOAL_ROCK,
            TEXTURE_ASSET_ID::TUTORIAL_GOAL_SEED_REVEAL,
            TEXTURE_ASSET_ID::TUTORIAL_GOAL_INVENTORY,
            TEXTURE_ASSET_ID::TUTORIAL_GOAL_SEED_PLANT,
            TEXTURE_ASSET_ID::TUTORIAL_GOAL_ELEMENT_MATCHING,
            TEXTURE_ASSET_ID::TUTORIAL_GOAL_POTION_THROWING,
            TEXTURE_ASSET_ID::TUTORIAL_GOAL_GROWTH_STAGE,
            TEXTURE_ASSET_ID::TUTORIAL_GOAL_HARVESTING,
            TEXTURE_ASSET_ID::TUTORIAL_GOAL_CRAFTING_POTION,
            TEXTURE_ASSET_ID::TUTORIAL_GOAL_ENEMIES,
            TEXTURE_ASSET_ID::TUTORIAL_GOAL_START,
        };

        bool active = false;
        int step_index = 0;
        TutorialPhase phase = TutorialPhase::INSTRUCTION;
};