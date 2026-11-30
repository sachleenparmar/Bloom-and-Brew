#include "day_night_system.hpp"

void DayNightSystem::step(float elapsed_ms)
{
	if (is_night)
		elapsed_ms *= 1.2f;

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
