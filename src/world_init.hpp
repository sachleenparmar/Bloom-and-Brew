#pragma once

#include "common.hpp"
#include "components.hpp"
#include "tiny_ecs.hpp"
#include "render_system.hpp"

// These are hardcoded to the dimensions of the entity texture
// BB = bounding box
const float PLAYER_BB_WIDTH = 52.f;
const float PLAYER_BB_HEIGHT = 63.f;

const float CROW_BB_WIDTH = 40.f;
const float CROW_BB_HEIGHT = 34.f;
const float CROW_TREE_SEARCH_DIST = 400.f;
const int CROW_ANIM_PERCH = 0;
const int CROW_ANIM_FLY = 1;

const float FLOWER_BB_WIDTH = 1.4f * ground_tile_size;
const float FLOWER_BB_HEIGHT = 1.5f * ground_tile_size;
const float FLOWER_DRAW_OFFSET_Y = 17.f;
const float FLOWER_GROWTH_TIME_MS = 2000.f;

const float SEED_SPAWN_TIME_MS = 3000.f;
const int SEED_CYCLE = 2;
const int NUM_SEED_SPAWN = 1; // changed due to current spawn single
const int MAX_UNCOLLECTED_SEEDS = 3;

const float POTION_BB_WIDTH = 60.f;
const float POTION_BB_HEIGHT = 60.f;

const float ROCK_BB_WIDTH = 2.f * ground_tile_size;
const float ROCK_BB_HEIGHT = 2.f * ground_tile_size;

const float ROCK_SMALL_BB_WIDTH = 1.5f * ground_tile_size;
const float ROCK_SMALL_BB_HEIGHT = 1.f * ground_tile_size;

const float MUSHROOM_BB_WIDTH = 1.8f * ground_tile_size;
const float MUSHROOM_BB_HEIGHT = 1.8f * ground_tile_size;

const float TREE_BB_WIDTH = 4.5f * ground_tile_size;
const float TREE_BB_HEIGHT = 5.5f * ground_tile_size;

const float BRANCH_BB_WIDTH = 1.8f * ground_tile_size;
const float BRANCH_BB_HEIGHT = 0.8f * ground_tile_size;

const float PLANT_EATER_BB_HEIGHT = 1.2f * ground_tile_size;
const float PLANT_EATER_BB_WIDTH = 1.2f * ground_tile_size;
const int PLANT_EATER_ANIM_WALK = 0;
const int PLANT_EATER_ANIM_SCARED = 1;

const float OBSTACLE_CREATOR_BB_WIDTH = 1.5f * ground_tile_size;
const float OBSTACLE_CREATOR_BB_HEIGHT = 1.5f * ground_tile_size;
const int OBSTACLE_CREATOR_ANIM_WALK = 0;
const int OBSTACLE_CREATOR_ANIM_SLEEP = 1;

const int NUM_RECIPES = 46;

const int CRAFTING_VISIBLE_RECIPES = 5;
const float CRAFTING_ROW_SPACING = 88.f;
const float CRAFTING_SCROLLBAR_X_OFFSET = 500.f;
const float CRAFTING_SCROLLBAR_WIDTH = 36.f;
const float CRAFTING_SCROLLBAR_HEIGHT = 430.f;

// const float SESSION_LENGTH_MS = 5.f * 60.f * 1000.f; // five minutes


inline vec2 rockSize(bool small)
{
    return small ? vec2(ROCK_SMALL_BB_WIDTH, ROCK_SMALL_BB_HEIGHT) : vec2(ROCK_BB_WIDTH, ROCK_BB_HEIGHT);
}
// the player
Entity createPlayer(RenderSystem *renderer, vec2 pos);

// the flowers
Entity createFlower(RenderSystem *renderer, vec2 pos, TEXTURE_ASSET_ID texture, GrowthStage stage = GrowthStage::MATURE);

// object types, add a new type here and in getObjectDef() in world_init.cpp
enum class ObjectType
{
	ROCK,
	ROCK_SMALL,
	MUSHROOM,
	BRANCH,
	TREE,
	CRAFTING_TABLE,
	BIOME_OBJECT // star, crystal, coral or fairy jar; texture and drop are set by createBiomeObject
};

// Object type
struct ObjectDef
{
	TEXTURE_ASSET_ID texture;
	vec2 size;			      // sprite size
	vec2 collider_size;	  // collision box size
	vec2 collider_offset; // collision box centre
	vec2 sprite_offset;	  // move the sprite
	bool solid;			       
	bool can_pickup;
	bool breakable;       // destroyable
	MaterialType drop;    // material
};

ObjectDef getObjectDef(ObjectType type);

// creates an object from its type
Entity createObject(RenderSystem *renderer, ObjectType type, vec2 pos);

// the rocks
Entity createRock(RenderSystem *renderer, vec2 pos, bool small = false); // changed for variety small rocks

// the mushroom obstacles
Entity createMushroom(RenderSystem *renderer, vec2 pos);

// the trees
Entity createTree(RenderSystem *renderer, vec2 pos);

// the branches
Entity createBranch(RenderSystem *renderer, vec2 pos);

// the crafting table
Entity createCraftingTable(RenderSystem *renderer, vec2 pos);

Entity createCraftingMenu(vec2 center);

// Entity createResultsMenu(vec2 center);

// the seed bag
Entity createSeed(RenderSystem *renderer, vec2 pos);

// the materials
Entity createMaterial(RenderSystem *renderer, vec2 pos, MaterialType type);
// the material a biome's objects break into (biome 1-4: star fragment, crystal, coral, fairy dust)
MaterialType biome_material(int biome);
// breakable biome object: bigger version of the biome's material art, breaks into that material
Entity createBiomeObject(RenderSystem *renderer, vec2 pos, int biome);

Entity createSprite(RenderSystem *renderer, vec2 pos, vec2 size, TEXTURE_ASSET_ID texture, RENDER_LAYER layer);

// a red line for debugging purposes
Entity createLine(vec2 position, vec2 size);

// create a grass tile
Entity createGrassTile(vec2 position, int row, int column);

//// create a soil tile
// Entity createSoilTile(vec2 position, int row, int column);
void createGarden();

/* Potion System */
// Create a potion
Entity createPotion(RenderSystem *renderer, vec2 pos, TEXTURE_ASSET_ID texture);
Entity createPreviewDot(vec2 dot_scale, float time_fraction);

struct Recipe
{
    struct Ingredient
    {
        enum class Type
        {
            SEED,
            MATERIAL
        };

        Type type = Type::SEED;
        int index = 0;
        int count = 0;
        TEXTURE_ASSET_ID texture = TEXTURE_ASSET_ID::SEED_BAG_BLUE;
        vec3 tint = {1.f, 1.f, 1.f};
    };

    std::vector<Ingredient> ingredients;
    TEXTURE_ASSET_ID potion_texture;
    int amount = 1;
    vec3 potion_tint = {1.f, 1.f, 1.f};
};

// placeholder looks, same tints as the ring hotbar, will be after I make sure it actually works
const Recipe RECIPES[NUM_RECIPES] = {
    {{{Recipe::Ingredient::Type::SEED, 0, 3, TEXTURE_ASSET_ID::SEED_BAG_BLUE}},
     TEXTURE_ASSET_ID::POTION_BLUE},
    {{{Recipe::Ingredient::Type::SEED, 1, 3, TEXTURE_ASSET_ID::SEED_BAG_RED}},
     TEXTURE_ASSET_ID::POTION_RED},
    {{{Recipe::Ingredient::Type::SEED, 2, 3, TEXTURE_ASSET_ID::SEED_BAG_YELLOW}},
     TEXTURE_ASSET_ID::POTION_YELLOW},
    {{{Recipe::Ingredient::Type::SEED, 3, 3, TEXTURE_ASSET_ID::SEED_BAG_WHITE}},
     TEXTURE_ASSET_ID::POTION_WHITE},
    {{{Recipe::Ingredient::Type::SEED, 1, 1, TEXTURE_ASSET_ID::SEED_BAG_RED},
      {Recipe::Ingredient::Type::SEED, 2, 1, TEXTURE_ASSET_ID::SEED_BAG_YELLOW}},
     TEXTURE_ASSET_ID::POTION_BLACK},
    {{{Recipe::Ingredient::Type::SEED, 0, 1, TEXTURE_ASSET_ID::SEED_BAG_BLUE},
      {Recipe::Ingredient::Type::SEED, 3, 1, TEXTURE_ASSET_ID::SEED_BAG_WHITE}},
     TEXTURE_ASSET_ID::POTION_GREEN},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::WOOD), 1, TEXTURE_ASSET_ID::WOOD_ICON},
      {Recipe::Ingredient::Type::SEED, 1, 1, TEXTURE_ASSET_ID::SEED_BAG_RED}},
     TEXTURE_ASSET_ID::TORCH_RED},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::WOOD), 1, TEXTURE_ASSET_ID::WOOD_ICON},
      {Recipe::Ingredient::Type::SEED, 3, 1, TEXTURE_ASSET_ID::SEED_BAG_WHITE}},
     TEXTURE_ASSET_ID::TORCH_WHITE},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::WOOD), 1, TEXTURE_ASSET_ID::WOOD_ICON},
      {Recipe::Ingredient::Type::SEED, 0, 1, TEXTURE_ASSET_ID::SEED_BAG_BLUE}},
     TEXTURE_ASSET_ID::TORCH_BLUE},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::WOOD), 1, TEXTURE_ASSET_ID::WOOD_ICON},
      {Recipe::Ingredient::Type::SEED, 2, 1, TEXTURE_ASSET_ID::SEED_BAG_YELLOW}},
     TEXTURE_ASSET_ID::TORCH_YELLOW},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::WOOD), 1, TEXTURE_ASSET_ID::WOOD_ICON}},
     TEXTURE_ASSET_ID::WOOD_FENCE, 3},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::WOOD), 1, TEXTURE_ASSET_ID::WOOD_ICON}},
     TEXTURE_ASSET_ID::WOOD_PATH, 3},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::WOOD), 3, TEXTURE_ASSET_ID::WOOD_ICON},
      {Recipe::Ingredient::Type::SEED, 1, 3, TEXTURE_ASSET_ID::SEED_BAG_RED}},
     TEXTURE_ASSET_ID::BED},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::STONE), 2, TEXTURE_ASSET_ID::STONE_ICON}},
     TEXTURE_ASSET_ID::STONE_POT},
    {{{Recipe::Ingredient::Type::SEED, 0, 1, TEXTURE_ASSET_ID::SEED_BAG_BLUE},
      {Recipe::Ingredient::Type::SEED, 1, 1, TEXTURE_ASSET_ID::SEED_BAG_RED},
      {Recipe::Ingredient::Type::SEED, 2, 1, TEXTURE_ASSET_ID::SEED_BAG_YELLOW},
      {Recipe::Ingredient::Type::SEED, 3, 1, TEXTURE_ASSET_ID::SEED_BAG_WHITE},
      {Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::WOOD), 3, TEXTURE_ASSET_ID::WOOD_ICON}},
     TEXTURE_ASSET_ID::CHRISTMAS_TREE},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::WOOD), 3, TEXTURE_ASSET_ID::WOOD_ICON}},
     TEXTURE_ASSET_ID::WOOD_BENCH},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::WOOD), 1, TEXTURE_ASSET_ID::WOOD_ICON}},
     TEXTURE_ASSET_ID::PICNIC_BASKET},
    {{{Recipe::Ingredient::Type::SEED, 1, 1, TEXTURE_ASSET_ID::SEED_BAG_RED},
      {Recipe::Ingredient::Type::SEED, 3, 1, TEXTURE_ASSET_ID::SEED_BAG_WHITE}},
     TEXTURE_ASSET_ID::PICNIC_BLANKET},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::STONE), 3, TEXTURE_ASSET_ID::STONE_ICON}},
     TEXTURE_ASSET_ID::STONE_BENCH},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::STONE), 6, TEXTURE_ASSET_ID::STONE_ICON}},
     TEXTURE_ASSET_ID::PRAYER_STATUE},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::STONE), 1, TEXTURE_ASSET_ID::STONE_ICON},
      {Recipe::Ingredient::Type::SEED, 0, 3, TEXTURE_ASSET_ID::SEED_BAG_BLUE}},
     TEXTURE_ASSET_ID::POND},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::WOOD), 1, TEXTURE_ASSET_ID::WOOD_ICON},
      {Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::MUSHROOM), 1, TEXTURE_ASSET_ID::MUSHROOM_ICON}},
     TEXTURE_ASSET_ID::BIRDHOUSE},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::STONE), 2, TEXTURE_ASSET_ID::STONE_ICON},
      {Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::CRYSTAL), 2, TEXTURE_ASSET_ID::CRYSTAL_VIOLET}},
     TEXTURE_ASSET_ID::FLOATING_CRYSTAL},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::STONE), 3, TEXTURE_ASSET_ID::STONE_ICON},
      {Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::MUSHROOM), 1, TEXTURE_ASSET_ID::MUSHROOM_ICON}},
     TEXTURE_ASSET_ID::FROG_STATUE},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::WOOD), 3, TEXTURE_ASSET_ID::WOOD_ICON},
      {Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::STAR_FRAGMENT), 1, TEXTURE_ASSET_ID::SPACE_SPARK}},
     TEXTURE_ASSET_ID::ORB_MAN_STATUE},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::WOOD), 2, TEXTURE_ASSET_ID::WOOD_ICON}},
     TEXTURE_ASSET_ID::FENCE_GATE},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::WOOD), 1, TEXTURE_ASSET_ID::WOOD_ICON},
      {Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::STONE), 2, TEXTURE_ASSET_ID::STONE_ICON}},
     TEXTURE_ASSET_ID::BANNER_CROW},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::WOOD), 1, TEXTURE_ASSET_ID::WOOD_ICON},
      {Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::CRYSTAL), 2, TEXTURE_ASSET_ID::CRYSTAL_VIOLET}},
     TEXTURE_ASSET_ID::BANNER_CRYSTAL},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::WOOD), 1, TEXTURE_ASSET_ID::WOOD_ICON},
      {Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::FAIRY_DUST), 2, TEXTURE_ASSET_ID::FAIRY_JAR_BLUE}},
     TEXTURE_ASSET_ID::BANNER_HEART},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::WOOD), 1, TEXTURE_ASSET_ID::WOOD_ICON},
      {Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::MUSHROOM), 2, TEXTURE_ASSET_ID::MUSHROOM_ICON}},
     TEXTURE_ASSET_ID::BANNER_MUSHROOM},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::WOOD), 1, TEXTURE_ASSET_ID::WOOD_ICON},
      {Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::STAR_FRAGMENT), 2, TEXTURE_ASSET_ID::SPACE_SPARK}},
     TEXTURE_ASSET_ID::BANNER_SPACE},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::WOOD), 1, TEXTURE_ASSET_ID::WOOD_ICON},
      {Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::CORAL), 2, TEXTURE_ASSET_ID::UNDERWATER_BLUE_CORAL}},
     TEXTURE_ASSET_ID::BANNER_SQUID},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::STAR_FRAGMENT), 1, TEXTURE_ASSET_ID::SPACE_SPARK},
      {Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::CRYSTAL), 2, TEXTURE_ASSET_ID::CRYSTAL_VIOLET},
      {Recipe::Ingredient::Type::SEED, 2, 1, TEXTURE_ASSET_ID::SEED_BAG_YELLOW}},
     TEXTURE_ASSET_ID::CRYSTAL_BALL},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::CRYSTAL), 3, TEXTURE_ASSET_ID::CRYSTAL_VIOLET},
      {Recipe::Ingredient::Type::SEED, 3, 1, TEXTURE_ASSET_ID::SEED_BAG_WHITE}},
     TEXTURE_ASSET_ID::CRYSTAL_SHELF},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::STAR_FRAGMENT), 1, TEXTURE_ASSET_ID::SPACE_SPARK},
      {Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::STONE), 3, TEXTURE_ASSET_ID::CRYSTAL_VIOLET}},
     TEXTURE_ASSET_ID::RUNE_STONE},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::FAIRY_DUST), 2, TEXTURE_ASSET_ID::FAIRY_JAR_BLUE},
      {Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::CRYSTAL), 2, TEXTURE_ASSET_ID::CRYSTAL_VIOLET},
      {Recipe::Ingredient::Type::SEED, 1, 1, TEXTURE_ASSET_ID::SEED_BAG_RED},
      {Recipe::Ingredient::Type::SEED, 2, 1, TEXTURE_ASSET_ID::SEED_BAG_YELLOW}},
     TEXTURE_ASSET_ID::THRONE},
    {{{Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::STONE), 3, TEXTURE_ASSET_ID::SPACE_SPARK},
      {Recipe::Ingredient::Type::MATERIAL, static_cast<int>(MaterialType::CORAL), 1, TEXTURE_ASSET_ID::UNDERWATER_BLUE_CORAL},
      {Recipe::Ingredient::Type::SEED, 0, 2, TEXTURE_ASSET_ID::SEED_BAG_BLUE}},
     TEXTURE_ASSET_ID::WELL},
    {{{Recipe::Ingredient::Type::SEED, 0, 300, TEXTURE_ASSET_ID::SEED_BAG_BLUE}},
     TEXTURE_ASSET_ID::SILVER_WATER_TROPHY},
    {{{Recipe::Ingredient::Type::SEED, 1, 300, TEXTURE_ASSET_ID::SEED_BAG_RED}},
     TEXTURE_ASSET_ID::SILVER_FIRE_TROPHY},
    {{{Recipe::Ingredient::Type::SEED, 2, 300, TEXTURE_ASSET_ID::SEED_BAG_YELLOW}},
     TEXTURE_ASSET_ID::SILVER_LIGHTNING_TROPHY},
    {{{Recipe::Ingredient::Type::SEED, 3, 300, TEXTURE_ASSET_ID::SEED_BAG_WHITE}},
     TEXTURE_ASSET_ID::SILVER_ICE_TROPHY},
    {{{Recipe::Ingredient::Type::SEED, 0, 3000, TEXTURE_ASSET_ID::SEED_BAG_BLUE}},
     TEXTURE_ASSET_ID::GOLD_WATER_TROPHY},
    {{{Recipe::Ingredient::Type::SEED, 1, 3000, TEXTURE_ASSET_ID::SEED_BAG_RED}},
     TEXTURE_ASSET_ID::GOLD_FIRE_TROPHY},
    {{{Recipe::Ingredient::Type::SEED, 2, 3000, TEXTURE_ASSET_ID::SEED_BAG_YELLOW}},
     TEXTURE_ASSET_ID::GOLD_LIGHTNING_TROPHY},
    {{{Recipe::Ingredient::Type::SEED, 3, 3000, TEXTURE_ASSET_ID::SEED_BAG_WHITE}},
     TEXTURE_ASSET_ID::GOLD_ICE_TROPHY},
    {{{Recipe::Ingredient::Type::SEED, 0, 9999, TEXTURE_ASSET_ID::SEED_BAG_BLUE},
      {Recipe::Ingredient::Type::SEED, 1, 9999, TEXTURE_ASSET_ID::SEED_BAG_RED},
      {Recipe::Ingredient::Type::SEED, 2, 9999, TEXTURE_ASSET_ID::SEED_BAG_YELLOW},
      {Recipe::Ingredient::Type::SEED, 3, 9999, TEXTURE_ASSET_ID::SEED_BAG_WHITE}},
     TEXTURE_ASSET_ID::FINAL_TROPHY}};
Entity createCraftingMenu(RenderSystem *renderer, vec2 center, const bool can_craft[NUM_RECIPES], int first_recipe_index);

/* AI System */
// Create a Plant Eater
Entity createPlantEater(RenderSystem *renderer, vec2 pos);
Entity createPlantDrainer(RenderSystem *renderer, vec2 pos);
Entity createObstacleCreator(RenderSystem *renderer, vec2 pos);
Entity createBiomeCreator(RenderSystem *renderer, vec2 pos, int biome, vec3 tint);
Entity createBiomeDecor(RenderSystem *renderer, vec2 pos, TEXTURE_ASSET_ID texture, vec2 size, bool big);

/* Tutorial */
// Create Tutorial UI
struct TutorialUI
{
    Entity panel;
    Entity next_btn;
    Entity back_btn;
    Entity skip_btn;
    Entity goal;
    Entity tick;
};

TutorialUI createTutorialUI(RenderSystem *renderer);

Entity createPreviewEntity(Entity source, vec2 position);
TEXTURE_ASSET_ID getSproutTexture(TEXTURE_ASSET_ID seed_bag_texture);

Entity createCrow(RenderSystem *renderer, vec2 pos);
Entity createCrowOffscreen(RenderSystem *renderer, vec2 perch, vec2 offset);
bool findCrowTreeSpot(vec2 near_pos, float max_dist, vec2 &out_pos, float &out_height);

Entity createEvaluationLetter(RenderSystem* renderer, vec2 ground_pos, float height);