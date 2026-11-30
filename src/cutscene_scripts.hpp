#pragma once
#include <string>
#include <vector>
#include "cutscene_system.hpp"
#include "progress_flags.hpp"
#include "tutorial_system.hpp"
#include "biome_system.hpp"

extern Mix_Chunk *crow_fly_in_sound;
extern Mix_Chunk *crow_fly_out_sound;
extern Mix_Chunk *rune_burst_sound;
extern Mix_Chunk *seed_toss_sound;

Cutscene crow_visit_script(Entity crow, vec2 player_pos, vec2 perch, float perch_h,
                            const std::vector<std::string> &lines,
                            std::function<void()> release_letter = {},
                            std::function<bool()> is_letter_landed = {},
                            std::function<void()> open_letter = {},
                            std::function<bool()> is_letter_closed = {},
                            const std::vector<std::string> &before_letter = {},
                            bool first_visit = false,
                            bool robbed = false);

Cutscene tutorial_intro_script(Entity crow, vec2 player_pos, vec2 perch, float perch_h, Mix_Chunk *caw);

void tutorial_main_script(Cutscene &s, Entity crow, TutorialSystem &tutorial,
                          const std::vector<Entity> &seeds, vec2 drop, std::function<void(int)> set_layers);

Cutscene tutorial_finale_script(Entity crow, vec2 player_pos, vec2 flee_to,
                                std::function<void()> steal_seeds, Mix_Chunk *steal_sound);

void altar_burst_script(Cutscene &s, RenderSystem *renderer, TutorialSystem &tutorial, Mix_Chunk *shake_sound);
Cutscene biome_tour_script(RenderSystem *renderer, std::array<float, (int)Biome::COUNT> &biome_fog,
                           std::array<float, (int)Biome::COUNT> &lock_closing,
                           const std::array<Mix_Chunk *, 4> &fog_sounds);

std::vector<std::string> crow_lines(ProgressFlag which);

std::vector<std::string> crow_first_visit_lines(bool robbed);

Cutscene enemy_tip_script(Entity crow, vec2 player_pos, std::optional<vec2> look_at,
                          const std::vector<std::string> &lines, std::function<void()> unequip);

Cutscene biome_unlock_script(Biome biome, float &fog, float &lock_anim);

void crow_arrive(Cutscene &s, Entity crow, vec2 perch, float perch_h);
void crow_leave(Cutscene &s, Entity crow, vec2 to);

const float CROW_HEAD_H = 80.; 

void crow_arrive_on_head(Cutscene &s, Entity crow, vec2 player_pos);