#pragma once
#include <string>
#include <vector>
#include "cutscene_system.hpp"
#include "progress_flags.hpp"
#include "tutorial_system.hpp"

Cutscene crow_visit_script(Entity crow, vec2 player_pos, vec2 perch, float perch_h,
                            const std::vector<std::string> &lines,
                            std::function<void()> release_letter = {},
                            std::function<bool()> is_letter_landed = {},
                            std::function<void()> open_letter = {},
                            std::function<bool()> is_letter_closed = {});

Cutscene tutorial_intro_script(Entity crow, vec2 player_pos, vec2 perch, float perch_h, Mix_Chunk *caw);

void tutorial_main_script(Cutscene &s, Entity crow, TutorialSystem &tutorial,
                          const std::vector<Entity> &seeds, vec2 drop, std::function<void(int)> set_layers);

Cutscene tutorial_finale_script(Entity crow, vec2 player_pos, vec2 flee_to,
                                std::function<void()> steal_seeds, Mix_Chunk *steal_sound);

std::vector<std::string> crow_lines(ProgressFlag which);

void crow_arrive(Cutscene &s, Entity crow, vec2 perch, float perch_h);
void crow_leave(Cutscene &s, Entity crow, vec2 to);

const float CROW_HEAD_H = 80.; 

void crow_arrive_on_head(Cutscene &s, Entity crow, vec2 player_pos);