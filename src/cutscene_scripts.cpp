#include "cutscene_scripts.hpp"
#include "tiny_ecs_registry.hpp"
#include "world_init.hpp"
#include "vfx_system.hpp"
#include "render_system.hpp"
#include "sound_utils.hpp"

Mix_Chunk *crow_fly_in_sound = nullptr;
Mix_Chunk *crow_fly_out_sound = nullptr;
Mix_Chunk *rune_burst_sound = nullptr;
Mix_Chunk *seed_toss_sound = nullptr;

Cutscene crow_visit_script(Entity crow, vec2 player_pos, vec2 perch, float perch_h,
                           const std::vector<std::string> &lines,
							std::function<void()> release_letter, std::function<bool()> is_letter_landed,
							std::function<void()> open_letter, std::function<bool()> is_letter_closed,
							const std::vector<std::string> &before_letter,
							bool first_visit,
							bool robbed)
{
	const vec2 away = registry.motions.get(crow).position;
	const vec2 leave_to = vec2(perch.x + (perch.x - away.x), away.y);
	Cutscene s;

	const vec2 crow_seen_at = perch - vec2(0.f, perch_h); // where the crow is actually drawn (lifted by its height)
	s.lock_input(true)
		.camera_to((player_pos + crow_seen_at) * 0.5f, 800.f).with();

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

	if (perch == player_pos)
		crow_arrive_on_head(s, crow, player_pos);
	else
		crow_arrive(s, crow, perch, perch_h);
	s.player_face(crow);
	if (first_visit)
		for (const std::string &line : crow_first_visit_lines(robbed))
			s.say(line);
	if (is_letter_landed){
		s.wait_until(is_letter_landed);

		if (open_letter && is_letter_closed){
			if (before_letter.empty())
				s.say("CAW! Your evaluation is in that letter. Take a look.");//weekly letters keep this
			for (const std::string &line : before_letter)
				s.say(line);
			s.call(open_letter)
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

Cutscene enemy_tip_script(Entity crow, vec2 player_pos, std::optional<vec2> look_at,
                          const std::vector<std::string> &lines, std::function<void()> unequip)
{
	const vec2 away = registry.motions.get(crow).position;
	const vec2 leave_to = vec2(player_pos.x + (player_pos.x - away.x), away.y);
	Cutscene s;

	s.lock_input(true)
		.call(unequip);

	if (look_at)
	{
		s.camera_to(*look_at, 800.f)
			.wait(1000.f)
			.say("CAW! HEY! Look at THAT!")
			.camera_to_player(800.f).with();
	}
	else
		s.camera_to(player_pos, 400.f).with();

	crow_arrive_on_head(s, crow, player_pos);
	for (const std::string &line : lines)
		s.say(line);
	crow_leave(s, crow, leave_to);
	s.with().camera_to_player(800.f)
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
		return {"CAW! WATER!", "Way to RAIN on my parade, my feathers are all wet now -_-","Anyway, [blue]BLUE SEEDS[/] [icon:seed_blue] give double on rainy days.", "The ground is SLIPPERY too, try not to fall on your face too much HAHAHAHA","later loser, CAW!"};
	case ProgressFlag::WIND_TUTORIAL:
		return {"CAW! WIND!", "You wouldn't BELIEVE how hard it was to fly here","No seed bonus on windy days, just pain", "Good luck AIMING your potion thingies in THIS wretched gusts :P","later tater, CAW!"};
	case ProgressFlag::HEATWAVE_TUTORIAL:
		return {"CAW! HOT! HOT HOT HOT!", "Did you know birds can't sweat? I'm cooking like a roast turkey over here JEEZ", "[red]RED SEEDS[/] [icon:seed_red] give double in a HEATWAVE.", "Upside: the slimes and stuff get all sluggish in this heat. Same, honestly.", "I'm going to go sit in a puddle. CAW!"};
	case ProgressFlag::SNOW_TUTORIAL:
		return {"CAW! COLD!! my FEET!", "Snow. Great. Love it. Everything moves like it's stuck in syrup, including YOU.", "[white]WHITE SEEDS[/] [icon:seed_white] give double in a SNOWSTORM though.", "Plant some before you freeze into a little garden statue HAHAHA", "later popsicle, CAW!"};
	case ProgressFlag::LIGHTNING_TUTORIAL:
		return {"CAW!! did you SEE that?!", "Thunderstorm. Lightning loves hitting stuff near YOU apparently. Wonder why. (I know why.)", "It smashes your junk into rubble, so... free materials? Grab them.", "[yellow]YELLOW SEEDS[/] [icon:seed_yellow] give double in storms.", "I'm NOT staying here any longer, CAW!"};
	case ProgressFlag::EATER_TUTORIAL:
		return {"Ugh. A BLUE SLIME.", "Those things EAT flowers. Whole. Stem and all.", "Get close and [icon:right_click] it to shoo it off.", "They remember where they got yelled at, so they'll avoid that spot for a while.", "Go be scary. Or... try. CAW!"};
	case ProgressFlag::DRAINER_TUTORIAL:
		return {"Oh great, a WHITE one.", "Those don't eat the flower, they SLURP the potion out of the dirt under it.", "No juice in the ground, no growing. Rude, honestly.", "Same deal: get close and [icon:right_click] to shoo it.", "Hmph. Later, CAW!"};
	case ProgressFlag::CREATOR_TUTORIAL:
		return {"CAW! See that mushroom guy?", "He DIGS. Rocks, branches, mushrooms, all over your nice garden.", "Hold a seed and [icon:right_click] him to feed it when it bothers you. Puts it right to sleep.", "It naps at night too. Lazy. I respect it.", "Oh, and the junk it digs up? Blow it up for materials. You're welcome. CAW!"};
	case ProgressFlag::NIGHT_TUTORIAL:
		return {"CAW! It's NIGHT. Finally, some peace and quiet.",
				"The slimes and the mushroom guys are all asleep. Nobody's munching your garden tonight.",
				"Bad news though: your flowers are asleep too. No growing. No seeds. Nada.",
				"...",
				"Now, IF someone happened to have a TORCH...",
				"Flowers within 2 tiles of one think it's still daytime. Dumb little things. I love them.",
				"Brew one at the pot and stick it by your garden. Night shift, baby.",
				"Anyway, I'm going to bed. Nighty night, loser. CAW!"};
		case ProgressFlag::TUTORIAL_DONE:
	case ProgressFlag::COUNT:
		break;
	}
	return {};
}

std::vector<std::string> crow_first_visit_lines(bool robbed)
{
	return {robbed ? "CAW! Oh, it's you. The one I robbed."
	               : "CAW! Oh, it's you. The one who skipped my whole tutorial.",
			"...",
			"Look, I've been watching you flail around out here, and it's honestly painful.",
			"So. Against my better judgment, I'm going to take PITY on you.",
			"I'll tell you how things work around here. You'll probably need it.",
			"Don't get used to it. And don't thank me. CAW!"};
}

static int mature_flowers()
{
	int count = 0;
	for (const Flower &flower : registry.flowers.components)
		if (flower.stage == GrowthStage::MATURE)
			count++;
	return count;
}

static std::function<void()> guide_use(TutorialSystem &tutorial, int item, vec2 spot)
{
	TutorialSystem *t = &tutorial; //copy all good
	return [t, item, spot] {
		t->guide = TutorialSystem::Guide::USE;
		t->guide_item = item;
		t->guide_world = spot;
	};
}

static std::function<void()> guide_off(TutorialSystem &tutorial)
{
	TutorialSystem *t = &tutorial;
	return [t] { t->guide = TutorialSystem::Guide::NONE; };
}

static void crow_toss(Cutscene &s, Entity seed, vec2 land)
{
	s.call([seed] {//appear
		if (registry.fades.has(seed))
			registry.fades.get(seed).alpha = 1.f;
		play_sound(seed_toss_sound);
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
	vec2 red_plot = tutorial.altar_pos;   // where the sky drips
	vec2 red_primed = tutorial.altar_pos; // the one that only gets one bottle
	for (const TutorialSystem::TutorialPlot &plot : tutorial.tutorial_plots)
	{
		if (plot.element == Element::FIRE)
		{
			if (plot.drips)
				red_plot = plot.position;
			else
				red_primed = plot.position;
		}
	}

	//1st seed: red
	s.lock_input(true)
		.camera_to(red_plot, 800.f).with()
		.call([&tutorial] { tutorial.drips_on = true; })//the sky starts throwing
		.wait(4000.f)
		.say("See that? The sky throws potions on those spots. (don't question it)")
		.camera_to_player(800.f)
		.say("Here, take this [red]RED seed[/] [icon:seed_red]")
		.say("Why? ...for reasons. Totally normal reasons. CAW.");
	crow_toss(s, seeds[1], drop);
	const Entity red = seeds[1];
	s.say("Plant it on the [red]red[/] one. Press [key:2] to hold it. Go on.")
		.call([&tutorial] { tutorial.seed_plant = false; })
		.call(guide_use(tutorial, -1, drop)) // first the seed on the ground
		.lock_input(false)
		.wait_until([red] { return !registry.seeds.has(red); })
		.call(guide_use(tutorial, 1, red_plot)) // then press 2 plant it here
		.wait_until([&tutorial] { return tutorial.seed_plant; })
		.call(guide_off(tutorial))
		.lock_input(true)
		.say("Wow. A seed. In dirt. Groundbreaking.")
		.say("Hands full? [icon:key_q] puts stuff away. You're welcome.")
		.say("Now just... wait.")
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
		.call(guide_use(tutorial, -1, red_plot)) // seeds drop around flower
		.lock_input(false)
		.wait_until([&tutorial] { return tutorial.harvested; })
		.call(guide_off(tutorial))
		//primed plot
		.lock_input(true)
		.say("Plant one on the OTHER spot.")
		.call([&tutorial] { tutorial.seed_plant = false; })
		.call(guide_use(tutorial, 1, red_primed))
		.lock_input(false)
		.wait_until([&tutorial] { return tutorial.seed_plant; }) 
		.call(guide_off(tutorial))
		.wait_until([&tutorial] {
			return registry.flowers.has(tutorial.planted_seed) &&
				   registry.flowers.get(tutorial.planted_seed).stage == GrowthStage::BUD;
		})
		.lock_input(true)
		.camera_to(red_primed - vec2(0.f, 250.f), 1000.f)//looks up at the stingy sky lmfao
		.say("Wait. That's IT? ONE potion? The sky's a scam.")
		.camera_to_player(800.f)
		.say("It needs another one to finish growing. Guess you're making your own.")
		.say("C'mere. [icon:left_click] Click the purple stuff and brew a [red]RED[/] one [icon:potion_red]")
		.lock_input(false)
		.call([&tutorial] {
			tutorial.crafted = false; 
			tutorial.recipes_shown = 1; // red
			tutorial.guide = TutorialSystem::Guide::CRAFT;
			tutorial.guide_item = 1; 
		})
		.lock_input(false)
		.wait_until([&tutorial] { return tutorial.guide == TutorialSystem::Guide::NONE; })
		//throwing
		.lock_input(true)
		.say("Now throw it on that bud. Press [key:6] to grab the potion [icon:potion_red]. Or you can [icon:left_click] the item. I don't care.")
		.call(guide_use(tutorial, 5, red_primed)) // red potion = recipe 1 + 4
		.lock_input(false)
		.wait_until([] { return mature_flowers() >= 2; })
		.call(guide_off(tutorial))
		.call([set_layers] { set_layers(2); })
			//yellow
		.lock_input(true)
		.say("...Fine. You're not hopeless.")
		.say("Here. [yellow]Yellow[/] [icon:seed_yellow] Same deal.")
		.call([&tutorial] { tutorial.recipes_shown = 2; }); // + yellow
	crow_toss(s, seeds[2], drop);
	const Entity yellow = seeds[2];
	vec2 rocks_mid = {0.f, 0.f};
	for (Entity rock : tutorial.blockers)
		rocks_mid += registry.motions.get(rock).position / (float)tutorial.blockers.size();
	s.lock_input(false)
		.wait_until([yellow] { return !registry.seeds.has(yellow); })
		.wait_until([] { return mature_flowers() >= 4; })
		//fake ending
		.lock_input(true)
		.lock_input(true)
		.camera_to(tutorial.altar_pos, 800.f).with()
		.say("HA! That's it!")
		.anim(crow, CROW_ANIM_FLY).with()
		.move(crow, tutorial.altar_pos, 250.f, 500.f)//same as the real finale
		.say("Pleasure doing busi-")
		.call([set_layers] { set_layers(0); })//music drops out
		.wait(2000.f)
		.say("...")
		.move(crow, tutorial.altar_pos, 10.f, 1200.f)
		.anim(crow, CROW_ANIM_PERCH)
		.say("Why is the fog still here.")
		.camera_to(rocks_mid, 1200.f)
		.wait(600.f)
		.say("Oh. Oh no. It needs all FOUR.")
		.say("(ugh... I can't believe I have to give those up too...)")
		.say("And they're under ROCKS. I'm a BIRD. I don't do rocks.")
		.say("...wait.")
		.say("[red]Red...[/] [yellow]yellow...[/] hehehe. Oh, this'll be good.")
		.camera_to_player(800.f)
		.say("Grab a [red]red[/] [icon:seed_red] and a [yellow]yellow[/] [icon:seed_yellow] seed off your flowers and mix them at the pot.")
		.call([set_layers] { set_layers(2); })//music comes back
		.call([&tutorial] {
			tutorial.crafted = false;
			tutorial.guide = TutorialSystem::Guide::CRAFT;
			tutorial.recipes_shown = 3;
			tutorial.guide_item = 4; // black bomb recipe
		})
		.lock_input(false)
		.wait_until([&tutorial] { return tutorial.guide == TutorialSystem::Guide::NONE; })
		.lock_input(true)
		.say("That one's not on your ring yet. Open your bag. Press [icon:key_e]")
		.call([&tutorial] {
			tutorial.guide = TutorialSystem::Guide::EQUIP;
			tutorial.guide_item = 8;  
			tutorial.guide_remove = -1; 
		})
		.lock_input(false)
		.wait_until([&tutorial] { return tutorial.guide == TutorialSystem::Guide::NONE; })
		.lock_input(true)
		.say("Now throw it [icon:potion_black] at a rock. Trust me.")
		.lock_input(false)
		.wait_until([&tutorial] {
			for (Entity rock : tutorial.blockers)
				if (!registry.rocks.has(rock))
					return true;
			return false;
		})
		.lock_input(true)
		.say("HAHA! YES! I LOVE that.")
		.say("Destroy the other one now")
		.say("Oh, and grab the rubble. You can build stuff out of that junk later.")
		.lock_input(false)
		//all rocks gone (rubble is optional now)
		.wait_until([&tutorial] {
			for (Entity rock : tutorial.blockers)
				if (registry.rocks.has(rock))
					return false;
			return true;
		})
		.call([set_layers] { set_layers(3); })
		.lock_input(true)
		.say("Fine. FINE. [blue]Blue[/] [icon:seed_blue] and [white]white[/] [icon:seed_white] Take them.")
		.say("Plant them. Quick. Before I change my mind.")
		.call([&tutorial] { tutorial.recipes_shown = 5; }); // + blue, white
	crow_toss(s, seeds[3], tutorial.altar_pos + vec2(-5.f * ground_tile_size, -4.f * ground_tile_size));
	crow_toss(s, seeds[0], tutorial.altar_pos + vec2(5.f * ground_tile_size, -4.f * ground_tile_size));
	s.lock_input(false)
		.wait_until([] { return mature_flowers() >= 8; })
		.lock_input(true)
		.say("PERFECT. Hehehe.")
		.say("I mean. Good job. Bud.")
		.lock_input(false);
}

Cutscene tutorial_finale_script(Entity crow, vec2 player_pos, vec2 flee_to,
                                std::function<void()> steal_seeds, Mix_Chunk *steal_sound)
{
	const vec2 crow_pos = registry.motions.get(crow).position;
	const vec2 head = player_pos - vec2(0.f, CROW_HEAD_H);

	Cutscene s;
	//flies up off pot
	s.lock_input(true)
		.camera_to((player_pos + crow_pos) * 0.5f, 800.f).with()
		.anim(crow, CROW_ANIM_FLY).with()
		.move(crow, crow_pos, 250.f, 800.f)
		.say("Pleasure doing business, bud. CAW!");
	//swoops onto player
	crow_arrive_on_head(s, crow, player_pos);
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

void altar_burst_script(Cutscene &s, RenderSystem *renderer, TutorialSystem &tutorial, Mix_Chunk *shake_sound)
{
	const float TRAVEL = 15.f * ground_tile_size;
	const float TRAVEL_MS = 1500.f;			
	const float TILE_DIAGONAL = std::sqrt(2.f) * ground_tile_size;
	const vec2 LIGHT_SIZE = {1.2f * ground_tile_size, 2.f * TILE_DIAGONAL};
	const float FOG_PUSH = 16.f * ground_tile_size;
	const float ZOOM_OUT = 0.6f;

	std::vector<Entity> lights;
	std::vector<vec2> ends;
	for (const TutorialSystem::TutorialPlot &plot : tutorial.tutorial_plots)
	{
		if (!plot.drips)
			continue;
		const vec2 dir = glm::normalize(plot.position - tutorial.altar_pos); // same diagonal, outwards
		Entity light = createSprite(renderer, tutorial.altar_pos, LIGHT_SIZE, TEXTURE_ASSET_ID::RUNE_STRIP, RENDER_LAYER::GROUND);
		UVScroll &scroll = registry.uvScrolls.emplace(light);
		scroll.repeat = {1.f, 2.f};							 
		scroll.speed = {0.f, 0.6f};
		registry.motions.get(light).angle = std::atan2(dir.x, -dir.y);	
		registry.colors.insert(light, element_colour(plot.element));
		registry.fades.emplace(light, Fade{0.f, 0.f, false});			
		registry.heights.emplace(light);								
		registry.sortFollows.emplace(light, SortFollow{light, 10000.f}); // above the altars
		tutorial.rune_strips.push_back(light);							
		lights.push_back(light);
		ends.push_back(plot.position + dir * TRAVEL);
	}

	s.camera_to(tutorial.altar_pos, 600.f)
		.call([lights] {
			for (Entity l : lights)
				if (registry.fades.has(l))
					registry.fades.get(l).alpha = 1.f;
		})
		.with()
		.sound(shake_sound).with()//rumble starts with the shake
		.tween(&renderer->camera_shake, 6.f, 150.f);

	s.call([] { play_sound(rune_burst_sound); }).with()
		.zoom_to(ZOOM_OUT, TRAVEL_MS).with();
	for (size_t i = 0; i < lights.size(); i++)
		s.move(lights[i], ends[i], 0.f, TRAVEL_MS).with();
	s.tween(&renderer->fog_radius, FOG_PUSH, TRAVEL_MS).with()
		.tween(&renderer->dream_ground, 0.f, TRAVEL_MS)//dream grey washes out as the fog goes
		.call([lights] {
			for (Entity l : lights)
				fade_out(l, 800.f);
		});
}

Cutscene biome_tour_script(RenderSystem *renderer, std::array<float, (int)Biome::COUNT> &biome_fog,
                           std::array<float, (int)Biome::COUNT> &lock_closing,
                           const std::array<Mix_Chunk *, 4> &fog_sounds)
{
	const float PAN_MS = 450.f;	  //to biomes
	const float RETURN_MS = 900.f; //to player
	const float FOG_MS = 1500.f;
	const float LOCK_MS = 700.f;
	const Biome order[] = {Biome::CRYSTAL, Biome::UNDERWATER, Biome::SPACE, Biome::FAIRY};
	Cutscene s;
	s.call([renderer, &lock_closing] {
		renderer->fog_radius = 100000.f; 
		for (int b = 1; b < (int)Biome::COUNT; b++)
			lock_closing[b] = 1.f; 
	});

	for (int i = 0; i < 4; i++)
	{
		const Biome b = order[i];
		const vec2 lock = biome_map().lock_pos[(int)b];
		const vec2 view = glm::mix(biome_center(b), lock, 0.5f);
		s.camera_to(view, PAN_MS)
			.sound(fog_sounds[i])                      // starts with the fog
			.tween(&biome_fog[(int)b], 1.f, FOG_MS)
			.tween(&lock_closing[(int)b], 0.f, LOCK_MS)
			.wait(200.f);
	}

	s.camera_to_player(RETURN_MS).with()
		.zoom_to(1.f, RETURN_MS)
		.call([&lock_closing] { lock_closing.fill(-1.f); });
	return s;
}

Cutscene biome_unlock_script(Biome biome, float &fog, float &lock_anim)
{
	const float PAN_MS = 600.f;
	const float LOCK_MS = 1400.f; 
	const float FOG_MS = 5000.f; 
	const vec2 lock = biome_map().lock_pos[(int)biome];
	const vec2 view = glm::mix(biome_center(biome), lock, 0.5f);

	Cutscene s;
	s.lock_input(true)
		.tween(&lock_anim, 1.f, LOCK_MS, true)       
		.call([&lock_anim] { lock_anim = -1.f; })     
		.camera_to(view, PAN_MS).with()               
		.tween(&fog, 0.3f, FOG_MS * 0.7f, true)       
		.tween(&fog, 0.f, FOG_MS * 0.3f, true).with()
		.camera_to_player(FOG_MS * 0.3f)
		.lock_input(false);
	return s;
}

void crow_arrive(Cutscene &s, Entity crow, vec2 perch, float perch_h)
{
	const vec2 start = registry.motions.get(crow).position;
	const float dir = (perch.x > start.x) ? 1.f : -1.f;
	s.call([] { play_sound(crow_fly_in_sound); }).with()
		.anim(crow, CROW_ANIM_FLY).with()
		.move_curve(crow, perch, perch_h, 2000.f,
			{200.f * dir, -200.f, 0.f},
			{-200.f * dir, 0.f, 200.f})
		.anim(crow, CROW_ANIM_PERCH);
}

void crow_arrive_on_head(Cutscene &s, Entity crow, vec2 player_pos)
{
	crow_arrive(s, crow, player_pos, CROW_HEAD_H);
	s.call([crow] {
		registry.sortFollows.remove(crow);
		registry.sortFollows.emplace(crow, SortFollow{registry.players.entities[0], 0.1f});
	});
}

void crow_leave(Cutscene &s, Entity crow, vec2 to)
{
	s.call([] { play_sound(crow_fly_out_sound); }).with()
		.anim(crow, CROW_ANIM_FLY).with()
		.move_curve(crow, to, 500.f, 2000.f,
			{0.f, 0.f, 150.f},
			{0.f, 0.f, -200.f});
}

