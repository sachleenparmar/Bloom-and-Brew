#include "ui_layout.hpp"
#include "world_init.hpp"
#include "flower_system.hpp"
#include "tiny_ecs_registry.hpp"
#include <algorithm>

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

	anim.segments.push_back({{1, 0, 1, 2},
							 140.f,
							 true});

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
	return entity;
}

// one of a material's art variants, picked at random
static TEXTURE_ASSET_ID random_material_texture(MaterialType type)
{
	TEXTURE_ASSET_ID texture = TEXTURE_ASSET_ID::SEED_BAG_BLUE;
	int amount = 1;
	switch (type)
	{
	case MaterialType::STONE:
		texture = TEXTURE_ASSET_ID::STONE_ICON;
		amount = 2;
		break;
	case MaterialType::MUSHROOM:
		texture = TEXTURE_ASSET_ID::MUSHROOM_ICON;
		break;
	case MaterialType::WOOD:
		texture = TEXTURE_ASSET_ID::WOOD_ICON;
		amount = 2;
		break;
	case MaterialType::STAR_FRAGMENT:
	{
		const TEXTURE_ASSET_ID options[] = {TEXTURE_ASSET_ID::SPACE_GEMINI, TEXTURE_ASSET_ID::SPACE_LIBRA,
											TEXTURE_ASSET_ID::SPACE_PISCES, TEXTURE_ASSET_ID::SPACE_SPARK};
		texture = options[rand() % 4];
		break;
	}
	case MaterialType::CRYSTAL:
	{
		const TEXTURE_ASSET_ID options[] = {TEXTURE_ASSET_ID::CRYSTAL_PINK, TEXTURE_ASSET_ID::CRYSTAL_VIOLET,
											TEXTURE_ASSET_ID::CRYSTAL_YELLOW_GREEN};
		texture = options[rand() % 3];
		break;
	}
	case MaterialType::CORAL:
	{
		// no reef here: the big reef is the underwater object you break to get these
		const TEXTURE_ASSET_ID options[] = {TEXTURE_ASSET_ID::UNDERWATER_BLUE_CORAL, TEXTURE_ASSET_ID::UNDERWATER_PEARL_SHELL,
											TEXTURE_ASSET_ID::UNDERWATER_STARFISH, TEXTURE_ASSET_ID::UNDERWATER_SHELL};
		texture = options[rand() % 4];
		break;
	}
	case MaterialType::FAIRY_DUST:
	{
		const TEXTURE_ASSET_ID options[] = {TEXTURE_ASSET_ID::FAIRY_JAR_BLUE, TEXTURE_ASSET_ID::FAIRY_JAR_RED,
											TEXTURE_ASSET_ID::FAIRY_JAR_GREEN};
		texture = options[rand() % 3];
		break;
	}
	default:
		break;
	}
	return texture;
}

MaterialType biome_material(int biome)
{
	return (biome >= 1 && biome <= 4) ? (MaterialType)((int)MaterialType::STAR_FRAGMENT + biome - 1) : MaterialType::NONE;
}

// Big art for each biome's breakable object. It's different from the material art on purpose:
// the small items (star fragments, crystal shards, coral, fairy jars) only show up once one of these breaks.
struct BiomeObjectArt
{
	int biome;
	TEXTURE_ASSET_ID texture;
	vec2 art_px; // trimmed image size
	float scale;
};

// everything in a biome except its one scenery piece (BIOME_DECOR in world_system.cpp) is breakable.
static const BiomeObjectArt BIOME_OBJECT_ART[] = {
	// Space (scenery: the big blue star, space_star_cyan)
	{1, TEXTURE_ASSET_ID::DECOR_SPACE_ASTEROID_A, {31, 31}, 2.f},
	{1, TEXTURE_ASSET_ID::DECOR_SPACE_ASTEROID_B, {60, 30}, 1.6f},
	{1, TEXTURE_ASSET_ID::DECOR_SPACE_ASTEROID_C, {25, 18}, 2.4f},
	{1, TEXTURE_ASSET_ID::DECOR_SPACE_MOON_PURPLE, {32, 32}, 1.3f},
	{1, TEXTURE_ASSET_ID::DECOR_SPACE_MOON_SAND, {32, 32}, 1.3f},
	{1, TEXTURE_ASSET_ID::DECOR_SPACE_MOON_RED, {32, 32}, 1.3f},
	{1, TEXTURE_ASSET_ID::DECOR_SPACE_STAR_RED, {30, 27}, 1.3f},
	{1, TEXTURE_ASSET_ID::DECOR_SPACE_STAR_YELLOW, {31, 29}, 1.3f},
	{1, TEXTURE_ASSET_ID::DECOR_SPACE_STAR_PINK, {32, 29}, 1.3f},
	{1, TEXTURE_ASSET_ID::DECOR_SPACE_PLANET_BLUE, {64, 64}, 1.15f},
	{1, TEXTURE_ASSET_ID::DECOR_SPACE_PLANET_TEAL, {64, 64}, 0.95f}, // smaller than the blue one so they're not twins
	// Crystal Caves (scenery: the big pink crystal)
	{2, TEXTURE_ASSET_ID::DECOR_CRYSTAL_BLUE, {50, 47}, 1.5f},
	{2, TEXTURE_ASSET_ID::DECOR_CRYSTAL_DARK_RED, {41, 38}, 1.6f},
	{2, TEXTURE_ASSET_ID::DECOR_CRYSTAL_YELLOW, {53, 59}, 1.4f},
	{2, TEXTURE_ASSET_ID::DECOR_CRYSTAL_VIOLET, {38, 39}, 1.8f},
	{2, TEXTURE_ASSET_ID::DECOR_CRYSTAL_YELLOW_GREEN, {55, 50}, 1.4f},
	// Underwater (scenery: the mermaid statue)
	{3, TEXTURE_ASSET_ID::UNDERWATER_REEF, {64, 64}, 1.1f},
	{3, TEXTURE_ASSET_ID::DECOR_UNDERWATER_ANCHOR, {56, 48}, 1.2f},
	{3, TEXTURE_ASSET_ID::DECOR_UNDERWATER_CRAB, {137, 104}, 0.5f}, // was 0.9 as scenery, looked too big
	{3, TEXTURE_ASSET_ID::DECOR_UNDERWATER_BROKEN_COLUMN, {83, 94}, 0.85f},
	// Fairy Grove (scenery: the gazebo)
	{4, TEXTURE_ASSET_ID::DECOR_FAIRY_CURVED_TREE, {54, 60}, 1.3f},
	{4, TEXTURE_ASSET_ID::DECOR_FAIRY_LIGHT_BALLS_TREE, {45, 70}, 1.3f},
	{4, TEXTURE_ASSET_ID::DECOR_FAIRY_TREE_IDOL, {93, 94}, 1.2f},
};

Entity createBiomeObject(RenderSystem *renderer, vec2 pos, int biome)
{
	std::vector<const BiomeObjectArt *> options;
	for (const BiomeObjectArt &art : BIOME_OBJECT_ART)
		if (art.biome == biome)
			options.push_back(&art);
	const BiomeObjectArt &art = *options[rand() % options.size()];
	const vec2 size = art.art_px * art.scale;

	Entity e = createObject(renderer, ObjectType::BIOME_OBJECT, pos);
	Motion &m = registry.motions.get(e);
	m.scale = size;
	// stand on the tile: the bottom of the art sits near the bottom of the tile, so tall art rises above it
	m.sprite_offset = {0.f, ground_tile_size * 0.35f - size.y * 0.5f};
	registry.renderRequests.get(e).used_texture = art.texture;
	registry.breakables.get(e).drop = biome_material(biome);
	registry.biomeObjects.emplace(e, BiomeObject{biome});
	return e;
}

Entity createMaterial(RenderSystem *renderer, vec2 pos, MaterialType type)
{
	const TEXTURE_ASSET_ID texture = random_material_texture(type);

	// biome items fill a whole grid tile, the original materials are slightly tall
	const bool biome_material = type >= MaterialType::STAR_FRAGMENT && type <= MaterialType::FAIRY_DUST;
	// star fragments and crystals share art style with the space/crystal decorations, so keep them small to tell apart
	const bool small_biome_material = type == MaterialType::STAR_FRAGMENT || type == MaterialType::CRYSTAL;
	const vec2 size = small_biome_material ? vec2(ground_tile_size * 0.55f)
					  : biome_material	   ? vec2(ground_tile_size)
										   : vec2(36.f, 42.f);

	Entity entity = createSprite(renderer, pos, size, texture, RENDER_LAYER::WORLD);
	registry.materials.emplace(entity, Material{type});
	registry.materials.get(entity).amount = 1;
	registry.heights.emplace(entity);
	registry.pulses.emplace(entity);
	registry.pulses.get(entity).default_scale = size;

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

// add a new object type here
ObjectDef getObjectDef(ObjectType type)
{
	switch (type)
	{
	case ObjectType::ROCK:
		return {TEXTURE_ASSET_ID::ROCK, {ROCK_BB_WIDTH, ROCK_BB_HEIGHT}, {ROCK_BB_WIDTH, ROCK_BB_HEIGHT}, {0.f, 0.f}, {0.f, 0.f}, true, false, true, MaterialType::STONE};
	case ObjectType::ROCK_SMALL:
		return {TEXTURE_ASSET_ID::ROCK_SMALL, {ROCK_SMALL_BB_WIDTH, ROCK_SMALL_BB_HEIGHT}, {ROCK_BB_WIDTH, ROCK_BB_HEIGHT}, {0.f, 0.f}, {0.f, 0.f}, true, false, true, MaterialType::STONE};
	case ObjectType::MUSHROOM:
		return {TEXTURE_ASSET_ID::MUSHROOM, {MUSHROOM_BB_WIDTH, MUSHROOM_BB_HEIGHT}, {MUSHROOM_BB_WIDTH / 1.5f, MUSHROOM_BB_WIDTH / 1.5f}, {0.f, 0.f}, {0.f, -MUSHROOM_BB_WIDTH / 3.f}, true, false, true, MaterialType::MUSHROOM};
	case ObjectType::BRANCH:
		return {TEXTURE_ASSET_ID::BRANCH, {BRANCH_BB_WIDTH, BRANCH_BB_HEIGHT}, {BRANCH_BB_WIDTH, BRANCH_BB_HEIGHT}, {0.f, 0.f}, {0.f, 0.f}, true, false, true, MaterialType::WOOD};
	case ObjectType::BIOME_OBJECT:
		return {TEXTURE_ASSET_ID::SPACE_SPARK, vec2(ground_tile_size * 1.15f), vec2(ground_tile_size * 0.8f), {0.f, 0.f}, {0.f, 0.f}, true, false, true, MaterialType::STAR_FRAGMENT};
	case ObjectType::CRAFTING_TABLE:
		return {TEXTURE_ASSET_ID::CRAFTING_TABLE, {100.f, 96.f}, {90.f, 90.f}, {0.f, 0.f}, {0.f, -15.f}, true, false, false, MaterialType::NONE};
	case ObjectType::TREE:
		return {TEXTURE_ASSET_ID::TREE, {TREE_BB_WIDTH, TREE_BB_HEIGHT}, {TREE_BB_WIDTH / 5.3f, TREE_BB_WIDTH / 5.3f}, {0.f, 0.f}, {0.f, -(TREE_BB_WIDTH / 2.f + 15.f)}, true, false, false, MaterialType::NONE};
	}
}

// creates an object from its type
Entity createObject(RenderSystem *renderer, ObjectType type, vec2 pos)
{
	const ObjectDef def = getObjectDef(type);

	Entity e = createSprite(renderer, pos, def.size, def.texture, RENDER_LAYER::WORLD);
	registry.colliders.insert(e, {def.collider_size, def.collider_offset}); // still used for clicking and placement checks
	if (def.solid)
		registry.solids.emplace(e);
	registry.objects.emplace(e);
	registry.objects.get(e).can_pickup = def.can_pickup;
	registry.objects.get(e).solid = def.solid;
	registry.motions.get(e).sprite_offset = def.sprite_offset;

	if (def.breakable)
		registry.breakables.insert(e, {def.drop}); // breakable

	if (def.can_pickup)
		registry.heights.emplace(e); // pickupable

	return e;
}

Entity createRock(RenderSystem *renderer, vec2 pos, bool small)
{
	Entity e = createObject(renderer, small ? ObjectType::ROCK_SMALL : ObjectType::ROCK, pos);
	registry.rocks.emplace(e);
	registry.rocks.get(e).small = small;
	registry.collisionMeshes.insert(e, makeRockMesh());
	return e;
}

Entity createMushroom(RenderSystem *renderer, vec2 pos)
{
	Entity e = createObject(renderer, ObjectType::MUSHROOM, pos);
	registry.mushrooms.emplace(e);
	return e;
}

Entity createTree(RenderSystem *renderer, vec2 pos)
{
	Entity e = createObject(renderer, ObjectType::TREE, pos);
	registry.trees.emplace(e);
	registry.occlusionFades.emplace(e);
	Animation &anim = registry.animations.emplace(e);
	anim.columns = 3;
	anim.rows = 1;
	anim.segments.push_back({{0},
							 140.f,
							 true});
	anim.direction = (int)e % 2;
	return e;
}

Entity createBranch(RenderSystem *renderer, vec2 pos)
{
	Entity e = createObject(renderer, ObjectType::BRANCH, pos);
	registry.branches.emplace(e);
	return e;
}

Entity createCraftingTable(RenderSystem *renderer, vec2 pos)
{
	Entity e = createObject(renderer, ObjectType::CRAFTING_TABLE, pos);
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
static Entity addMenuIcon(RenderSystem *renderer, vec2 pos, TEXTURE_ASSET_ID texture, vec3 tint, int count = 0)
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
	else if (texture == TEXTURE_ASSET_ID::WOOD_FENCE ||
			 texture == TEXTURE_ASSET_ID::WOOD_PATH)
	{
		Animation &anim = registry.animations.emplace(e);
		anim.columns = 4;
		anim.rows = 4;
		anim.row = texture == TEXTURE_ASSET_ID::WOOD_FENCE ? 3 : 1;
	}
	else if (texture == TEXTURE_ASSET_ID::FENCE_GATE)
	{
		Animation &anim = registry.animations.emplace(e);
		anim.columns = 1;
		anim.rows = 4;
		anim.row = 3;
	}

	registry.colors.insert(e, tint);
	registry.craftingMenus.emplace(e).count = count;
	return e;
}

static Entity addMenuTexture(RenderSystem *renderer, vec2 pos, vec2 size, TEXTURE_ASSET_ID texture)
{
	Entity e = createSprite(renderer, pos, size, texture, RENDER_LAYER::UI);
	registry.craftingMenus.emplace(e);
	return e;
}

// panel with one row per recipe: ingredients + tally -> arrow -> potion, then a craft button
Entity createCraftingMenu(RenderSystem *renderer, vec2 center, const bool can_craft[NUM_RECIPES],
						  int first_recipe_index)
{
	const float BORDER = 80.f;
	const vec3 DARK = {0.2f, 0.2f, 0.2f};
	const int max_first_recipe = NUM_RECIPES - CRAFTING_VISIBLE_RECIPES;
	first_recipe_index = std::max(0, std::min(first_recipe_index, max_first_recipe));

	// panel first so everything else draws on top of it
	Entity panel = createSprite(renderer, center,
								{window_width_px - 2 * BORDER, window_height_px - 2 * BORDER},
								TEXTURE_ASSET_ID::UI_PANEL_PLAIN, RENDER_LAYER::MENU_BG);
	registry.craftingMenus.emplace(panel);

	const TEXTURE_ASSET_ID resource_textures[] = {
		TEXTURE_ASSET_ID::SEED_BAG_BLUE,
		TEXTURE_ASSET_ID::SEED_BAG_RED,
		TEXTURE_ASSET_ID::SEED_BAG_YELLOW,
		TEXTURE_ASSET_ID::SEED_BAG_WHITE,
		TEXTURE_ASSET_ID::ROCK,
		TEXTURE_ASSET_ID::MUSHROOM,
		TEXTURE_ASSET_ID::BRANCH};
	for (int i = 0; i < 7; ++i)
	{
		const float y = center.y - 3.f * 48.f + i * 48.f;
		addMenuIcon(renderer, {center.x - 500.f, y}, resource_textures[i], {1.f, 1.f, 1.f});
	}

	for (int i = first_recipe_index; i < first_recipe_index + CRAFTING_VISIBLE_RECIPES; i++)
	{
		const Recipe &r = RECIPES[i];
		const float y = center.y - (CRAFTING_VISIBLE_RECIPES - 1) * CRAFTING_ROW_SPACING / 2.f +
						(i - first_recipe_index) * CRAFTING_ROW_SPACING;

		for (size_t ingredient_index = 0; ingredient_index < r.ingredients.size(); ingredient_index++)
		{
			const Recipe::Ingredient &ingredient = r.ingredients[ingredient_index];
			const float x = center.x - 300.f + static_cast<float>(ingredient_index) * 100.f;
			const vec2 ingredient_pos = {x, y};
			addMenuIcon(renderer, ingredient_pos, ingredient.texture, ingredient.tint, ingredient.count);
		}

		// arrow: shaft plus a stepped triangle head (no rotation in the renderer yet)
		float ax = center.x - 75.f;
		addMenuRect({ax, y}, {60.f, 6.f}, DARK);
		addMenuRect({ax + 32.f, y}, {4.f, 24.f}, DARK);
		addMenuRect({ax + 36.f, y}, {4.f, 16.f}, DARK);
		addMenuRect({ax + 40.f, y}, {4.f, 8.f}, DARK);

		// resulting potion
		addMenuIcon(renderer, {center.x + 100.f, y}, r.potion_texture, r.potion_tint);

		// craft button: green when available and red when ingredients are missing
		const TEXTURE_ASSET_ID button_texture = can_craft[i]
													? TEXTURE_ASSET_ID::UI_BTN_GREEN
													: TEXTURE_ASSET_ID::UI_BTN_RED;
		Entity button = addMenuTexture(renderer, {center.x + 300.f, y}, {90.f, 50.f}, button_texture);
		registry.craftingButtons.emplace(button, CraftingButton{i});
	}

	const float thumb_height = CRAFTING_SCROLLBAR_HEIGHT * CRAFTING_VISIBLE_RECIPES / NUM_RECIPES;
	const float thumb_travel = CRAFTING_SCROLLBAR_HEIGHT - thumb_height;
	const float scroll_progress = max_first_recipe > 0
									  ? static_cast<float>(first_recipe_index) / max_first_recipe
									  : 0.f;
	const float thumb_y = center.y - CRAFTING_SCROLLBAR_HEIGHT / 2.f + thumb_height / 2.f +
						  scroll_progress * thumb_travel;
	addMenuTexture(renderer, {center.x + CRAFTING_SCROLLBAR_X_OFFSET, center.y},
				   {CRAFTING_SCROLLBAR_WIDTH, CRAFTING_SCROLLBAR_HEIGHT}, TEXTURE_ASSET_ID::UI_BTN_WOOD);
	addMenuTexture(renderer, {center.x + CRAFTING_SCROLLBAR_X_OFFSET, thumb_y},
				   {CRAFTING_SCROLLBAR_WIDTH, thumb_height}, TEXTURE_ASSET_ID::UI_BTN_PAPER);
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
	// registry.colliders.insert(e, {{POTION_BB_WIDTH, POTION_BB_HEIGHT}, {0.f, 8.f}}); potions dont need collider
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
	registry.heights.emplace(e); // for the hop when shooed
	registry.colliders.insert(e, {{PLANT_EATER_BB_WIDTH / 8, PLANT_EATER_BB_WIDTH / 8}, {0.f, PLANT_EATER_BB_HEIGHT / 2}});
	registry.solids.emplace(e);
	Animation &anim = registry.animations.emplace(e);

	anim.columns = 8;
	anim.rows = 2;

	// Walking: 2 frames, columns 0–3
	anim.segments.push_back({{0, 1},
							 200.f,
							 true,
							 0});

	// Sleeping: 2 frames, columns 4–7
	anim.segments.push_back({{0, 1},
							 400.f,
							 true,
							 4});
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
	registry.colliders.insert(e, {{OBSTACLE_CREATOR_BB_WIDTH / 2, OBSTACLE_CREATOR_BB_WIDTH / 2}, {0.f, OBSTACLE_CREATOR_BB_HEIGHT / 3}});
	registry.solids.emplace(e);
	registry.paths.emplace(e);
	registry.feedables.emplace(e);
	Animation &anim = registry.animations.emplace(e);

	anim.columns = 8;
	anim.rows = 3;

	// Walking: 3 frames, columns 0–3
	anim.segments.push_back({{0, 1, 2},
							 200.f,
							 true,
							 0});

	// Sleeping: 2 frames, columns 4–7
	anim.segments.push_back({{0, 1},
							 400.f,
							 true,
							 4});

	return e;
}

Entity createBiomeCreator(RenderSystem *renderer, vec2 pos, int biome, vec3 tint)
{
	// Placeholder art: the obstacle creator sprite, tinted to match its biome
	Entity e = createSprite(renderer, pos, {OBSTACLE_CREATOR_BB_WIDTH, OBSTACLE_CREATOR_BB_HEIGHT}, TEXTURE_ASSET_ID::MUSHROOM_ENEMY, RENDER_LAYER::WORLD);
	registry.biomeCreators.emplace(e, BiomeCreator{biome, pos});
	registry.colliders.insert(e, {{OBSTACLE_CREATOR_BB_WIDTH / 2, OBSTACLE_CREATOR_BB_WIDTH / 2}, {0.f, OBSTACLE_CREATOR_BB_HEIGHT / 3}});
	registry.solids.emplace(e);
	
	Animation &anim = registry.animations.emplace(e);
	anim.columns = 8;
	anim.rows = 3;
	anim.segments.push_back({{0, 1, 2}, 200.f, true, 0});
	anim.play = false;

	return e;
}

// pos is where the decoration touches the ground; big ones block the player like trees
Entity createBiomeDecor(RenderSystem *renderer, vec2 pos, TEXTURE_ASSET_ID texture, vec2 size, bool big)
{
	Entity e = createSprite(renderer, pos, size, texture, RENDER_LAYER::WORLD);
	registry.motions.get(e).sprite_offset = {0.f, -size.y / 2.f};
	registry.biomeDecors.emplace(e, BiomeDecor{big});
	if (size.x >= ground_tile_size)
	{
		registry.colliders.insert(e, {vec2(size.x * 0.5f, ground_tile_size * 0.5f), {0.f, 0.f}});
		registry.solids.emplace(e);
	}
	if (big)
		registry.occlusionFades.emplace(e);
	return e;
}

/* Tutorial */
TutorialUI createTutorialUI(RenderSystem *renderer)
{
	const UIRect instruction = getTutorialInstructionRect();
	Entity panel = createSprite(renderer, instruction.position + instruction.size / 2.f, instruction.size,
								TEXTURE_ASSET_ID::TUTORIAL_MOVE, RENDER_LAYER::TUTORIAL_PANEL);

	const UIRect next = getTutorialNextRect();
	Entity next_btn = createSprite(renderer, next.position + next.size / 2.f, next.size,
								   TEXTURE_ASSET_ID::TUTORIAL_NEXT, RENDER_LAYER::TUTORIAL_BUTTON);

	const UIRect back = getTutorialBackRect();
	Entity back_btn = createSprite(renderer, back.position + back.size / 2.f, back.size,
								   TEXTURE_ASSET_ID::TUTORIAL_BACK, RENDER_LAYER::TUTORIAL_BUTTON);

	const UIRect skip = getTutorialSkipRect();
	Entity skip_btn = createSprite(renderer, skip.position + skip.size / 2.f, skip.size,
								   TEXTURE_ASSET_ID::TUTORIAL_SKIP, RENDER_LAYER::TUTORIAL_BUTTON);

	const UIRect goal_rect = getTutorialGoalRect();
	Entity goal = createSprite(renderer, goal_rect.position + goal_rect.size / 2.f, goal_rect.size,
							   TEXTURE_ASSET_ID::TUTORIAL_GOAL_MOVE, RENDER_LAYER::TUTORIAL_PANEL);

	const UIRect tick_rect = getTutorialTickRect();
	Entity tick = createSprite(renderer, tick_rect.position + tick_rect.size / 2.f, tick_rect.size,
							   TEXTURE_ASSET_ID::TUTORIAL_GOAL_TICK, RENDER_LAYER::TUTORIAL_BUTTON);
	registry.renderRequests.remove(tick);

	return {panel, next_btn, back_btn, skip_btn, goal, tick};
}

// Entity createResultsMenu(vec2 center)
// {
// 	const float BORDER = 80.f;
// 	addMenuRect(center, {window_width_px - 2 * BORDER, window_height_px - 2 * BORDER},
// 				{1.f, 1.f, 1.f}, RENDER_LAYER::MENU_BG);
// 	Entity button = addMenuRect({center.x, center.y + 200.f}, {240.f, 50.f}, {0.3f, 0.8f, 0.3f});
// 	registry.craftingButtons.emplace(button, CraftingButton{-1});
// 	return button;
// }

Entity createPreviewEntity(Entity source, vec2 position)
{
	Motion motion = registry.motions.get(source);
	RenderRequest render_request = registry.renderRequests.get(source);

	motion.position = position;
	motion.velocity = vec2(0.f);
	render_request.layer = RENDER_LAYER::WORLD;

	if (registry.seeds.has(source))
	{
		motion.scale = vec2(42.f, 42.f);

		render_request.used_texture = getSproutTexture(render_request.used_texture);
		render_request.layer = RENDER_LAYER::GROUND; // flat
	}

	Entity preview_entity;

	registry.motions.insert(preview_entity, motion);
	registry.renderRequests.insert(preview_entity, render_request);
	registry.previewPlacement.emplace(preview_entity);

	return preview_entity;
}

TEXTURE_ASSET_ID getSproutTexture(TEXTURE_ASSET_ID seed_bag_texture)
{
	switch (seed_bag_texture)
	{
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

Entity createCrow(RenderSystem *renderer, vec2 pos)
{
	Entity e = createSprite(renderer, pos, {CROW_BB_WIDTH * 4, CROW_BB_HEIGHT * 4}, TEXTURE_ASSET_ID::CROW, RENDER_LAYER::OVERLAY);
	registry.heights.emplace(e);
	registry.crows.emplace(e);
	Animation &anim = registry.animations.emplace(e);
	anim.columns = 8;
	anim.rows = 4;
	anim.segments.push_back({{0, 1, 2, 3},
							 200.f,
							 true,
							 0});
	anim.segments.push_back({{0, 1, 2, 3},
							 100.f,
							 true,
							 4});
	return e;
}

Entity createCrowOffscreen(RenderSystem *renderer, vec2 perch, vec2 offset)
{
	const float side = (perch.x < world_bounds.max.x / 2.f) ? 1.f : -1.f;
	Entity crow = createCrow(renderer, perch + vec2(offset.x * side, offset.y));
	registry.heights.get(crow).h = 500.f;
	return crow;
}

bool findCrowTreeSpot(vec2 near_pos, float max_dist, vec2 &out_pos, float &out_height)
{
	bool found = false;
	float best = max_dist;
	for (Entity t : registry.trees.entities)
	{
		const Motion &tm = registry.motions.get(t);
		const float d = glm::distance(tm.position, near_pos);
		if (d >= best)
			continue;
		best = d;
		found = true;
		const float tree_h = std::abs(tm.scale.y);
		out_pos = tm.position + tm.sprite_offset + vec2(0.f, tree_h * 0.45f);
		out_height = tree_h-50.f;
	}
	return found;
}

Entity createEvaluationLetter(RenderSystem *renderer, vec2 ground_pos, float height)
{
	Entity letter = createSprite(renderer, ground_pos, {25.f * 1.5f, 19.f * 1.5f},
								 TEXTURE_ASSET_ID::LETTER, RENDER_LAYER::OVERLAY);

	Height &letter_height = registry.heights.emplace(letter);
	letter_height.h = height;

	return letter;
}
