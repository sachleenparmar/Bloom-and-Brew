#include "world_init.hpp"
#include "flower_system.hpp"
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

	// setting animation values
	Animation &anim = registry.animations.emplace(entity);
	anim.columns = PLAYER_SHEET_FRAMES;
	anim.rows = PLAYER_SHEET_ROWS;
	
	anim.segments.push_back({
		{1,0,1,2},
		140.f,
		true
	});

	// create an empty Player component for our character
	registry.players.emplace(entity);
	registry.renderRequests.insert(
		entity,
		{TEXTURE_ASSET_ID::PLAYER,
		 EFFECT_ASSET_ID::TEXTURED,
		 GEOMETRY_BUFFER_ID::SPRITE,
		 RENDER_LAYER::WORLD});

	// The offset pushes the box down so its bottom edge lines up with the feet.
	const float legs_width = PLAYER_BB_WIDTH * 0.75f;
	const float legs_height = PLAYER_BB_HEIGHT * 0.55f;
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

Entity createFlower(RenderSystem *renderer, vec2 pos, TEXTURE_ASSET_ID texture, GrowthStage stage)
{
	Entity entity = createSprite(renderer, pos, {FLOWER_BB_WIDTH, FLOWER_BB_HEIGHT}, texture, RENDER_LAYER::WORLD);
	Flower &flower = registry.flowers.emplace(entity);
	flower.mature_texture = texture;

	if (texture == TEXTURE_ASSET_ID::FLOWER_BLUE)
	{
		flower.required_element = Element::WATER;
		flower.sprout_texture = TEXTURE_ASSET_ID::FLOWER_BLUE_SPROUTS;
		flower.bud_texture = TEXTURE_ASSET_ID::FLOWER_BLUE_BUD;
	}
	else if (texture == TEXTURE_ASSET_ID::FLOWER_RED)
	{
		flower.required_element = Element::FIRE;
		flower.sprout_texture = TEXTURE_ASSET_ID::FLOWER_RED_SPROUTS;
		flower.bud_texture = TEXTURE_ASSET_ID::FLOWER_RED_BUD;
	}
	else if (texture == TEXTURE_ASSET_ID::FLOWER_YELLOW)
	{
		flower.required_element = Element::LIGHTNING;
		flower.sprout_texture = TEXTURE_ASSET_ID::FLOWER_YELLOW_SPROUTS;
		flower.bud_texture = TEXTURE_ASSET_ID::FLOWER_YELLOW_BUD;
	}
	else if (texture == TEXTURE_ASSET_ID::FLOWER_WHITE)
	{
		flower.required_element = Element::ICE;
		flower.sprout_texture = TEXTURE_ASSET_ID::FLOWER_WHITE_SPROUTS;
		flower.bud_texture = TEXTURE_ASSET_ID::FLOWER_WHITE_BUD;
	}

	registry.colliders.insert(entity, {{ground_tile_size, ground_tile_size}, {0.f, 0.f}});
	FlowerSystem::setFlowerStage(entity, stage);
	return entity;
}

/* Create a seed bag */
Entity createSeed(RenderSystem *renderer, vec2 pos)
{
	Entity entity = createSprite(renderer, pos, {36.f, 42.f}, TEXTURE_ASSET_ID::SEED_BAG_BLUE, RENDER_LAYER::WORLD);
	registry.seeds.emplace(entity);
	registry.heights.emplace(entity);
	registry.pulses.emplace(entity);
	registry.pulses.get(entity).default_scale = {36.f, 42.f};
	return entity;
}

Entity createMaterial(RenderSystem *renderer, vec2 pos, MaterialType type)
{
	TEXTURE_ASSET_ID texture = TEXTURE_ASSET_ID::SEED_BAG_BLUE;
	switch (type)
	{
	case MaterialType::STONE:
		texture = TEXTURE_ASSET_ID::ROCK;
		break;
	case MaterialType::MUSHROOM:
		texture = TEXTURE_ASSET_ID::MUSHROOM;
		break;
	case MaterialType::WOOD:
		texture = TEXTURE_ASSET_ID::BRANCH;
		break;
	default:
		break;
	}

	Entity entity = createSprite(renderer, pos, {36.f, 42.f}, texture, RENDER_LAYER::WORLD);
	registry.materials.emplace(entity, Material{type});
	registry.heights.emplace(entity);
	registry.pulses.emplace(entity);
	registry.pulses.get(entity).default_scale = {36.f, 42.f};

	return entity;
}

// triangle fan around the rock's outline: centre vertex + rim vertices
static CollisionMesh makeRockMesh()
{
	const vec2 IMG_SIZE = {26.f, 28.f};
	const vec2 CENTRE_PX = {13.f, 14.f};
	const std::vector<vec2> outline_px = {
		{14, 0}, {19, 0}, {22, 3}, {22, 10}, {25, 14}, {25, 22}, {21, 25}, // top boulder, right side
		{8, 25},
		{1, 22},
		{0, 17},
		{1, 9},
		{3, 7},
		{7, 5},
		{11, 4}}; // bottom, left side

	CollisionMesh cm;
	cm.vertices.push_back(CENTRE_PX / IMG_SIZE - 0.5f);
	for (vec2 p : outline_px)
		cm.vertices.push_back(p / IMG_SIZE - 0.5f);

	const int RIM = (int)outline_px.size();
	for (int i = 0; i < RIM; i++)
	{
		cm.indices.push_back(0);
		cm.indices.push_back(1 + i);
		cm.indices.push_back(1 + (i + 1) % RIM);
	}
	return cm;
}

Entity createRock(RenderSystem *renderer, vec2 pos, bool small)
{	
	vec2 size = rockSize(small);
	Entity e = createSprite(renderer, pos, size, small ? TEXTURE_ASSET_ID::ROCK_SMALL : TEXTURE_ASSET_ID::ROCK, RENDER_LAYER::WORLD);
	registry.rocks.emplace(e);
	registry.rocks.get(e).small = small;
	
	registry.colliders.insert(e, {{ROCK_BB_WIDTH, ROCK_BB_HEIGHT}, {0.f, 0.f}});
	registry.solids.emplace(e);
	registry.collisionMeshes.insert(e, makeRockMesh());
	registry.breakables.emplace(e);
	registry.obstacles.emplace(e);
	registry.heights.emplace(e);
	registry.obstacles.get(e).can_pickup = true;

	return e;
}

Entity createMushroom(RenderSystem *renderer, vec2 pos)
{
	Entity e = createSprite(renderer, pos, {MUSHROOM_BB_WIDTH, MUSHROOM_BB_HEIGHT}, TEXTURE_ASSET_ID::MUSHROOM, RENDER_LAYER::WORLD);
	registry.mushrooms.emplace(e);
	registry.colliders.insert(e, {{MUSHROOM_BB_WIDTH/1.5, MUSHROOM_BB_WIDTH/1.5}, {0.f, 0.f}});
	registry.solids.emplace(e);
	registry.breakables.emplace(e);
	registry.obstacles.emplace(e);
	registry.heights.emplace(e);
	registry.obstacles.get(e).can_pickup = true;

	return e;
}

Entity createTree(RenderSystem *renderer, vec2 pos)
{
	Entity e = createSprite(renderer, pos -vec2(0,TREE_BB_WIDTH/2 + 15), {TREE_BB_WIDTH, TREE_BB_HEIGHT}, TEXTURE_ASSET_ID::TREE, RENDER_LAYER::WORLD);
	registry.trees.emplace(e);
	registry.colliders.insert(e, {{TREE_BB_WIDTH/5.3, TREE_BB_WIDTH/5.3}, {0.f, TREE_BB_WIDTH/2 +15}});
	registry.solids.emplace(e);
	registry.obstacles.emplace(e);
	registry.obstacles.get(e).can_pickup = false;
	registry.occlusionFades.emplace(e);
	Animation &anim = registry.animations.emplace(e);
	anim.columns = 3;
	anim.rows = 1;
	anim.segments.push_back({
		{0},
		140.f,
		true
	});
	anim.direction = (int) e %2;

	return e;
}

Entity createBranch(RenderSystem *renderer, vec2 pos)
{
	Entity e = createSprite(renderer, pos-vec2(0., ground_tile_size/2), {BRANCH_BB_WIDTH, BRANCH_BB_HEIGHT}, TEXTURE_ASSET_ID::BRANCH, RENDER_LAYER::WORLD);
	registry.branches.emplace(e);
	registry.colliders.insert(e, {{BRANCH_BB_WIDTH, BRANCH_BB_HEIGHT}, {0.f, 0.f}});
	registry.solids.emplace(e);
	registry.breakables.emplace(e);
	registry.obstacles.emplace(e);
	registry.heights.emplace(e);
	registry.obstacles.get(e).can_pickup = true;

	return e;
}

Entity createCraftingTable(RenderSystem *renderer, vec2 pos)
{
	vec2 size = {100.f, 96.f}; // keeps the image's 778x744 shape
	Entity e = createSprite(renderer, pos - vec2(0,15), size, TEXTURE_ASSET_ID::CRAFTING_TABLE, RENDER_LAYER::WORLD);
	registry.colliders.insert(e, {size, {0.f, 15.f}});
	registry.solids.emplace(e);
	registry.craftingTables.emplace(e);
	return e;
}

// plain white panel covering the screen, leaving a border of the game visible
// will be updated to have all the ui stuff needed
// plain coloured rectangle that belongs to the crafting menu
static Entity addMenuRect(vec2 pos, vec2 size, vec3 color, RENDER_LAYER layer = RENDER_LAYER::UI)
{
	Entity e = Entity();
	Motion &m = registry.motions.emplace(e);
	m.position = pos;
	m.scale = size;
	registry.colors.insert(e, color);
	registry.renderRequests.insert(e, {TEXTURE_ASSET_ID::TEXTURE_COUNT,
									   EFFECT_ASSET_ID::EGG,
									   GEOMETRY_BUFFER_ID::RAIN_DROP,
									   layer});
	registry.craftingMenus.emplace(e);
	return e;
}

// sprite that belongs to the crafting menu
static Entity addMenuIcon(RenderSystem *renderer, vec2 pos, TEXTURE_ASSET_ID texture, vec3 tint)
{
    Entity e = createSprite(renderer, pos, {36.f, 42.f}, texture, RENDER_LAYER::UI);

    if (texture == TEXTURE_ASSET_ID::TORCH_RED ||
        texture == TEXTURE_ASSET_ID::TORCH_BLUE ||
        texture == TEXTURE_ASSET_ID::TORCH_YELLOW ||
        texture == TEXTURE_ASSET_ID::TORCH_WHITE)
    {
        Animation &anim = registry.animations.emplace(e);
        anim.columns = 1;
        anim.rows = 8;
        anim.row = 0;
    }

    registry.colors.insert(e, tint);
    registry.craftingMenus.emplace(e);
    return e;
}

// white panel with one row per recipe: ingredients + tally -> arrow -> potion, then a craft button
// will be fixed to look nicer after i ensure it actually works
Entity createCraftingMenu(RenderSystem *renderer, vec2 center, const bool can_craft[NUM_RECIPES])
{
	const float BORDER = 80.f;
	const vec3 DARK = {0.2f, 0.2f, 0.2f};

	// panel first so everything else draws on top of it
	Entity panel = addMenuRect(center, {window_width_px - 2 * BORDER, window_height_px - 2 * BORDER},
							   {1.f, 1.f, 1.f}, RENDER_LAYER::MENU_BG);

	for (int i = 0; i < NUM_RECIPES; i++)
	{
		const Recipe &r = RECIPES[i];
		float y = center.y - 247.5f + i * 55.f;

		for (size_t ingredient_index = 0; ingredient_index < r.ingredients.size(); ingredient_index++)
		{
			const Recipe::Ingredient &ingredient = r.ingredients[ingredient_index];
			const float x = center.x - 300.f + static_cast<float>(ingredient_index) * 100.f;
			const vec2 ingredient_pos = {x, y};
			addMenuIcon(renderer, ingredient_pos, ingredient.texture, ingredient.tint);
			for (int t = 0; t < ingredient.count; t++)
			{
				const float pip_offset = (t - (ingredient.count - 1) / 2.f) * 10.f;
				addMenuRect(ingredient_pos + vec2(pip_offset, 28.f), {4.f, 12.f}, DARK);
			}
		}

		// arrow: shaft plus a stepped triangle head (no rotation in the renderer yet)
		float ax = center.x - 75.f;
		addMenuRect({ax, y}, {60.f, 6.f}, DARK);
		addMenuRect({ax + 32.f, y}, {4.f, 24.f}, DARK);
		addMenuRect({ax + 36.f, y}, {4.f, 16.f}, DARK);
		addMenuRect({ax + 40.f, y}, {4.f, 8.f}, DARK);

		// resulting potion
		addMenuIcon(renderer, {center.x + 100.f, y}, r.potion_texture, r.potion_tint);

		// craft button: green if the player has enough seeds, grey if not
		vec3 col = can_craft[i] ? vec3(0.3f, 0.8f, 0.3f) : vec3(0.7f, 0.7f, 0.7f);
		Entity button = addMenuRect({center.x + 300.f, y}, {90.f, 50.f}, col);
		registry.craftingButtons.emplace(button, CraftingButton{i});
	}
	return panel;
}

Entity createLine(vec2 position, vec2 scale)
{
	Entity entity = Entity();

	// Store a reference to the potentially re-used mesh object (the value is stored in the resource cache)
	registry.renderRequests.insert(
		entity, {TEXTURE_ASSET_ID::TEXTURE_COUNT,
				 EFFECT_ASSET_ID::EGG,
				 GEOMETRY_BUFFER_ID::DEBUG_LINE,
				 RENDER_LAYER::OVERLAY});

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
									   RENDER_LAYER::RAIN});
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
											RENDER_LAYER::GRASS});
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
	for (int row = 0; row < garden_rows; ++row)
	{
		for (int column = 0; column < garden_columns; ++column)
		{
			vec2 position = world_bounds.min + vec2((column + 0.5f) * ground_tile_size,
													(row + 0.5f) * ground_tile_size);
			createGrassTile(position, row, column);
		}
	}
}

/* Potion System */
Entity createPotion(RenderSystem *renderer, vec2 pos, TEXTURE_ASSET_ID texture)
{
	Entity e = createSprite(renderer, pos, {POTION_BB_WIDTH, POTION_BB_HEIGHT}, texture, RENDER_LAYER::WORLD);
	registry.potions.emplace(e);
	registry.heights.emplace(e);
	//registry.colliders.insert(e, {{POTION_BB_WIDTH, POTION_BB_HEIGHT}, {0.f, 8.f}}); potions dont need collider
	/* KNX : No need to add solid component into potion*/
	// registry.solids.emplace(e);
	return e;
}

Entity createPreviewDot(vec2 dot_scale, float time_fraction)
{
	auto entity = Entity();

	registry.renderRequests.insert(entity, {TEXTURE_ASSET_ID::TEXTURE_COUNT,
											EFFECT_ASSET_ID::EGG,
											GEOMETRY_BUFFER_ID::RAIN_DROP,
											RENDER_LAYER::WORLD});

	Motion &motion = registry.motions.emplace(entity);
	motion.scale = dot_scale;
	ThrowingDotPreview &preview_dot = registry.previewDots.emplace(entity);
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
	registry.shooables.emplace(e);
	registry.colliders.insert(e, {{PLANT_EATER_BB_WIDTH/8, PLANT_EATER_BB_WIDTH/8}, {0.f, PLANT_EATER_BB_HEIGHT/2}});
	registry.solids.emplace(e);
	Animation &anim = registry.animations.emplace(e);

	anim.columns = 8;
	anim.rows = 2;

	// Walking: 2 frames, columns 0–3
	anim.segments.push_back({
		{0, 1},
		200.f,
		true,
		0
	});

	// Sleeping: 2 frames, columns 4–7
	anim.segments.push_back({
		{0, 1},
		400.f,
		true,
		4
	});
	return e;
}

Entity createPlantDrainer(RenderSystem *renderer, vec2 pos)
{
	Entity e = createPlantEater(renderer, pos);
	registry.plantEaters.get(e).drains = true;
	registry.renderRequests.get(e).used_texture = TEXTURE_ASSET_ID::SLIME_WHITE;
	return e;
}

Entity createObstacleCreator(RenderSystem *renderer, vec2 pos)
{
	// Placeholder art
	Entity e = createSprite(renderer, pos, {OBSTACLE_CREATOR_BB_WIDTH, OBSTACLE_CREATOR_BB_HEIGHT}, TEXTURE_ASSET_ID::MUSHROOM_ENEMY, RENDER_LAYER::WORLD);
	registry.obstacleCreators.emplace(e);
	registry.colliders.insert(e, {{OBSTACLE_CREATOR_BB_WIDTH/2, OBSTACLE_CREATOR_BB_WIDTH/2}, {0.f, OBSTACLE_CREATOR_BB_HEIGHT/3}});
	registry.solids.emplace(e);
	registry.paths.emplace(e);
	registry.feedables.emplace(e);
	Animation &anim = registry.animations.emplace(e);

	anim.columns = 8;
	anim.rows = 3;

	// Walking: 3 frames, columns 0–3
	anim.segments.push_back({
		{0, 1, 2},
		200.f,
		true,
		0
	});

	// Sleeping: 2 frames, columns 4–7
	anim.segments.push_back({
		{0, 1},
		400.f,
		true,
		4
	});

	return e;
}


/* Tutorial */
const float TUTORIAL_RATIO = 2.5;

TutorialUI createTutorialUI(RenderSystem *renderer, vec2 pos)
{
	const float TUTORIAL_PANEL_WIDTH = 1128.f;
	const float TUTORIAL_PANEL_HEIGHT = 708.f;
	const float TUTORIAL_NEXT_WIDTH = 588.f;
	const float TUTORIAL_NEXT_HEIGHT = 96.f;
	const float TUTORIAL_SKIP_WIDTH = 360.f;
	const float TUTORIAL_SKIP_HEIGHT = 96.f;


	vec2 tutorial_size = {TUTORIAL_PANEL_WIDTH/TUTORIAL_RATIO, TUTORIAL_PANEL_HEIGHT/TUTORIAL_RATIO};
	vec2 next_size = {TUTORIAL_NEXT_WIDTH/TUTORIAL_RATIO, TUTORIAL_NEXT_HEIGHT/TUTORIAL_RATIO};
	vec2 skip_size = {TUTORIAL_SKIP_WIDTH/TUTORIAL_RATIO, TUTORIAL_SKIP_HEIGHT/TUTORIAL_RATIO};
	vec2 goal_size = {TUTORIAL_PANEL_WIDTH/TUTORIAL_RATIO, TUTORIAL_PANEL_HEIGHT/TUTORIAL_RATIO};

	Entity panel = createSprite(renderer, pos, tutorial_size,
		TEXTURE_ASSET_ID::TUTORIAL_MOVE, RENDER_LAYER::TUTORIAL_PANEL);

	Entity next_btn = createSprite(renderer, pos, next_size,
		TEXTURE_ASSET_ID::TUTORIAL_NEXT, RENDER_LAYER::TUTORIAL_BUTTON);

	Entity skip_btn = createSprite(renderer, pos, skip_size,
		TEXTURE_ASSET_ID::TUTORIAL_SKIP, RENDER_LAYER::TUTORIAL_BUTTON);

	vec2 goal_position = vec2(20.f, 20.f) + goal_size * 0.5f;

	Entity goal = createSprite( renderer, goal_position, goal_size,
		TEXTURE_ASSET_ID::TUTORIAL_GOAL_MOVE, RENDER_LAYER::TUTORIAL_PANEL
	);

	registry.screenSpaceUIs.emplace(goal);
	registry.renderRequests.remove(goal);

	TutorialUI ui = {panel, next_btn, skip_btn, goal};

	positionTutorialUI(ui, pos);

    return ui;
}

/* Helper function to calculate tutorial UI position */
void positionTutorialUI(const TutorialUI &ui, vec2 panel_pos)
{
	Motion& panel_motion = registry.motions.get(ui.panel);
	Motion& next_motion = registry.motions.get(ui.next_btn);
	Motion& skip_motion = registry.motions.get(ui.skip_btn);

	panel_motion.position = panel_pos;
	
	float padX = 80.f / TUTORIAL_RATIO;
    float padBottom = 76.f / TUTORIAL_RATIO;
    float left = panel_pos.x - panel_motion.scale.x * 0.5f;
    float right = panel_pos.x + panel_motion.scale.x * 0.5f;
    float bottom = panel_pos.y + panel_motion.scale.y * 0.5f;

	vec2 next_position = {
		right - padX - next_motion.scale.x * 0.5f,
		bottom - padBottom - next_motion.scale.y * 0.5f
	};

	vec2 skip_position = {
		left + padX + skip_motion.scale.x * 0.5f,
		bottom - padBottom - skip_motion.scale.y * 0.5f
	};

	next_motion.position = next_position;
	skip_motion.position = skip_position;
}

Entity createResultsMenu(vec2 center)
{
	const float BORDER = 80.f;
	addMenuRect(center, {window_width_px - 2 * BORDER, window_height_px - 2 * BORDER},
				{1.f, 1.f, 1.f}, RENDER_LAYER::MENU_BG);
	Entity button = addMenuRect({center.x, center.y + 200.f}, {240.f, 50.f}, {0.3f, 0.8f, 0.3f});
	registry.craftingButtons.emplace(button, CraftingButton{-1});
	return button;
}

Entity createPreviewEntity(Entity source, vec2 position)
{
    Motion motion = registry.motions.get(source);
    RenderRequest render_request = registry.renderRequests.get(source);

    motion.position = position;
    motion.velocity = vec2(0.f);
    render_request.layer = RENDER_LAYER::WORLD;

	if (registry.seeds.has(source)) {
        motion.scale = vec2(42.f, 42.f);

        render_request.used_texture = getSproutTexture(render_request.used_texture);
		render_request.layer = RENDER_LAYER::GROUND;//flat
    }

    Entity preview_entity;

    registry.motions.insert(preview_entity, motion);
    registry.renderRequests.insert(preview_entity, render_request);
    registry.previewPlacement.emplace(preview_entity);

    return preview_entity;
}

TEXTURE_ASSET_ID getSproutTexture(TEXTURE_ASSET_ID seed_bag_texture){
	switch(seed_bag_texture){
		case TEXTURE_ASSET_ID::SEED_BAG_BLUE:
            return TEXTURE_ASSET_ID::FLOWER_BLUE_SPROUTS;

        case TEXTURE_ASSET_ID::SEED_BAG_RED:
            return TEXTURE_ASSET_ID::FLOWER_RED_SPROUTS;

        case TEXTURE_ASSET_ID::SEED_BAG_YELLOW:
            return TEXTURE_ASSET_ID::FLOWER_YELLOW_SPROUTS;

        case TEXTURE_ASSET_ID::SEED_BAG_WHITE:
            return TEXTURE_ASSET_ID::FLOWER_WHITE_SPROUTS;
        default:
            return seed_bag_texture;
	}
}