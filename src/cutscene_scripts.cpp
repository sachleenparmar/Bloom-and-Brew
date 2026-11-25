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

Cutscene tutorial_intro_script(Entity crow, vec2 player_pos, vec2 perch, float perch_h, Mix_Chunk *caw)
{
	const vec3 fog = FOG_WALL_COLOUR;
	Cutscene s;
	s.lock_input(true)
		.fade(fog, 1.f, 0.f).with().zoom_to(6.f, 0.f)
		.wait(800.f)
		.sound(caw, 20).with().fade(fog, 0.6f, 3000.f).with().zoom_to(4.f, 3000.f)//caw 1, far away
		.sound(caw, 55).with().fade(fog, 0.3f, 2400.f).with().zoom_to(3.f, 2400.f)//caw 2
		.sound(caw, 90).with().fade(fog, 0.1f, 2000.f).with().zoom_to(2.f, 2000.f)//caw 3
		.wait(400.f)
		.sound(caw, MIX_MAX_VOLUME).with().fade(fog, 0.f, 0.f).with().zoom_to(1.f, 0.f)//CAW, sudden cut
		.say("CAW! Wake up!")
		.camera_to((player_pos + perch) * 0.5f, 600.f).with();
	crow_arrive(s, crow, perch, perch_h);
	s.say("FINALLY.")
		.say("Listen, I'm gonna need some help over here, bud.")
		.camera_to_player(600.f)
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
	case ProgressFlag::TUTORIAL_DONE:
	case ProgressFlag::COUNT:
		break;
	}
	return {};
}

void tutorial_main_script(Cutscene &s, Entity crow, TutorialSystem &tutorial,
                           std::function<void()> give_seeds, std::function<void(int)> set_layers)
{
	s.lock_input(true)
		.say("Here, take this BLUE seed.")
		.say("Plant it. Go on.")
		.call([&tutorial] { tutorial.seed_plant = false; })
		.lock_input(false)
		.wait_until([&tutorial] { return tutorial.seed_plant; })
		.lock_input(true)
		.say("Wow. A seed. In dirt. Groundbreaking.")
		.say("Now throw a WATER potion on it. Hold SHIFT to pick one.")
		.lock_input(false)
		.wait_until([&tutorial] {//was case 6
			if (!registry.flowers.has(tutorial.planted_seed))
				return false;
			const GrowthStage stage = registry.flowers.get(tutorial.planted_seed).stage;
			return stage == GrowthStage::BUD || stage == GrowthStage::MATURE;
		})
		.call([set_layers] { set_layers(2); })
		.lock_input(true)
		.say("It's GROWING. Took you long enough.")
		.say("WATER flowers drink water (the blue element). Shocking, I know.")
		.say("There are three more kinds. FIRE, LIGHTNING, ICE.")
		.call(give_seeds)
		.say("Here. One of each. Grow them ALL.")
		.say("...for reasons. Totally normal reasons. CAW.")
		.lock_input(false)
		.wait_until([&tutorial] { return tutorial.elements_grown(GrowthStage::SPROUT)>= 4; })
		.call([set_layers] { set_layers(3); })//full song for the payoff
		.wait_until([&tutorial] { return tutorial.elements_grown(GrowthStage::MATURE) >= 4; })
		.lock_input(true)
		.say("PERFECT. Hehehe.")
		.say("I mean. Good job. Bud.")
		.lock_input(false);
}

void crow_arrive(Cutscene &s, Entity crow, vec2 perch, float perch_h)
{
	const vec2 start = registry.motions.get(crow).position;
	const float dir = (perch.x > start.x) ? 1.f : -1.f;
	s.anim(crow, CROW_ANIM_FLY).with()
		.move_curve(crow, perch, perch_h, 2000.f,
			{200.f * dir, -200.f, 0.f},
			{-200.f * dir, 0.f, 200.f})
		.anim(crow, CROW_ANIM_PERCH);
}

void crow_leave(Cutscene &s, Entity crow, vec2 to)
{
	s.anim(crow, CROW_ANIM_FLY).with()
		.move_curve(crow, to, 500.f, 2000.f,
			{0.f, 0.f, 150.f},
			{0.f, 0.f, -200.f});
}