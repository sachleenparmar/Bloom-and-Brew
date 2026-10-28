#pragma once

#include "common.hpp"

class TutorialSystem{
    public:
        void start();
        void next();
        void skip();

        bool is_active() const;
        int current_step_index() const;
    private:
        bool active = false;
        int step_index = 0;
};