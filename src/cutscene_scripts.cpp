#include "cutscene_scripts.hpp"
#include "tiny_ecs_registry.hpp"
#include "world_init.hpp"

Cutscene crow_visit_script(Entity crow, vec2 player_pos, vec2 perch, float perch_h,
                           const std::vector<std::string> &lines,
							std::function<void()> release_letter, std::function<bool()> is_letter_landed,
							std::function<void()> open_letter, std::function<bool()> is_letter_closed)
{
	const vec2 away = registry.motions.get(crow).position;
	const vec2 leave_to = vec2(perch.x + (perch.x - away.x), away.y);
	Cutscene s;

	s.lock_input(true)
		.camera_to((player_pos + perch) * 0.5f, 800.f).with();//groups with the arrival

	if (release_letter && is_letter_landed){
        const float dir = perch.x > away.x ? 1.f : -1.f;

        const vec2 landing_ground = perch + vec2(0.f, 80.f);
        const vec2 release_ground = landing_ground - vec2(30.f * dir, 0.f);

        // First fly to the release point
        s.anim(crow, CROW_ANIM_FLY).with()
            .move_curve(crow, release_ground, 220.f, 1000.f,
				{150.f * dir, 0.f, 0.f}, {-100.f * dir, 0.f, 50.f})
            .call(release_letter);
    }

	crow_arrive(s, crow, perch, perch_h);
	s.player_face(crow);
	if (is_letter_landed){
		s.wait_until(is_letter_landed);

		if (open_letter && is_letter_closed){
			s.say("CAW! Your evaluation is in that letter. Take a look.")
				.call(open_letter)
				.wait_until(is_letter_closed);
		}
	}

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
		.anim(crow, CROW_ANIM_PERCH)
		.fade(fog, 1.f, 0.f).with().zoom_to(6.f, 0.f)
		.wait(800.f)
		.sound(caw, 1).with().fade(fog, 0.6f, 3000.f).with().zoom_to(4.f, 3000.f)//caw 1, far away
		.sound(caw, 5).with().fade(fog, 0.3f, 2400.f).with().zoom_to(3.f, 2400.f)//caw 2
		.sound(caw, 10).with().fade(fog, 0.1f, 2000.f).with().zoom_to(2.f, 2000.f)//caw 3
		.wait(400.f)
		.sound(caw, 20).with().fade(fog, 0.f, 0.f).with().zoom_to(1.f, 0.f)//CAW, sudden cut
		.say("CAW! Wake up!")
		.call([crow] {
			registry.sortFollows.remove(crow);
			registry.renderRequests.get(crow).layer = RENDER_LAYER::OVERLAY;
		})
		.camera_to((player_pos + perch) * 0.5f, 600.f).with();
	crow_arrive(s, crow, perch, perch_h);
	s.player_face(crow)
		.say("FINALLY.")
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
		return {"CAW! wait wasnt I just here, why did I come back?? (pls fix devs)", "oh god its so WAAARM", "Did you know birds can't sweat? I'm cooking like a roast turkey over here JEEZ","Oh well, YELLOW SEEDS give double on sunny days.", "Don't get used to it, developers plan on changing this to be the norm","(hopefully)","CAW! ;)"};
	case ProgressFlag::TUTORIAL_DONE:
	case ProgressFlag::COUNT:
		break;
	}
	return {};
}

static int mature_flowers()
{
	int count = 0;
	for (const Flower &flower : registry.flowers.components)
		if (flower.stage == GrowthStage::MATURE)
			count++;
	return count;
}

static void crow_toss(Cutscene &s, Entity seed, vec2 land)
{
	s.call([seed] {//appear
		if (registry.fades.has(seed))
			registry.fades.get(seed).alpha = 1.f;
	})
	.move_curve(seed, land, 0.f, 600.f, {0.f, 0.f, 120.f}, {0.f, 0.f, 80.f})
	.call([seed] {//landed, can be picked up now
		if (registry.seeds.has(seed))
			registry.seeds.get(seed).pickup_delay_ms = 300.f;
	});
}

void tutorial_main_script(Cutscene &s, Entity crow, TutorialSystem &tutorial,
                           const std::vector<Entity> &seeds, vec2 drop, std::function<void(int)> set_layers)
{
	//1st seed
	s.lock_input(true)
		.say("Here, take this BLUE seed.")
		.say("Press 1 to hold it. Then plant it on the blue spot, where the sky drips. Go on.");
	crow_toss(s, seeds[0], drop);
	const Entity blue = seeds[0];
	s.lock_input(false)
		.wait_until([blue] { return !registry.seeds.has(blue); })
		.lock_input(true)
		.call([&tutorial] { tutorial.seed_plant = false; })
		.lock_input(false)
		.wait_until([&tutorial] { return tutorial.seed_plant; })
		.lock_input(true)
		.say("Wow. A seed. In dirt. Groundbreaking.")
		.say("Just... wait.")
		.lock_input(false)
		.wait_until([&tutorial] {
			return registry.flowers.has(tutorial.planted_seed) &&
				   registry.flowers.get(tutorial.planted_seed).stage == GrowthStage::MATURE;
		})
		//seeds come from flowers
		.lock_input(true)
		.say("It bloomed. Took you long enough.")
		.say("Grown flowers drop seeds. Go grab them.")
		.call([&tutorial] { tutorial.harvested = false; })
		.lock_input(false)
		.wait_until([&tutorial] { return tutorial.harvested; })
		//primed plot
		.lock_input(true)
		.say("Plant one on the OTHER blue spot.")
		.call([&tutorial] { tutorial.seed_plant = false; })
		.lock_input(false)
		.wait_until([&tutorial] { return tutorial.seed_plant; })
		//crafting
		.lock_input(true)
		.say("See? That ground was already charged. I'm a sucker for free stuff.")
		.say("But the sky doesn't drip over there. You need a potion.")
		.say("C'mere. Click the purple stuff to brew.")
		.call([&tutorial] { tutorial.crafted = false; })
		.lock_input(false)
		.wait_until([&tutorial] { return tutorial.crafted && registry.craftingMenus.entities.empty(); })
		//throwing
		.lock_input(true)
		.say("Now throw it on that bud. Press 5 to grab the potion.")
		.lock_input(false)
		.wait_until([] { return mature_flowers() >= 2; })
		.call([set_layers] { set_layers(2); })
		//other 3
		.lock_input(true)
		.say("...Fine. You're not hopeless.")
		.say("Here. One of each. Same thing, three more times.");
	const float T = ground_tile_size;
	crow_toss(s, seeds[1], drop + vec2(-T, 0.f));
	crow_toss(s, seeds[2], drop);
	crow_toss(s, seeds[3], drop + vec2(T, 0.f));
	const std::vector<Entity> rest = {seeds[1], seeds[2], seeds[3]};
	s.lock_input(false)
		.wait_until([rest] {
			for (Entity e : rest)
				if (registry.seeds.has(e))
					return false;
			return true;
		})
		.lock_input(true)
		.say("...for reasons. Totally normal reasons. CAW.")
		.lock_input(false)
		.lock_input(false)
		.wait_until([] { return mature_flowers() >= 5; })
		.call([set_layers] { set_layers(3); })
		.wait_until([] { return mature_flowers() >= 8; })
		.lock_input(true)
		.say("PERFECT. Hehehe.")
		.say("I mean. Good job. Bud.")
		.lock_input(false);
}

Cutscene tutorial_finale_script(Entity crow, vec2 player_pos, vec2 flee_to,
                                std::function<void()> steal_seeds, Mix_Chunk *steal_sound)
{
	const float HEAD_H = 100.f;
	const vec2 crow_pos = registry.motions.get(crow).position;
	const vec2 head = player_pos - vec2(0.f, HEAD_H);

	Cutscene s;
	//flies up off pot
	s.lock_input(true)
		.camera_to((player_pos + crow_pos) * 0.5f, 800.f).with()
		.anim(crow, CROW_ANIM_FLY).with()
		.move(crow, crow_pos, 250.f, 800.f)
		.say("Pleasure doing business, bud. CAW!");

	const vec2 player_feet = player_pos + vec2(0.f, PLAYER_BB_HEIGHT / 2.f);
	const float crow_ground = CROW_BB_HEIGHT * 4.f * 0.45;
	const vec2 perch = player_feet - vec2(0.f, crow_ground);
	crow_arrive(s, crow, perch, HEAD_H + (perch.y - player_pos.y));
	//STEAL
	s.anim(crow, CROW_ANIM_FLY).with()
		.call(steal_seeds).with()
		.sound(steal_sound).with()
		.call([crow] { registry.animations.get(crow).play = false; }).with()
		.camera_to(head + vec2(0.f, 25.f), 0.f).with()
		.zoom_to(3.f, 0.f)
		.wait(1000.f)
		.call([crow] { registry.animations.get(crow).play = true; }).with()
		.zoom_to(1.f, 0.f);
	//bye bye crow :(
	crow_leave(s, crow, flee_to);
	s.with().camera_to_player(800.f);
	return s;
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