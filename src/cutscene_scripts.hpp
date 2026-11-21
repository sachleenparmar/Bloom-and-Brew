#pragma once
#include <string>
#include <vector>
#include "cutscene_system.hpp"
#include "progress_flags.hpp"

Cutscene crow_visit_script(Entity crow, vec2 player_pos, vec2 perch, float perch_h,
                           const std::vector<std::string> &lines);

std::vector<std::string> crow_lines(ProgressFlag which);