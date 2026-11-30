#pragma once
#include "common.hpp"
#include <vector>
#include <unordered_map>

// Player component
struct Player
{
	int facing = 4; // going to use for sprite directions, 0=N, 1=NE, 2=E, 3=SE, 4=S, 5=SW, 6=W, 7=NW
};
const int PLAYER_SHEET_FRAMES = 8;
const int PLAYER_SHEET_ROWS = 3;

// anything the player can shoo
struct Shooable
{
	bool shooed = false;
};

// anything the player can feed
struct Feedable
{
	bool fed = false;
};

enum class EaterState
{
	SPAWNING,
	EVALUATING,
	MOVING,
	EATING,
	LEAVING,
	FLEEING,
	RETREATING // cooldown, off-map
};

enum class CreatorState
{
	SPAWNING,
	IDLE,
	WANDERING,
	DIGGING,
	SLEEPING
};

struct PlantEater
{
	// state
	EaterState state = EaterState::SPAWNING;
	float timer_ms = 0.f;
	bool spawn_offscreen = false;
	// drives
	float hunger = 0.5f, fear = 0.f;
	// target
	unsigned int plant_id = 0;
	ivec2 target_tile = {-1, -1};
	float commitment_ms = 0.f, reeval_timer_ms = 0.f;
	// awareness
	float detection_radius = 5.f;
	vec2 last_known_player_tile = {-1.f, -1.f};
	float confidence = 0.f;
	bool drains = false;
	// shoo: hops
	float hop_ms = 0.f;
	// sound: time until its next eating sound
	float eat_sound_timer_ms = 0.f;
	int last_slide_frame = -1;
};

struct ObstacleCreator
{
	CreatorState state = CreatorState::SPAWNING;
	float timer_ms = 0.f; // idle wait / dig time left / sleep time left
	bool spawn_offscreen = false;
	float snore_ms = 0.f;
};

// One per biome: wanders inside its biome and drops that biome's material
// breakable object inside a biome (bomb potion or lightning breaks it into the biome's material)
struct BiomeObject
{
	int biome = 0; // Biome enum value
};

struct BiomeDecor
{
	bool big = false; // big pieces cover the tiles around them too
};

struct BiomeCreator
{
	int biome = 0; // Biome value from biome_system.hpp
	vec2 target = {0.f, 0.f};
	float timer_ms = 0.f;
	bool moving = false;
	std::vector<ivec2> path; // tiles left to walk through, not saved (rebuilt from target)
};

// On plants, so eaters can reserve them
struct PlantClaim
{
	unsigned int claimed_by = 0; // 0 = unclaimed
};

struct Path
{
	std::vector<ivec2> tiles;
	size_t index = 0;
};

struct Object
{
	bool can_pickup = false;
	bool solid = true;
};

struct Rock
{
	bool small = false;
};

struct Mushroom
{
};

struct Branch
{
};

struct Tree
{
};

struct Seed
{
	float pickup_delay_ms = 500.f;
	bool collecting = false;
	int amount = 1;

	bool is_harvested = false; // Flower-produced, automatically collected seed
	Entity source_flower{0};
};

enum class MaterialType
{
	STONE,
	MUSHROOM,
	WOOD,
	STAR_FRAGMENT,
	CRYSTAL,
	CORAL,
	FAIRY_DUST,
	NONE // drops nothing
};

const int MATERIAL_TYPE_COUNT = (int)MaterialType::NONE;

struct Breakable
{
	MaterialType drop = MaterialType::NONE; // material
};

struct Material
{
	MaterialType type = MaterialType::STONE;
	float pickup_delay_ms = 500.f;
	bool collecting = false;
	int amount = 1;
};

struct RainDrop
{
};

// grey horizontal line blown across the map on windy days
struct WindStreak
{
};

// weather particle: one falling snowflake
struct Snowflake
{
};

// one straight piece of a zig-zag lightning bolt; removed when the timer runs out
struct LightningBolt
{
	float timer_ms = 0.f;
};

struct Collider
{
	vec2 size = {0, 0};
	vec2 offset = {0, 0};
};

// triangle mesh used for the rock
struct CollisionMesh
{
	std::vector<vec2> vertices;
	std::vector<uint16_t> indices;
};

struct Solid
{
};

// All data relevant to the shape and motion of entities
struct Motion
{
	vec2 position = {0, 0};
	float angle = 0;
	vec2 velocity = {0, 0};
	vec2 scale = {10, 10};
	vec2 sprite_offset = {0, 0}; // only moves the sprite, position don't change
};

// Stucture to store collision information
struct Collision
{
	// Note, the first object is stored in the ECS container.entities
	Entity other; // the second object involved in the collision
	Collision(Entity &other) { this->other = other; };
};

// Data structure for toggling debug mode
struct Debug
{
	bool in_debug_mode = 0;
	bool in_freeze_mode = 0;
};
extern Debug debugging;

// Sets the brightness of the screen
struct ScreenState
{
	float darken_screen_factor = -1;
};

// A struct to refer to debugging graphics in the ECS
struct DebugComponent
{
	// Note, an empty struct has size 1
};

// A timer that will be associated to dying salmon
struct DeathTimer
{
	float counter_ms = 3000;
};

// Single Vertex Buffer element for non-textured meshes (coloured.vs.glsl & salmon.vs.glsl)
struct ColoredVertex
{
	vec3 position;
	vec3 color;
};

// Single Vertex Buffer element for textured sprites (textured.vs.glsl)
struct TexturedVertex
{
	vec3 position;
	vec2 texcoord;
};

struct WorldBoundaries
{
	vec2 min = {0, 0};
	vec2 max = {garden_columns * ground_tile_size, garden_rows * ground_tile_size};
};
extern WorldBoundaries world_bounds; // similar to the debug thing it makes one variable for the bounds

struct Pulse
{
	vec2 default_scale = {1, 1};
	float counter_ms = 0.f;
	float duration_ms = 500.f;
	float intensity = 0.2f;
	bool active = false;
};

// Mesh datastructure for storing vertex and index buffers
struct Mesh
{
	static bool loadFromOBJFile(std::string obj_path, std::vector<ColoredVertex> &out_vertices, std::vector<uint16_t> &out_vertex_indices, vec2 &out_size);
	vec2 original_size = {1, 1};
	std::vector<ColoredVertex> vertices;
	std::vector<uint16_t> vertex_indices;
};

// the crafting station in the world
struct CraftingTable
{
};

// the crafting menu panel
struct CraftingMenu
{
	int count = 0;
};

// allows player to click and craft
struct CraftingButton
{
	int recipe;
};

/* Tutorial */
struct ScreenSpaceUI
{
};

/**
 * The following enumerators represent global identifiers refering to graphic
 * assets. For example TEXTURE_ASSET_ID are the identifiers of each texture
 * currently supported by the system.
 *
 * So, instead of referring to a game asset directly, the game logic just
 * uses these enumerators and the RenderRequest struct to inform the renderer
 * how to structure the next draw command.
 *
 * There are 2 reasons for this:
 *
 * First, game assets such as textures and meshes are large and should not be
 * copied around as this wastes memory and runtime. Thus separating the data
 * from its representation makes the system faster.
 *
 * Second, it is good practice to decouple the game logic from the render logic.
 * Imagine, for example, changing from OpenGL to Vulkan, if the game logic
 * depends on OpenGL semantics it will be much harder to do the switch than if
 * the renderer encapsulates all asset data and the game logic is agnostic to it.
 *
 * The final value in each enumeration is both a way to keep track of how many
 * enums there are, and as a default value to represent uninitialized fields.
 */

enum class Element
{
	NEUTRAL,
	FIRE,
	ICE,
	WATER,
	LIGHTNING
};

inline vec3 element_colour(Element e)
{
	switch (e)
	{
	case Element::FIRE:
		return {1.f, 0.f, 0.f};
	case Element::ICE:
		return {0.9f, 0.95f, 1.f};
	case Element::WATER:
		return {0.2f, 0.4f, 1.f};
	case Element::LIGHTNING:
		return {1.f, 0.9f, 0.2f};
	default:
		return {1.f, 1.f, 1.f};
	}
}

// used placeholder names for the potions, change once decide on types of potions
enum class ItemType
{
	SEED_1,
	SEED_2,
	SEED_3,
	SEED_4,
	POTION_1,
	POTION_2,
	POTION_3,
	POTION_4,
	POTION_5,
	POTION_6,
	TORCH_FIRE,
	TORCH_ICE,
	TORCH_WATER,
	TORCH_LIGHTNING,
	FENCE,
	WOOD_PATH,
	BED,
	STONE_POT,
	CHRISTMAS_TREE,
	WOOD_BENCH,
	PICNIC_BASKET,
	PICNIC_BLANKET,
	STONE_BENCH,
	PRAYER_STATUE,
	POND,
	BIRDHOUSE,
	FLOATING_CRYSTAL,
	FROG_STATUE,
	ORB_MAN_STATUE,
	FENCE_GATE,
	BANNER_CROW,
	BANNER_CRYSTAL,
	BANNER_HEART,
	BANNER_MUSHROOM,
	BANNER_SPACE,
	BANNER_SQUID,
	CRYSTAL_BALL,
	CRYSTAL_SHELF,
	RUNE_STONE,
	THRONE,
	WELL,
	SILVER_FIRE_TROPHY,
	SILVER_ICE_TROPHY,
	SILVER_LIGHTNING_TROPHY,
	SILVER_WATER_TROPHY,
	GOLD_FIRE_TROPHY,
	GOLD_ICE_TROPHY,
	GOLD_LIGHTNING_TROPHY,
	GOLD_WATER_TROPHY,
	FINAL_TROPHY
};

enum class DecorationType
{
	FENCE,
	WOOD_PATH,
	TORCH,
	BED,
	STONE_POT,
	CHRISTMAS_TREE,
	WOOD_BENCH,
	PICNIC_BASKET,
	PICNIC_BLANKET,
	STONE_BENCH,
	PRAYER_STATUE,
	POND,
	BIRDHOUSE,
	FLOATING_CRYSTAL,
	FROG_STATUE,
	ORB_MAN_STATUE,
	FENCE_GATE,
	BANNER_CROW,
	BANNER_CRYSTAL,
	BANNER_HEART,
	BANNER_MUSHROOM,
	BANNER_SPACE,
	BANNER_SQUID,
	CRYSTAL_BALL,
	CRYSTAL_SHELF,
	RUNE_STONE,
	THRONE,
	WELL,
	SILVER_FIRE_TROPHY,
	SILVER_ICE_TROPHY,
	SILVER_LIGHTNING_TROPHY,
	SILVER_WATER_TROPHY,
	GOLD_FIRE_TROPHY,
	GOLD_ICE_TROPHY,
	GOLD_LIGHTNING_TROPHY,
	GOLD_WATER_TROPHY,
	FINAL_TROPHY
};

struct PlacedDecoration
{
	DecorationType type;
};

struct Torch
{
	Element element = Element::NEUTRAL;
	bool placed = false;
};

struct Fence
{
	enum Connection : std::uint8_t
	{
		NORTH = 1 << 0,
		EAST = 1 << 1,
		SOUTH = 1 << 2,
		WEST = 1 << 3
	};

	std::uint8_t connections = 0; // Orthogonal neighbor mask: N, E, S, W.
};

struct FenceGate
{
	bool open = false;
};

struct DecoPath
{
	enum Connection : std::uint8_t
	{
		NORTH = 1 << 0,
		EAST = 1 << 1,
		SOUTH = 1 << 2,
		WEST = 1 << 3
	};

	std::uint8_t connections = 0; // At most two reciprocal orthogonal connections.
};

struct RadialSlot
{
	int index;
	vec2 offset;
	int count = 0;
	const char *label = nullptr;
	const char *key = nullptr;
	vec2 cell_size = {0.f, 0.f}; // size of the paper cell behind the icon (badges sit in its corners)
};

// HUD background pieces (the cell behind each ring slot), drawn under the icons
struct RingDot
{
	vec2 offset;
	int slot = -1; // which slot's cell this is
};

struct DripDrop
{
	Element element;
};

// draws the range outline
struct RangeDot
{
	vec2 offset;
};

struct GrassTile
{
	int row = 0;
	int column = 0;
	Element element = Element::NEUTRAL;
	bool plantable = true;
	float charge = 0.f;
	
};

enum class RENDER_LAYER
{
	GRASS,
	GROUND,
	WORLD,
	PLAYER,
	LIGHT,
	RAIN,
	OVERLAY, // For later added objects

	FLAT_START, // EVERYTHING BELOW THIS RENDERED WITHOUT PERSPECTIVE and overlaps above
	HUD,
	TUTORIAL_PANEL,
	TUTORIAL_BUTTON,
	MENU_BG, // menu backgrounds
	UI,		 // menu content

	COUNT
};

enum class TEXTURE_ASSET_ID
{
	PLAYER = 0,
	GRASS = PLAYER + 1,
	// SOIL = GRASS + 1,
	// FLOWER_BLUE = SOIL + 1,
	FLOWER_BLUE = GRASS + 1,
	FLOWER_RED = FLOWER_BLUE + 1,
	FLOWER_YELLOW = FLOWER_RED + 1,
	POTION_BLUE = FLOWER_YELLOW + 1,
	POTION_RED = POTION_BLUE + 1,
	POTION_YELLOW = POTION_RED + 1,
	POTION_WHITE = POTION_YELLOW + 1,
	POTION_GREEN = POTION_WHITE + 1,
	POTION_BLACK = POTION_GREEN + 1,
	ROCK = POTION_BLACK + 1,
	ROCK_SMALL = ROCK + 1,
	MUSHROOM = ROCK_SMALL + 1,
	TREE = MUSHROOM + 1,
	BRANCH = TREE + 1,
	SEED_BAG_BLUE = BRANCH + 1,
	FLOWER_BLUE_SPROUTS = SEED_BAG_BLUE + 1,
	SEED_BAG_RED = FLOWER_BLUE_SPROUTS + 1,
	SEED_BAG_YELLOW = SEED_BAG_RED + 1,
	SEED_BAG_WHITE = SEED_BAG_YELLOW + 1,
	SLIME = SEED_BAG_WHITE + 1,
	SLIME_WHITE = SLIME + 1,
	CROW = SLIME_WHITE + 1,

	FLOWER_BLUE_BUD = CROW + 1,
	FLOWER_RED_SPROUTS = FLOWER_BLUE_BUD + 1,
	FLOWER_YELLOW_SPROUTS = FLOWER_RED_SPROUTS + 1,
	FLOWER_WHITE_SPROUTS = FLOWER_YELLOW_SPROUTS + 1,
	FLOWER_RED_BUD = FLOWER_WHITE_SPROUTS + 1,
	FLOWER_YELLOW_BUD = FLOWER_RED_BUD + 1,
	FLOWER_WHITE_BUD = FLOWER_YELLOW_BUD + 1,
	FLOWER_WHITE = FLOWER_WHITE_BUD + 1,
	CRAFTING_TABLE = FLOWER_WHITE + 1,

	ALTAR = CRAFTING_TABLE + 1,
	SMOL_ALTAR = ALTAR + 1,

	TUTORIAL_NEXT = SMOL_ALTAR + 1,
	TUTORIAL_SKIP = TUTORIAL_NEXT + 1,
	TUTORIAL_MOVE = TUTORIAL_SKIP + 1,
	TUTORIAL_ROCK = TUTORIAL_MOVE + 1,
	TUTORIAL_SEED_REVEAL = TUTORIAL_ROCK + 1,
	TUTORIAL_INVENTORY = TUTORIAL_SEED_REVEAL + 1,
	TUTORIAL_SEED_PLANT = TUTORIAL_INVENTORY + 1,
	TUTORIAL_ELEMENT_MATCHING = TUTORIAL_SEED_PLANT + 1,
	TUTORIAL_POTION_THROWING = TUTORIAL_ELEMENT_MATCHING + 1,
	TUTORIAL_GROWTH_STAGE = TUTORIAL_POTION_THROWING + 1,
	TUTORIAL_HARVESTING = TUTORIAL_GROWTH_STAGE + 1,
	TUTORIAL_CRAFTING_POTION = TUTORIAL_HARVESTING + 1,
	TUTORIAL_ENEMIES = TUTORIAL_CRAFTING_POTION + 1,
	TUTORIAL_GOAL = TUTORIAL_ENEMIES + 1,
	TUTORIAL_END_BTN = TUTORIAL_GOAL + 1,

	TUTORIAL_GOAL_MOVE = TUTORIAL_END_BTN + 1,
	TUTORIAL_GOAL_ROCK,
	TUTORIAL_GOAL_SEED_REVEAL,
	TUTORIAL_GOAL_INVENTORY,
	TUTORIAL_GOAL_SEED_PLANT,
	TUTORIAL_GOAL_ELEMENT_MATCHING,
	TUTORIAL_GOAL_POTION_THROWING,
	TUTORIAL_GOAL_GROWTH_STAGE,
	TUTORIAL_GOAL_HARVESTING,
	TUTORIAL_GOAL_CRAFTING_POTION,
	TUTORIAL_GOAL_ENEMIES,
	TUTORIAL_GOAL_START,

	UI_PANEL_PLAIN,
	UI_BTN_GREEN,
	UI_BTN_PAPER,
	UI_BTN_RED,
	UI_BTN_WOOD,

	STONE_ICON = UI_BTN_WOOD + 1,
	MUSHROOM_ICON = STONE_ICON + 1,
	WOOD_ICON = MUSHROOM_ICON + 1,

	MUSHROOM_ENEMY = WOOD_ICON + 1,

	TORCH_RED = MUSHROOM_ENEMY + 1,
	TORCH_BLUE = TORCH_RED + 1,
	TORCH_YELLOW = TORCH_BLUE + 1,
	TORCH_WHITE = TORCH_YELLOW + 1,
	WOOD_FENCE = TORCH_WHITE + 1,
	WOOD_PATH = WOOD_FENCE + 1,
	BED = WOOD_PATH + 1,
	STONE_POT = BED + 1,
	CHRISTMAS_TREE = STONE_POT + 1,
	WOOD_BENCH = CHRISTMAS_TREE + 1,
	PICNIC_BASKET = WOOD_BENCH + 1,
	PICNIC_BLANKET = PICNIC_BASKET + 1,
	STONE_BENCH = PICNIC_BLANKET + 1,
	PRAYER_STATUE = STONE_BENCH + 1,
	POND = PRAYER_STATUE + 1,
	BIRDHOUSE = POND + 1,
	FLOATING_CRYSTAL = BIRDHOUSE + 1,
	FROG_STATUE = FLOATING_CRYSTAL + 1,
	ORB_MAN_STATUE = FROG_STATUE + 1,
	FENCE_GATE = ORB_MAN_STATUE + 1,
	BANNER_CROW = FENCE_GATE + 1,
	BANNER_CRYSTAL = BANNER_CROW + 1,
	BANNER_HEART = BANNER_CRYSTAL + 1,
	BANNER_MUSHROOM = BANNER_HEART + 1,
	BANNER_SPACE = BANNER_MUSHROOM + 1,
	BANNER_SQUID = BANNER_SPACE + 1,
	CRYSTAL_BALL = BANNER_SQUID + 1,
	CRYSTAL_SHELF = CRYSTAL_BALL + 1,
	RUNE_STONE = CRYSTAL_SHELF + 1,
	THRONE = RUNE_STONE + 1,
	WELL = THRONE + 1,
	SILVER_FIRE_TROPHY = WELL + 1,
	SILVER_ICE_TROPHY = SILVER_FIRE_TROPHY + 1,
	SILVER_LIGHTNING_TROPHY = SILVER_ICE_TROPHY + 1,
	SILVER_WATER_TROPHY = SILVER_LIGHTNING_TROPHY + 1,
	GOLD_FIRE_TROPHY = SILVER_WATER_TROPHY + 1,
	GOLD_ICE_TROPHY = GOLD_FIRE_TROPHY + 1,
	GOLD_LIGHTNING_TROPHY = GOLD_ICE_TROPHY + 1,
	GOLD_WATER_TROPHY = GOLD_LIGHTNING_TROPHY + 1,
	FINAL_TROPHY = GOLD_WATER_TROPHY + 1,

	TUTORIAL_BACK = FINAL_TROPHY + 1,
	TUTORIAL_GOAL_TICK = TUTORIAL_BACK + 1,
	UI_BADGE = TUTORIAL_GOAL_TICK + 1,

	MANUAL_GETTING_STARTED = UI_BADGE + 1,
	MANUAL_CONTROLS = MANUAL_GETTING_STARTED + 1,
	MANUAL_GARDENING = MANUAL_CONTROLS + 1,
	MANUAL_POTIONS = MANUAL_GARDENING + 1,
	MANUAL_CRAFTING = MANUAL_POTIONS + 1,
	MANUAL_CREATURES = MANUAL_CRAFTING + 1,
	MANUAL_WEATHER_NIGHT = MANUAL_CREATURES + 1,
	MANUAL_EXPLORATION_DECORATING = MANUAL_WEATHER_NIGHT + 1,

	HOME_BACKGROUND = MANUAL_EXPLORATION_DECORATING + 1,

	RUNE_STRIP = HOME_BACKGROUND + 1,
	LETTER = RUNE_STRIP + 1,

	RATING_STAR_FILLED = LETTER + 1,
	RATING_STAR_HALF = RATING_STAR_FILLED + 1,
	RATING_STAR_EMPTY = RATING_STAR_HALF + 1,

	PROMPT_KEY_Q = RATING_STAR_EMPTY + 1,
	PROMPT_KEY_E = PROMPT_KEY_Q + 1,
	PROMPT_MOUSE_LEFT = PROMPT_KEY_E + 1,
	PROMPT_MOUSE_RIGHT = PROMPT_MOUSE_LEFT + 1,

	GROUND_GRASS = PROMPT_MOUSE_RIGHT + 1,
	GROUND_SPACE = GROUND_GRASS + 1,
	GROUND_CRYSTAL = GROUND_SPACE + 1,
	GROUND_UNDERWATER = GROUND_CRYSTAL + 1,
	GROUND_FAIRY = GROUND_UNDERWATER + 1,

	CLOCK_SKY = GROUND_FAIRY + 1,
	CLOCK_WEATHER_SUNNY = CLOCK_SKY + 1,
	CLOCK_WEATHER_RAIN = CLOCK_WEATHER_SUNNY + 1,
	CLOCK_WEATHER_WINDY = CLOCK_WEATHER_RAIN + 1,
	CLOCK_WEATHER_SNOW = CLOCK_WEATHER_WINDY + 1,
	CLOCK_WEATHER_STORM = CLOCK_WEATHER_SNOW + 1,
	CLOCK_WEATHER_HEATWAVE = CLOCK_WEATHER_STORM + 1,
	CLOCK_WEATHER_NIGHT = CLOCK_WEATHER_HEATWAVE + 1,

	SPACE_GEMINI = CLOCK_WEATHER_NIGHT + 1,
	SPACE_LIBRA = SPACE_GEMINI + 1,
	SPACE_PISCES = SPACE_LIBRA + 1,
	SPACE_SPARK = SPACE_PISCES + 1,

	CRYSTAL_PINK = SPACE_SPARK + 1,
	CRYSTAL_VIOLET = CRYSTAL_PINK + 1,
	CRYSTAL_YELLOW_GREEN = CRYSTAL_VIOLET + 1,

	UNDERWATER_BLUE_CORAL = CRYSTAL_YELLOW_GREEN + 1,
	UNDERWATER_PEARL_SHELL = UNDERWATER_BLUE_CORAL + 1,
	UNDERWATER_REEF = UNDERWATER_PEARL_SHELL + 1,
	UNDERWATER_STARFISH = UNDERWATER_REEF + 1,
	UNDERWATER_SHELL = UNDERWATER_STARFISH + 1,

	FAIRY_JAR_BLUE = UNDERWATER_SHELL + 1,
	FAIRY_JAR_RED = FAIRY_JAR_BLUE + 1,
	FAIRY_JAR_GREEN = FAIRY_JAR_RED + 1,

	BIOME_LOCK_CLOSED = FAIRY_JAR_GREEN + 1,
	BIOME_LOCK_OPEN = BIOME_LOCK_CLOSED + 1,

	DECOR_CRYSTAL_BLUE = BIOME_LOCK_OPEN + 1,
	DECOR_CRYSTAL_DARK_RED = DECOR_CRYSTAL_BLUE + 1,
	DECOR_CRYSTAL_PINK = DECOR_CRYSTAL_DARK_RED + 1,
	DECOR_CRYSTAL_VIOLET = DECOR_CRYSTAL_PINK + 1,
	DECOR_CRYSTAL_YELLOW_GREEN = DECOR_CRYSTAL_VIOLET + 1,
	DECOR_CRYSTAL_YELLOW = DECOR_CRYSTAL_YELLOW_GREEN + 1,
	DECOR_FAIRY_CURVED_TREE = DECOR_CRYSTAL_YELLOW + 1,
	DECOR_FAIRY_LIGHT_BALLS_TREE = DECOR_FAIRY_CURVED_TREE + 1,
	DECOR_FAIRY_GAZEBO = DECOR_FAIRY_LIGHT_BALLS_TREE + 1,
	DECOR_FAIRY_TREE_IDOL = DECOR_FAIRY_GAZEBO + 1,
	DECOR_UNDERWATER_ANCHOR = DECOR_FAIRY_TREE_IDOL + 1,
	DECOR_UNDERWATER_CRAB = DECOR_UNDERWATER_ANCHOR + 1,
	DECOR_UNDERWATER_STATUE = DECOR_UNDERWATER_CRAB + 1,
	DECOR_UNDERWATER_BROKEN_COLUMN = DECOR_UNDERWATER_STATUE + 1,
	DECOR_SPACE_MOON_PURPLE = DECOR_UNDERWATER_BROKEN_COLUMN + 1,
	DECOR_SPACE_MOON_SAND = DECOR_SPACE_MOON_PURPLE + 1,
	DECOR_SPACE_MOON_RED = DECOR_SPACE_MOON_SAND + 1,
	DECOR_SPACE_STAR_RED = DECOR_SPACE_MOON_RED + 1,
	DECOR_SPACE_STAR_CYAN = DECOR_SPACE_STAR_RED + 1,
	DECOR_SPACE_STAR_YELLOW = DECOR_SPACE_STAR_CYAN + 1,
	DECOR_SPACE_STAR_PINK = DECOR_SPACE_STAR_YELLOW + 1,
	DECOR_SPACE_ASTEROID_A = DECOR_SPACE_STAR_PINK + 1,
	DECOR_SPACE_ASTEROID_B = DECOR_SPACE_ASTEROID_A + 1,
	DECOR_SPACE_ASTEROID_C = DECOR_SPACE_ASTEROID_B + 1,
	DECOR_SPACE_PLANET_BLUE = DECOR_SPACE_ASTEROID_C + 1,
	DECOR_SPACE_PLANET_TEAL = DECOR_SPACE_PLANET_BLUE + 1,

	GUIDE_CURSOR = DECOR_SPACE_PLANET_TEAL + 1,
	ARROW = GUIDE_CURSOR + 1,

	TEXTURE_COUNT = ARROW + 1,
};

const int texture_count = (int)TEXTURE_ASSET_ID::TEXTURE_COUNT;

enum class EFFECT_ASSET_ID
{
	COLOURED = 0,
	EGG = COLOURED + 1,
	PLAYER = EGG + 1,
	TEXTURED = PLAYER + 1,
	// SOIL = TEXTURED + 1,
	// WATER = SOIL + 1,
	GRASS = TEXTURED + 1,
	WATER = GRASS + 1,
	TORCH = WATER + 1,
	SHADOW = TORCH + 1,
	EFFECT_COUNT = SHADOW + 1
};
const int effect_count = (int)EFFECT_ASSET_ID::EFFECT_COUNT;

enum class GEOMETRY_BUFFER_ID
{
	PLAYER = 0,
	SPRITE = PLAYER + 1,
	EGG = SPRITE + 1,
	DEBUG_LINE = EGG + 1,
	SCREEN_TRIANGLE = DEBUG_LINE + 1,
	RAIN_DROP = SCREEN_TRIANGLE + 1,
	GEOMETRY_COUNT = RAIN_DROP + 1
};
const int geometry_count = (int)GEOMETRY_BUFFER_ID::GEOMETRY_COUNT;

struct RenderRequest
{
	TEXTURE_ASSET_ID used_texture = TEXTURE_ASSET_ID::TEXTURE_COUNT;
	EFFECT_ASSET_ID used_effect = EFFECT_ASSET_ID::EFFECT_COUNT;
	GEOMETRY_BUFFER_ID used_geometry = GEOMETRY_BUFFER_ID::GEOMETRY_COUNT;
	RENDER_LAYER layer = RENDER_LAYER::WORLD;
};

enum class GrowthStage
{
	SPROUT,
	BUD,
	MATURE
};

struct Flower
{
	bool growth_paused = false;
	GrowthStage stage = GrowthStage::MATURE;
	Element required_element = Element::WATER;

	float seed_spawn_timer_ms = 0.f;
	float growth_timer_ms = 0.f;
	float sprite_offset_y = 0.f;
	int seed_cycle = 2;
	TEXTURE_ASSET_ID sprout_texture = TEXTURE_ASSET_ID::FLOWER_BLUE_SPROUTS;
	TEXTURE_ASSET_ID bud_texture = TEXTURE_ASSET_ID::FLOWER_BLUE_BUD;
	TEXTURE_ASSET_ID mature_texture = TEXTURE_ASSET_ID::FLOWER_BLUE;

	int next_seed_slot = 0;
};

/* Potion System Components */
struct Potion
{
	bool is_flying = false;
	bool is_visible = false;

	// Properties for trajectory calculation
	vec2 start_pos = {0, 0};	 // Where the potion start its launching
	float elapsed_seconds = 0.f; // Flight elapsed time in seconds

	Entity target_soil;
	Element target_element;
	bool destroys_obstacles = false;
	bool destroys_flowers = false;

	vec2 wind_offset = {0.f, 0.f}; // how far the wind has pushed it sideways by the time it lands
	bool splatters = false;		   // thrown in the rain: the splash around the centre tile lands in random spots
};

/* Preivews */
struct ThrowingDotPreview
{
	float time_fraction = 0;
	float ground_y = 0;
};

struct ThrowingElementPreview
{
	Element element;
};

struct PlacementPreview
{
	bool can_place = false;
};

struct BreakablePreview
{
};

struct PickupPreview
{
	bool can_pick_up = false;
};

struct FeedPreview
{
	bool can_feed = false;
};

struct AnimationSegment
{
	std::vector<int> frames;
	float frame_duration_ms = 200.f;
	bool loop = true;
	int column_offset = 0;
};

struct Animation
{
	// spritesheet position
	int row = 0;

	// direction
	int direction = 0;

	// playback
	float timer_ms = 0.f;
	int frame_index = 0;

	// spritesheet dimensions
	int columns = 1;
	int rows = 1;

	// animations availavle
	std::vector<AnimationSegment> segments;

	// current animation
	int current_segment = 0;

	bool play = false;
};

struct Selectable
{
};

struct SortFollow // helps to sort rendering right in front of specific entity
{
	Entity target;
	float bias = 0.1f;
};

struct Height
{
	float h = 0.f; // height from grount, motion.position is ground point (basically z value)
};

struct OcclusionFade
{
	float alpha = 1.f;							// current opacity
	float zone_top = -0.5f, zone_bottom = 0.1f; // trigger area, as fractions of sprite height from its centre (tree default)
	float zone_half_width = 0.4f;
	float min_alpha = 0.35f; // how see-through when triggered
};

struct Crow
{
};

struct Fade
{
	float alpha = 1.f;
	float speed = 0.f; // alpha change per ms (negative = fading out)
	bool remove_when_gone = true;
};

inline float pulse_wave(float counter_ms, float duration_ms)
{
	float half = duration_ms / 2.f;
	return (counter_ms < half) ? counter_ms / half : (duration_ms - counter_ms) / half;
}

struct Glow
{
	vec3 colour = {1.f, 1.f, 1.f};
	bool pulsing = true;

	// pulsing = true
	float min_amount = 0.05f;
	float max_amount = 0.45f;
	float counter_ms = 0.f;
	float duration_ms = 1600.f;

	// pulsing = false
	float target = 0.f;
	float speed = 0.f; // amount per ms

	float amount = 0.f; // current value, the renderer reads this
};

struct UVScroll
{
	vec2 speed = {0.f, 0.f};
	vec2 offset = {0.f, 0.f};
	vec2 repeat = {1.f, 1.f};
};