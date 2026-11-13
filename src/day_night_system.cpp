#include "day_night_system.hpp"

void DayNightSystem::step(float elapsed_ms)
{
	timer_ms += elapsed_ms;
	if (timer_ms >= DAY_NIGHT_SWITCH_MS)
	{
		timer_ms -= DAY_NIGHT_SWITCH_MS;
		is_night = !is_night;
	}
}

void DayNightSystem::reset()
{
	timer_ms = DAY_START_TIME * DAY_NIGHT_SWITCH_MS;
	is_night = false;
}
