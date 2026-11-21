#include "cutscene_scripts.hpp"
#include "tiny_ecs_registry.hpp"

Cutscene crow_visit_script(Entity crow, vec2 player_pos, vec2 perch, float perch_h,
                           const std::vector<std::string> &lines)
{
	Cutscene s;
	s.lock_input(true)
		.camera_to((player_pos + perch) * 0.5f, 800.f)
		.call([crow] { Animation &a = registry.animations.get(crow); a.current_segment = 1; a.play = true; })
		.move(crow, perch, perch_h, 1200.f)
		.call([crow] { Animation &a = registry.animations.get(crow); a.current_segment = 0; });
	for (const std::string &line : lines)
		s.say(line);
	s.call([crow] { Animation &a = registry.animations.get(crow); a.current_segment = 1; a.play = true; })
		.move(crow, perch + vec2(800.f, 100.f), 500.f, 1000.f)
		.call([crow] { Animation &a = registry.animations.get(crow); a.current_segment = 0; })
		.call([crow] { registry.remove_all_components_of(crow); })
		.camera_to_player(800.f)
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