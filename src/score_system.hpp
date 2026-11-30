#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"

// points for each thing
const int SPROUT_SCORE = 1;
const int BUD_SCORE = 3;
const int MATURE_SCORE = 5;
const int ALL_COLOURS_BONUS = 20; // at least one mature flower of every colour
const int DEBRIS_SCORE = 1;       // each obstacle broken 
const int SHOO_SCORE = 1;         // each time slime is shooed away
const int SLEEP_SCORE = 1;        // each time an obstacle creator is put to sleep
const int FLOWER_LOST_SCORE = -2; // each flower eaten by a slime

class ScoreSystem
{
public:
	void reset();

	// count the flowers in the garden, skip the flower the player is holding
	void count_flowers(bool is_holding_object, Entity held_object);
	void count_decorations(bool is_holding_object, Entity held_object);

	// int flower_score() const;
	// int colour_bonus() const;
	// int debris_score() const;
	// int shoo_score() const;
	// int sleep_score() const;
	// int flower_lost_score() const;

	int flower_rating() const;
	int element_variety_rating() const;
	int decoration_rating() const;
	int decoration_variety_rating() const;

	float total_score() const;
	std::string evaluation_grade() const;

	// counted at the end of the game
	int sprouts = 0;
	int buds = 0;
	int matures = 0;
	int blue = 0; // mature flowers per colour
	int red = 0;
	int yellow = 0;
	int white = 0;

	// counted during the game
	int debris_broken = 0;
	int eaters_shooed = 0;
	int creators_slept = 0;
	int flowers_lost = 0;

	// decoration
	float decoration_count = 0;
	int decoration_variety_count = 0;
};
