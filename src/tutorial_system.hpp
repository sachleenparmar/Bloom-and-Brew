#pragma once

#include <array>

#include "common.hpp"
#include "components.hpp"

class TutorialSystem{
    public:
        void start();
        void next();
        void skip();

        bool is_active() const;
        int current_step_index() const;

        TEXTURE_ASSET_ID current_texture() const;
    private:
        const std::array<TEXTURE_ASSET_ID, 12> tutorial_textures = {
            TEXTURE_ASSET_ID::TUTORIAL_MOVE,
            TEXTURE_ASSET_ID::TUTORIAL_ROCK,
            TEXTURE_ASSET_ID::TUTORIAL_MOVE,
            TEXTURE_ASSET_ID::TUTORIAL_MOVE,
            TEXTURE_ASSET_ID::TUTORIAL_MOVE,
            TEXTURE_ASSET_ID::TUTORIAL_MOVE,
            TEXTURE_ASSET_ID::TUTORIAL_MOVE,
            TEXTURE_ASSET_ID::TUTORIAL_MOVE,
            TEXTURE_ASSET_ID::TUTORIAL_MOVE,
            TEXTURE_ASSET_ID::TUTORIAL_MOVE,
            TEXTURE_ASSET_ID::TUTORIAL_MOVE,
            TEXTURE_ASSET_ID::TUTORIAL_MOVE,
        };

        bool active = false;
        int step_index = 0;
};