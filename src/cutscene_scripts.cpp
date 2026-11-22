#include "cutscene_scripts.hpp"
#include "tiny_ecs_registry.hpp"
#include "world_init.hpp"

Cutscene crow_visit_script(Entity crow, vec2 player_pos, vec2 perch, float perch_h,
                           const std::vector<std::string> &lines)
{
	const vec2 away = registry.motions.get(crow).position;
	const float dir = (away.x > perch.x) ? 1.f : -1.f;
	Cutscene s;
	s.lock_input(true)
		.camera_to((player_pos + perch) * 0.5f, 800.f).with()
		.anim(crow, CROW_ANIM_FLY).with()
		.move(crow, perch, perch_h, 1200.f)
		.anim(crow, CROW_ANIM_PERCH);
	for (const std::string &line : lines)
		s.say(line);
	s.anim(crow, CROW_ANIM_FLY).with()
		.move(crow, away + vec2(800.f * dir, 100.f), 500.f, 1000.f).with()
		.camera_to_player(800.f)
		.call([crow] { registry.remove_all_components_of(crow); })
		.lock_input(false);
	return s;
}

std::vector<std::string> crow_lines(ProgressFlag which)
{
	switch (which)
	{
	case ProgressFlag::RAIN_TUTORIAL:
		return {"CAW! WATER!", "Way to RAIN on my parade, my feathers are all wet now -_-","Anyway, BLUE SEEDS give double on rainy days.", "The ground is SLIPPERY too, try not to fall on your face too much HAHAHAHA","later loser, CAW!"};
	case ProgressFlag::COUNT:
		break;
	}
	return {};
}