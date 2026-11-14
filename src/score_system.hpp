#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"

class ScoreSystem
{
public:
	void calculate(bool is_holding_object, Entity held_object);

	// mature flowers per colour
	int blue = 0;
	int red = 0;
	int yellow = 0;
	int white = 0;

	int flowers = 0;  // total mature flowers
	int elements = 0; // how many different colours
	int debris = 0;   // MAYBE CAN USE LATER BUT RIGHT NOW IGNORED
	int score = 0;
};
