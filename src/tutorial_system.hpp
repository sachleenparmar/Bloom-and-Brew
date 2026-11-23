#pragma once

#include <array>

#include "common.hpp"
#include "components.hpp"

class TutorialSystem{
    public:
        void start();
        void next();
        void back();
        void skip();
        void mark_done(); // mark current step done
        bool is_done() const;  // if current step is done
        bool ready_to_advance(float elapsed_ms); // timer to next step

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

        // Checks:
        bool rock_placed = false;
        bool hidden_seed_collected = false;
        bool open_inventory = false;
        bool seed_plant = false;
        Entity planted_seed{0};
        bool harvested = false;
        bool crafted = false;
        bool shoo_eater = false;
        bool sleep_digger = false;
        void reset_checks();
        int elements_grown(GrowthStage at_least) const;
        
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

        std::array<bool, 12> done = {};
        float advance_timer_ms = 0.f;
        bool active = false;
        int step_index = 0;
        TutorialPhase phase = TutorialPhase::INSTRUCTION;

        float ADVANCE_TIMER_MS = 1300.f; // time it takes to advance to next step
};