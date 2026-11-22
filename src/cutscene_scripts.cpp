#include "cutscene_scripts.hpp"
#include "tiny_ecs_registry.hpp"
#include "world_init.hpp"

Cutscene crow_visit_script(Entity crow, vec2 player_pos, vec2 perch, float perch_h,
                           const std::vector<std::string> &lines)
{
	const vec2 away = registry.motions.get(crow).position;
	const vec2 leave_to = vec2(perch.x + (perch.x - away.x), away.y);
	Cutscene s;
	s.lock_input(true)
		.camera_to((player_pos + perch) * 0.5f, 800.f).with();//groups with the arrival
	crow_arrive(s, crow, perch, perch_h);
	for (const std::string &line : lines)
		s.say(line);
	crow_leave(s, crow, leave_to);
	s.with().camera_to_player(800.f)//groups with the fly-away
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
	case ProgressFlag::WIND_TUTORIAL:
		return {"CAW! WIND!", "You wouldn't BELIEVE how hard it was to fly here","currently WHITE SEEDS give double on windy days","(if the developers forget to add more weather like snow)", "Good luck AIMING your potion thingies in THIS wretched gusts :P","later tater, CAW!"};
	case ProgressFlag::WEATHER_3_TUTORIAL:
		return {"CAW! oh god its so WAAARM", "Did you know birds can't sweat? I'm cooking like a roast turkey over here JEEZ","Oh well, YELLOW SEEDS give double on sunny days.", "Don't get used to it, developers plan on changing this to be the norm","(hopefully)","CAW! ;)"};
	case ProgressFlag::COUNT:
		break;
	}
	return {};
}

void crow_arrive(Cutscene &s, Entity crow, vec2 perch, float perch_h)
{
	s.anim(crow, CROW_ANIM_FLY).with()
		.move(crow, perch, perch_h, 1200.f)
		.anim(crow, CROW_ANIM_PERCH);
}

void crow_leave(Cutscene &s, Entity crow, vec2 to)
{
	s.anim(crow, CROW_ANIM_FLY).with()
		.move(crow, to, 500.f, 1000.f);
}