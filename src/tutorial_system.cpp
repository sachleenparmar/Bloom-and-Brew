#include "tutorial_system.hpp"
#include "world_system.hpp"
#include "vfx_system.hpp"
#include "world_init.hpp"
#include "tiny_ecs_registry.hpp"

void TutorialSystem::init(RenderSystem *renderer_arg, WorldSystem *world_arg)
{
	renderer = renderer_arg;
	world = world_arg;
}

void TutorialSystem::start()
{
	auto tile_pos = [](int column, int row) { return (vec2(column, row) + 0.5f) * ground_tile_size; };
	const int ALTAR_COL = garden_columns / 2;
	const int ALTAR_ROW = garden_rows / 2;
	altar_pos = tile_pos(ALTAR_COL, ALTAR_ROW);
	altar = createSprite(renderer, altar_pos, vec2(2.f) * ALTAR_RADIUS, TEXTURE_ASSET_ID::ALTAR, RENDER_LAYER::GROUND);
	Animation &anim = registry.animations.emplace(*altar);
	anim.columns = 1;
	anim.rows = 4;
	anim.play = true;
	drips_on = false;

	anim.segments.push_back({{0, 1, 2, 3},
							 110.f,
							 true,
							 0});

	renderer->fog_radius = 7.f * ground_tile_size;
	renderer->fog_centre = altar_pos;
	renderer->fog_wall_locked = true;

	int d = 5;
	tutorial_plots.clear();
	
	tutorial_plots.push_back({tile_pos(ALTAR_COL - d, ALTAR_ROW - d), Element::ICE, true});    //NW
	altar_parts.push_back(createSprite(renderer, tile_pos(ALTAR_COL - d, ALTAR_ROW - d), vec2(3.f) * ground_tile_size, TEXTURE_ASSET_ID::SMOL_ALTAR, RENDER_LAYER::GROUND));
	blockers.push_back(createRock(renderer, tile_pos(ALTAR_COL - d, ALTAR_ROW - d))); // buried

	tutorial_plots.push_back({tile_pos(ALTAR_COL + d, ALTAR_ROW - d), Element::WATER, true});     //NE
	altar_parts.push_back(createSprite(renderer, tile_pos(ALTAR_COL + d, ALTAR_ROW - d), vec2(3.f) * ground_tile_size, TEXTURE_ASSET_ID::SMOL_ALTAR, RENDER_LAYER::GROUND));
	blockers.push_back(createRock(renderer, tile_pos(ALTAR_COL + d, ALTAR_ROW - d))); //buried

	tutorial_plots.push_back({tile_pos(ALTAR_COL - d, ALTAR_ROW + d), Element::FIRE, true});      //SW
	altar_parts.push_back(createSprite(renderer, tile_pos(ALTAR_COL - d, ALTAR_ROW + d), vec2(3.f) * ground_tile_size, TEXTURE_ASSET_ID::SMOL_ALTAR, RENDER_LAYER::GROUND));
	
	tutorial_plots.push_back({tile_pos(ALTAR_COL + d, ALTAR_ROW + d), Element::LIGHTNING, true});//SE
	altar_parts.push_back(createSprite(renderer, tile_pos(ALTAR_COL + d, ALTAR_ROW + d), vec2(3.f) * ground_tile_size, TEXTURE_ASSET_ID::SMOL_ALTAR, RENDER_LAYER::GROUND));

	d -=2;
	//primed plots: ground starts charged once, so a seed planted here grows one stage for free
	tutorial_plots.push_back({tile_pos(ALTAR_COL - d, ALTAR_ROW - d), Element::ICE, false});    //NW
	tutorial_plots.push_back({tile_pos(ALTAR_COL + d, ALTAR_ROW - d), Element::WATER, false});     //NE
	tutorial_plots.push_back({tile_pos(ALTAR_COL - d, ALTAR_ROW + d), Element::FIRE, false});      //SW
	tutorial_plots.push_back({tile_pos(ALTAR_COL + d, ALTAR_ROW + d), Element::LIGHTNING, false});//SE

	//restrict planting
	for (GrassTile &tile : registry.grassTiles.components)
		tile.plantable = false;
	for (const TutorialPlot &plot : tutorial_plots)
	{
		if (!plot.drips)
			continue;
		if (GrassTile *tile = world->tile_at(plot.position))
			tile->plantable = true;
	}
	
	renderer->dream_ground = 1.0;
	active = true;
}

void TutorialSystem::skip()
{
	active = false;
}

bool TutorialSystem::is_active() const
{
	return active;
}

void TutorialSystem::reset_checks()
{
	seed_plant = false;
	planted_seed = Entity{0};
	harvested = false;
	crafted = false;
}

static bool flower_on(vec2 pos)
{
	for (Entity flower : registry.flowers.entities)
		if (glm::distance(registry.motions.get(flower).position, pos) < 0.5f * ground_tile_size)
			return true;
	return false;
}

static bool bloomed_on(vec2 pos)
{
	for (Entity flower : registry.flowers.entities)
		if (registry.flowers.get(flower).stage == GrowthStage::MATURE &&
			glm::distance(registry.motions.get(flower).position, pos) < 0.5f * ground_tile_size)
			return true;
	return false;
}

void TutorialSystem::spawn_sky_potion(vec2 pos, Element element)
{
	const float DRIP_HEIGHT = 900.f;
	TEXTURE_ASSET_ID texture = TEXTURE_ASSET_ID::POTION_BLUE;
	if (element == Element::FIRE)
		texture = TEXTURE_ASSET_ID::POTION_RED;
	else if (element == Element::LIGHTNING)
		texture = TEXTURE_ASSET_ID::POTION_YELLOW;
	else if (element == Element::ICE)
		texture = TEXTURE_ASSET_ID::POTION_WHITE;

	Entity drop = createSprite(renderer, pos, {36.f, 42.f}, texture, RENDER_LAYER::WORLD);
	registry.heights.emplace(drop).h = DRIP_HEIGHT;
	registry.dripDrops.emplace(drop, DripDrop{element});
	play_sound(sky_potion_sound);
}

void TutorialSystem::update_drips(float elapsed_ms)
{
	const float DRIP_INTERVAL_MS = 4000.f;
	const float DRIP_SPEED = 400.f;

	for (TutorialPlot &primed : tutorial_plots)
	{
		if (primed.drips || primed.revealed)
			continue;
		for (const TutorialPlot &drip : tutorial_plots)
		{
			if (!drip.drips || drip.element != primed.element || !bloomed_on(drip.position))
				continue;
			if (GrassTile *tile = world->tile_at(primed.position))
			{
				tile->plantable = true;
			}
			primed.revealed = true;
			break; 
		}
	}

	for (TutorialPlot &primed : tutorial_plots)//for scam
	{
		if (primed.drips || !primed.revealed || primed.gifted || !flower_on(primed.position))
			continue;
		spawn_sky_potion(primed.position, primed.element);
		primed.gifted = true;
	}

	for (TutorialPlot &primed : tutorial_plots)
	{
		if (primed.drips)
			continue;

		// its starting plot's flower bloomed -> strip from there to here
		if (!primed.strip)
		{
			for (const TutorialPlot &drip : tutorial_plots)
			{
				if (!drip.drips || drip.element != primed.element || !bloomed_on(drip.position))
					continue;
				spawn_rune_strip(drip.position, primed.position, primed.element);
				primed.strip = true;
				break;
			}
		}

		// this primed plot's own flower bloomed -> strip to the altar
		if (!primed.altar_strip && bloomed_on(primed.position))
		{
			spawn_rune_strip(primed.position, altar_pos, primed.element);
			primed.altar_strip = true;
		}
	}

	for (TutorialPlot &plot : tutorial_plots)
	{
		if (!plot.drips || !drips_on)
			continue;
		plot.drip_timer_ms -= elapsed_ms;
		if (plot.drip_timer_ms > 0.f)
			continue;

		// only when the ground needs it, so every bottle visibly "pays" for growth
		GrassTile *tile = world->tile_at(plot.position);
		if (!tile || (tile->element == plot.element && tile->charge > 0.f))
			continue;

		plot.drip_timer_ms = DRIP_INTERVAL_MS;
		spawn_sky_potion(plot.position, plot.element);
	}

	//does what a potion does to that tile when hits ground
	for (int i = (int)registry.dripDrops.entities.size() - 1; i >= 0; --i)
	{
		Entity drop = registry.dripDrops.entities[i];
		float &h = registry.heights.get(drop).h;
		h -= DRIP_SPEED * elapsed_ms / 1000.f;
		if (h > 0.f)
			continue;

		if (GrassTile *tile = world->tile_at(registry.motions.get(drop).position))
		{
			tile->element = registry.dripDrops.get(drop).element;
			tile->charge = TILE_CHARGE_MAX;//same as a potion landing
		}
		if (!splash_sounds.empty())
		{
			Mix_Chunk *splash = splash_sounds[rand() % splash_sounds.size()];
			if (splash != nullptr)
				Mix_PlayChannel(-1, splash, 0);
		}
		registry.remove_all_components_of(drop);
	}
}

Entity TutorialSystem::spawn_rune_strip(vec2 from, vec2 to, Element element)
{
	const float TILE_DIAGONAL = std::sqrt(2.f) * ground_tile_size;
	const float RUNE_WIDTH = 2.5*ground_tile_size;

	const vec2 dir = glm::normalize(to - from);
	
	const float length = glm::distance(from, to) - TILE_DIAGONAL;
	const int tiles = std::max(1, (int)std::round(length / TILE_DIAGONAL));

	Entity strip = createSprite(renderer, (from + to) * 0.5f, vec2(RUNE_WIDTH, tiles * TILE_DIAGONAL),
								TEXTURE_ASSET_ID::RUNE_STRIP, RENDER_LAYER::GROUND);
	registry.motions.get(strip).angle = std::atan2(dir.x, -dir.y);

	UVScroll &scroll = registry.uvScrolls.emplace(strip);
	scroll.repeat = {1.f, (float)tiles}; 
	scroll.speed = {0.f, 0.6f}; 

	fade_in(strip, 1000.f); 
	registry.colors.insert(strip, element_colour(element));
	registry.sortFollows.emplace(strip, SortFollow{strip, 10000.f});
	
	rune_strips.push_back(strip);
	play_sound(rune_strip_sound);
	return strip;
}

void TutorialSystem::begin_world_reveal()
{
	const float FADE_MS = 2500.f; 

	for (const TutorialPlot &plot : tutorial_plots)
	{
		if (plot.drips)
			continue;
		for (Entity flower : registry.flowers.entities)
			if (glm::distance(registry.motions.get(flower).position, plot.position) < 0.5f * ground_tile_size)
				fade_out(flower, FADE_MS);
	}

	for (int i = (int)registry.seeds.entities.size() - 1; i >= 0; --i)
	{
		Entity seed = registry.seeds.entities[i];
		if (!registry.seeds.get(seed).is_harvested)
			continue;
		registry.seeds.remove(seed); // no longer a seed, so collectSeed can't grab it mid-fade (after the crow stole them!)
		fade_out(seed, FADE_MS);
	}

	for (Entity part : altar_parts)
		fade_out(part, FADE_MS);
	altar_parts.clear();
	if (altar)
	{
		fade_out(*altar, FADE_MS);
		altar.reset();
	}
	for (Entity strip : rune_strips)
		fade_out(strip, FADE_MS);
	rune_strips.clear();
	cleanup();
	renderer->fog_wall_locked = true;
}

void TutorialSystem::cleanup()
{
	for (Entity part : altar_parts)
		registry.remove_all_components_of(part);
	altar_parts.clear();
	if (altar)
	{
		registry.remove_all_components_of(*altar);
		altar.reset();
	}
	for (Entity strip : rune_strips)
		registry.remove_all_components_of(strip);
	for (Entity rock : blockers)
		if (registry.rocks.has(rock))
			registry.remove_all_components_of(rock);
	blockers.clear();
	rune_strips.clear();
	tutorial_plots.clear();
	while (registry.dripDrops.entities.size() > 0)
		registry.remove_all_components_of(registry.dripDrops.entities.back());
	renderer->fog_wall_locked = false;
	drips_on = false;
	guide = Guide::NONE;
}