#include "world_init.hpp"
#include "tiny_ecs_registry.hpp"

Entity createPlayer(RenderSystem *renderer, vec2 pos)
{
	auto entity = Entity();

	// Use the textured square sprite (person.png) instead of the salmon mesh
	Mesh &mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	// Setting initial motion values
	Motion &motion = registry.motions.emplace(entity);
	motion.position = pos;
	motion.angle = 0.f;
	motion.velocity = {0.f, 0.f};
	motion.scale = {PLAYER_BB_WIDTH, PLAYER_BB_HEIGHT};

	// create an empty Player component for our character
	registry.players.emplace(entity);
	registry.renderRequests.insert(
		entity,
		{TEXTURE_ASSET_ID::PLAYER,
		 EFFECT_ASSET_ID::TEXTURED,
		 GEOMETRY_BUFFER_ID::SPRITE,
		 RENDER_LAYER::PLAYER});

	// The offset pushes the box down so its bottom edge lines up with the feet.
	const float legs_width = PLAYER_BB_WIDTH * 0.75f;
	const float legs_height = PLAYER_BB_HEIGHT * 0.45f;
	const float legs_offset_y = PLAYER_BB_HEIGHT / 2.f - legs_height / 2.f;
	registry.colliders.insert(entity, {{legs_width, legs_height}, {0.f, legs_offset_y}});

	return entity;
}

Entity createSprite(RenderSystem *renderer, vec2 pos, vec2 size, TEXTURE_ASSET_ID texture, RENDER_LAYER layer)
{
	Entity e = Entity();
	registry.meshPtrs.emplace(e, &renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE));
	Motion &m = registry.motions.emplace(e);
	m.position = pos;
	m.scale = size;
	registry.renderRequests.insert(e, {texture, EFFECT_ASSET_ID::TEXTURED, GEOMETRY_BUFFER_ID::SPRITE, layer});
	return e;
}

Entity createSprout(RenderSystem *renderer, vec2 pos, TEXTURE_ASSET_ID sprout_texture, TEXTURE_ASSET_ID mature_texture)
{
	Entity entity = createSprite(renderer, pos, {42.f, 42.f}, sprout_texture, RENDER_LAYER::WORLD);
	Flower &flower = registry.flowers.emplace(entity);

	// flower growth timer
	flower.growth_timer_ms = 2000.f;
	flower.mature_texture = mature_texture;
	return entity;
}

Entity createFlower(RenderSystem *renderer, vec2 pos, TEXTURE_ASSET_ID texture)
{
	Entity e = createSprite(renderer, {pos.x,pos.y-17.f}, {FLOWER_BB_WIDTH, FLOWER_BB_HEIGHT}, texture, RENDER_LAYER::GROUND);
	registry.flowers.emplace(e);
	registry.colliders.insert(e, {{ground_tile_size, ground_tile_size}, {0.f, 17.f}});
	Pulse &p = registry.pulses.emplace(e);
	p.default_scale = {FLOWER_BB_WIDTH, FLOWER_BB_HEIGHT};
	return e;
}

/* Create a seed bag */
Entity createSeedBag(RenderSystem *renderer, vec2 pos)
{
	Entity entity = createSprite(renderer, pos, {36.f, 42.f}, TEXTURE_ASSET_ID::SEED_BAG, RENDER_LAYER::OVERLAY);
	registry.seedBags.emplace(entity);
	return entity;
}

Entity createRock(RenderSystem *renderer, vec2 pos)
{
	Entity e = createSprite(renderer, pos, {ROCK_BB_WIDTH, ROCK_BB_HEIGHT}, TEXTURE_ASSET_ID::ROCK, RENDER_LAYER::WORLD);
	registry.rocks.emplace(e);
	registry.colliders.insert(e, {{ROCK_BB_WIDTH, ROCK_BB_HEIGHT}, {0.f, 0.f}});
	registry.solids.emplace(e);
	return e;
}

Entity createLine(vec2 position, vec2 scale)
{
	Entity entity = Entity();

	// Store a reference to the potentially re-used mesh object (the value is stored in the resource cache)
	registry.renderRequests.insert(
		entity, {TEXTURE_ASSET_ID::TEXTURE_COUNT,
				 EFFECT_ASSET_ID::EGG,
				 GEOMETRY_BUFFER_ID::DEBUG_LINE});

	// Create motion
	Motion &motion = registry.motions.emplace(entity);
	motion.angle = 0.f;
	motion.velocity = {0, 0};
	motion.position = position;
	motion.scale = scale;

	registry.debugComponents.emplace(entity);
	return entity;
}

Entity createRainDrop(vec2 pos, vec2 velocity, vec2 size)
{
	Entity e = Entity();

	Motion &m = registry.motions.emplace(e);
	m.position = pos;
	m.velocity = velocity;
	m.scale = size;

	registry.rainDrops.emplace(e);
	registry.colors.insert(e, {0.6f, 0.75f, 1.f});
	registry.renderRequests.insert(e, {TEXTURE_ASSET_ID::TEXTURE_COUNT,
									   EFFECT_ASSET_ID::EGG,
									   GEOMETRY_BUFFER_ID::RAIN_DROP,
									   RENDER_LAYER::OVERLAY});
	return e;
}

Entity createGrassTile(vec2 position, int row, int column)
{
	Entity entity = Entity();
	Motion &motion = registry.motions.emplace(entity);
	motion.position = position;
	motion.scale = vec2(ground_tile_size);

	registry.grassTiles.insert(entity, {row, column, Element::NEUTRAL, true});
	registry.renderRequests.insert(entity, {TEXTURE_ASSET_ID::GRASS,
											EFFECT_ASSET_ID::GRASS,
											GEOMETRY_BUFFER_ID::SPRITE,
											RENDER_LAYER::BACKGROUND});
	return entity;
}

// Entity createSoilTile(vec2 position, int row, int column)
// {
// 	Entity entity = Entity();
// 	Motion &motion = registry.motions.emplace(entity);
// 	motion.position = position;
// 	motion.scale = vec2(ground_tile_size);

// 	registry.soilTiles.insert(entity, {row, column, Element::NEUTRAL});
// 	registry.renderRequests.insert(entity, {TEXTURE_ASSET_ID::SOIL,
// 											EFFECT_ASSET_ID::SOIL,
// 											GEOMETRY_BUFFER_ID::SPRITE,
// 											RENDER_LAYER::GROUND});
// 	return entity;
// }

void createGarden()
{
	// vec2 soil_origin = {
	// 	(world_bounds.max.x - garden_columns * ground_tile_size) / 2.f,
	// 	(world_bounds.max.y - garden_rows * ground_tile_size) / 2.f};

	// for (float y = world_bounds.min.y; y < world_bounds.max.y; y += ground_tile_size)
	// {
	// 	for (float x = world_bounds.min.x; x < world_bounds.max.x; x += ground_tile_size)
	// 	{
	// 		createGrassTile({x + ground_tile_size / 2.f,
	// 						 y + ground_tile_size / 2.f});
	// 	}
	// }

	for (int row = 0; row < garden_rows; ++row) {
		for (int column = 0; column < garden_columns; ++column) {
			vec2 position = world_bounds.min + vec2((column + 0.5f) * ground_tile_size,
												(row + 0.5f) * ground_tile_size);
			createGrassTile(position, row, column);
		}
	}
}

/* Potion System */
Entity createPotion(RenderSystem *renderer, vec2 pos, TEXTURE_ASSET_ID texture)
{
	Entity e = createSprite(renderer, pos, {POTION_BB_WIDTH, POTION_BB_HEIGHT}, texture, RENDER_LAYER::OVERLAY);
	registry.potions.emplace(e);
	registry.colliders.insert(e, {{POTION_BB_WIDTH, POTION_BB_HEIGHT}, {0.f, 8.f}});
	/* KNX : No need to add solid component into potion*/
	// registry.solids.emplace(e);
	return e;
}

Entity createPreviewDot(vec2 dot_scale, float time_fraction){
	auto entity = Entity();

	registry.renderRequests.insert(entity, {TEXTURE_ASSET_ID::TEXTURE_COUNT,
										 	EFFECT_ASSET_ID::EGG,
										 	GEOMETRY_BUFFER_ID::RAIN_DROP,
											RENDER_LAYER::OVERLAY});

	Motion& motion = registry.motions.emplace(entity);
	motion.scale = dot_scale;
	PreviewDot& preview_dot = registry.previewDots.emplace(entity);
	preview_dot.time_fraction = time_fraction;
	registry.colors.emplace(entity, vec3(1.f, 1.f, 1.f));

	return entity;
}

/* AI System */
Entity createPlantEater(RenderSystem *renderer, vec2 pos)
{
	// Placeholder art
	Entity e = createSprite(renderer, pos, {PLANT_EATER_BB_WIDTH, PLANT_EATER_BB_HEIGHT}, TEXTURE_ASSET_ID::SLIME, RENDER_LAYER::WORLD);
	registry.plantEaters.emplace(e);
	registry.paths.emplace(e);
	return e;
}


/* Tutorial */
TutorialUI createTutorialUI(RenderSystem *renderer, vec2 pos)
{
	const float TUTORIAL_PANEL_WIDTH = 1128.f;
	const float TUTORIAL_PANEL_HEIGHT = 708.f;
	const float TUTORIAL_NEXT_WIDTH = 588.f;
	const float TUTORIAL_NEXT_HEIGHT = 96.f;
	const float TUTORIAL_SKIP_WIDTH = 360.f;
	const float TUTORIAL_SKIP_HEIGHT = 96.f;

	const float TUTORIAL_RATIO = 2.5;

	vec2 tutorial_size = {TUTORIAL_PANEL_WIDTH/TUTORIAL_RATIO, TUTORIAL_PANEL_HEIGHT/TUTORIAL_RATIO};
	vec2 next_size = {TUTORIAL_NEXT_WIDTH/TUTORIAL_RATIO, TUTORIAL_NEXT_HEIGHT/TUTORIAL_RATIO};
	vec2 skip_size = {TUTORIAL_SKIP_WIDTH/TUTORIAL_RATIO, TUTORIAL_SKIP_HEIGHT/TUTORIAL_RATIO};
	
	float padX = 80.f / TUTORIAL_RATIO;
    float padBottom = 76.f / TUTORIAL_RATIO;
    float left = pos.x - tutorial_size.x * 0.5f;
    float right = pos.x + tutorial_size.x * 0.5f;
    float bottom = pos.y + tutorial_size.y * 0.5f;

	vec2 next_position = {
		right - padX - next_size.x * 0.5f,
		bottom - padBottom - next_size.y * 0.5f
	};

	vec2 skip_position = {
		left + padX + skip_size.x * 0.5f,
		bottom - padBottom - skip_size.y * 0.5f
	};

	Entity panel = createSprite(renderer, pos, tutorial_size,
		TEXTURE_ASSET_ID::TUTORIAL_MOVE, RENDER_LAYER::TUTORIAL_PANEL);

	Entity next_btn = createSprite(renderer, next_position, next_size,
		TEXTURE_ASSET_ID::TUTORIAL_NEXT, RENDER_LAYER::TUTORIAL_BUTTON);

	Entity skip_btn = createSprite(renderer, skip_position, skip_size,
		TEXTURE_ASSET_ID::TUTORIAL_SKIP, RENDER_LAYER::TUTORIAL_BUTTON);
    return {panel, next_btn, skip_btn};
}