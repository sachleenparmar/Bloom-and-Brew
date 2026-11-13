#pragma once

#include "common.hpp"

const float DAY_NIGHT_SWITCH_MS = 30000.f; // day and night length

class DayNightSystem
{
public:
	void step(float elapsed_ms);

	//back to the start of the day
	void reset();

	float timer_ms = 0.f; // time since the current day or night started
	bool is_night = false;
};
