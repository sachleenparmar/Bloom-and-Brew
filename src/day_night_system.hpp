#pragma once

#include "common.hpp"

const float DAY_NIGHT_SWITCH_MS = 30000.f; // day and night length
const float DAY_START_TIME = 0.2f; // new game starts this far into the day, 0 = sunrise, 1 = sunset

class DayNightSystem
{
public:
	void step(float elapsed_ms);

	//back to the start of the day
	void reset();

	float timer_ms = 0.f; // time since the current day or night started
	bool is_night = false;
};
