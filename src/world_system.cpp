// Header
#include "world_system.hpp"
#include "world_init.hpp"
#include "cutscene_scripts.hpp"
#include "vfx_system.hpp"
#include "sound_utils.hpp"

// stlib
#include <algorithm>
#include <cassert>
#include <cmath>
#include <sstream>
#include <map>

#include "physics_system.hpp"
#include "day_night_system.hpp"
#include <iostream>

#include "ui_layout.hpp"
#include <filesystem>
#include <system_error>

#include "../ext/stb_image/stb_image.h"

#include "ai_system.hpp"

#include <iomanip>
#ifdef _WIN32
#define NOMINMAX           
#define WIN32_LEAN_AND_MEAN 
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h> 
#endif

// moved max rain to common
const float RING_RADIUS = 140.f;
const float RING_DEADZONE = 20.f;
const vec2 RING_OFFSET = {0.f, 0.f};
const vec2 RING_ICON_SIZE = {36.f, 42.f};
const int MAX_PIPS = 10;
const int POTION_PREVIEW_DOT_COUNT = 15;
const int MAX_THROW_RANGE_TILES = 3;
const int MAX_OBSTACLE_PLACEMENT_RANGE_TILES = 3;
const int MAX_SEED_PLACEMENT_RANGE_TILES = 2;
const int MAX_PLANT_EATERS = 6;
const int MAX_PLANT_DRAINERS = 6;
const int MAX_OBSTACLE_CREATORS = 5;
const int FLOWERS_PER_DIFFICULTY_STEP = 5;
const float RAIN_SKID_DISTANCE_TILES = 1.f; // how far the player slides after stopping while it rains
const float WIND_POTION_DRIFT_TILES = 2.f;
const float WIND_WALK_EFFECT = 0.35f; // walking with the wind: +35% speed, against it: -35%
const vec2 ALTAR_SIZE = vec2(13, 13) * ground_tile_size;

// ---- Sound volumes  (0 - 1) ----
const float MUSIC_VOLUME = 0.13f; // background music
const float RAIN_VOLUME = 0.7f;
const float WIND_VOLUME = 0.5f;
const float ITEM_PICKUP_VOLUME = 0.2f;
const float THROW_VOLUME = 0.4f;
const float BUILD_VOLUME = 1.f;
const float BOMB_VOLUME = 0.5f;
const float SLIME_CHEW_VOLUME = 0.2f;
const float DRAINER_SLURP_VOLUME = 0.3f;
const float SLIME_SCREAM_VOLUME = 0.25f;
const float CRAFTING_SUCCESS_VOLUME = 0.3f;
const float CRAFTING_FAIL_VOLUME = 0.22f;
const float UI_CLICK_VOLUME = 0.4f;
const float MENU_OPEN_CLOSE_VOLUME = 0.3f;
const float INVENTORY_OPEN_CLOSE_VOLUME = 0.6f;
const float RATING_ANNOUNCEMENT_VOLUME = 0.5f;
const float STEP_VOLUME = 0.25f;
const float POTION_SPLASH_VOLUME = 0.3f;
const float FOG_IN_VOLUME = 0.5f;
const float FOG_CLEAR_VOLUME = 0.5f;
const float CROW_FLY_VOLUME = 0.2f;
const float LETTER_FALL_VOLUME = 0.4f;
const float SHOO_VOLUME = 0.5f;
const float SLIME_SLIDE_VOLUME = 0.25f;
const float MUSHROOM_ROCK_VOLUME = 0.45f;
const float MUSHROOM_NOM_VOLUME = 0.5f;
const float MUSHROOM_SNORE_VOLUME = 0.3f;
const float HEATWAVE_VOLUME = 0.5f;
const float SNOW_VOLUME = 0.5f;
const float RING_SELECT_VOLUME = 0.35f;
const float LOCK_DENIED_VOLUME = 0.5f;
const float CHIME_VOLUME = 0.4f;
const float TORCH_LIGHT_VOLUME = 0.5f;
const float PLANT_SEED_VOLUME = 0.45f;
const float THUNDER_VOLUME = 0.6f;
const float RUNE_VOLUME = 0.5f;
const float SKY_POTION_VOLUME = 0.35f;
const float SEED_TOSS_VOLUME = 0.45f;
const std::string WEATHER_ICON_LINE = "See that little weather thing up top? Hover over it. It tells you what the sky's doing. Like a cheat sheet. For you. Because you need one.";
// always-visible ring in the bottom right corner (screen pixels, y goes down)
// raised a bit so it stays clear of the tutorial goal bar along the bottom
// styled like the inventory: a paper cell behind each item (no panel, so the game stays visible)
const float RING_HUD_RADIUS = 118.f; // big enough that the cells don't overlap
const float RING_HUD_CELL = 56.f;    // paper cell size (inventory cells are 72)
// same ~14px gap to the right and bottom edges of the screen
const vec2 RING_HUD_CENTER = {window_width_px - RING_HUD_RADIUS - 40.f, window_height_px - RING_HUD_RADIUS - 35.f};
// during the tutorial the goal bar runs along the bottom, so the ring sits a bit higher to stay clear of it
const vec2 RING_HUD_CENTER_TUTORIAL = {window_width_px - RING_HUD_RADIUS - 40.f, window_height_px - RING_HUD_RADIUS - 76.f};
// greyed out unless the player just used it
const float RING_HUD_FADE_SPEED = 6.f;    // higher = greys out / brightens faster
const float RING_HUD_IDLE_BRIGHTNESS = 0.65f;
const float RING_HUD_IDLE_ALPHA = 0.6f;
const float RING_HUD_HELD_CELL_SCALE = 1.15f; // the held item's cell is drawn a bit bigger
const vec2 RING_HUD_ICON_SIZE = {36.f, 42.f};
const float HOTBAR_SPACING = 64.f;
const vec2 HOTBAR_CENTER = {window_width_px / 2.f, window_height_px - 50.f};
const vec2 HOTBAR_ICON_SIZE = {44.f, 52.f};

static bool is_picnic_decoration_pair(DecorationType first, DecorationType second)
{
	return (first == DecorationType::PICNIC_BASKET &&
			second == DecorationType::PICNIC_BLANKET) ||
		   (first == DecorationType::PICNIC_BLANKET &&
			second == DecorationType::PICNIC_BASKET);
}

// what each item looks like (placeholder textures, tinted to tell them apart)
struct ItemDef
{
	const char *name;
	TEXTURE_ASSET_ID texture;
	vec3 tint;
};

static ItemDef get_item_def(ItemType type)
{
	switch (type)
	{
	case ItemType::SEED_1:
		return {"Seed 1", TEXTURE_ASSET_ID::SEED_BAG_BLUE, {1.f, 1.f, 1.f}};
	case ItemType::SEED_2:
		return {"Seed 2", TEXTURE_ASSET_ID::SEED_BAG_RED, {1.f, 1.f, 1.f}};
	case ItemType::SEED_3:
		return {"Seed 3", TEXTURE_ASSET_ID::SEED_BAG_YELLOW, {1.f, 1.f, 1.f}};
	case ItemType::SEED_4:
		return {"Seed 4", TEXTURE_ASSET_ID::SEED_BAG_WHITE, {1.f, 1.f, 1.f}};
	case ItemType::POTION_1:
		return {"Potion 1", TEXTURE_ASSET_ID::POTION_BLUE, {1.f, 1.f, 1.f}};
	case ItemType::POTION_2:
		return {"Potion 2", TEXTURE_ASSET_ID::POTION_RED, {1.f, 1.f, 1.f}};
	case ItemType::POTION_3:
		return {"Potion 3", TEXTURE_ASSET_ID::POTION_YELLOW, {1.f, 1.f, 1.f}};
	case ItemType::POTION_4:
		return {"Potion 4", TEXTURE_ASSET_ID::POTION_WHITE, {1.f, 1.f, 1.f}};
	case ItemType::POTION_5:
		return {"Potion 5", TEXTURE_ASSET_ID::POTION_BLACK, {1.f, 1.f, 1.f}};
	case ItemType::POTION_6:
		return {"Flower-clearing Potion", TEXTURE_ASSET_ID::POTION_GREEN, {1.f, 1.f, 1.f}};
	case ItemType::TORCH_FIRE:
		return {"Fire Torch", TEXTURE_ASSET_ID::TORCH_RED, {1.f, 1.f, 1.f}};
	case ItemType::TORCH_ICE:
		return {"Ice Torch", TEXTURE_ASSET_ID::TORCH_WHITE, {1.f, 1.f, 1.f}};
	case ItemType::TORCH_WATER:
		return {"Water Torch", TEXTURE_ASSET_ID::TORCH_BLUE, {1.f, 1.f, 1.f}};
	case ItemType::TORCH_LIGHTNING:
		return {"Lightning Torch", TEXTURE_ASSET_ID::TORCH_YELLOW, {1.f, 1.f, 1.f}};
	case ItemType::FENCE:
		return {"Fence", TEXTURE_ASSET_ID::WOOD_FENCE, {1.f, 1.f, 1.f}};
	case ItemType::WOOD_PATH:
		return {"Wood Path", TEXTURE_ASSET_ID::WOOD_PATH, {1.f, 1.f, 1.f}};
	case ItemType::BED:
		return {"Bed", TEXTURE_ASSET_ID::BED, {1.f, 1.f, 1.f}};
	case ItemType::STONE_POT:
		return {"Stone Pot", TEXTURE_ASSET_ID::STONE_POT, {1.f, 1.f, 1.f}};
	case ItemType::CHRISTMAS_TREE:
		return {"Christmas Tree", TEXTURE_ASSET_ID::CHRISTMAS_TREE, {1.f, 1.f, 1.f}};
	case ItemType::WOOD_BENCH:
		return {"Wood Bench", TEXTURE_ASSET_ID::WOOD_BENCH, {1.f, 1.f, 1.f}};
	case ItemType::PICNIC_BASKET:
		return {"Picnic Basket", TEXTURE_ASSET_ID::PICNIC_BASKET, {1.f, 1.f, 1.f}};
	case ItemType::PICNIC_BLANKET:
		return {"Picnic Blanket", TEXTURE_ASSET_ID::PICNIC_BLANKET, {1.f, 1.f, 1.f}};
	case ItemType::STONE_BENCH:
		return {"Stone Bench", TEXTURE_ASSET_ID::STONE_BENCH, {1.f, 1.f, 1.f}};
	case ItemType::PRAYER_STATUE:
		return {"Prayer Statue", TEXTURE_ASSET_ID::PRAYER_STATUE, {1.f, 1.f, 1.f}};
	case ItemType::POND:
		return {"Pond", TEXTURE_ASSET_ID::POND, {1.f, 1.f, 1.f}};
	case ItemType::BIRDHOUSE:
		return {"Birdhouse", TEXTURE_ASSET_ID::BIRDHOUSE, {1.f, 1.f, 1.f}};
	case ItemType::FLOATING_CRYSTAL:
		return {"Floating Crystal", TEXTURE_ASSET_ID::FLOATING_CRYSTAL, {1.f, 1.f, 1.f}};
	case ItemType::FROG_STATUE:
		return {"Frog Statue", TEXTURE_ASSET_ID::FROG_STATUE, {1.f, 1.f, 1.f}};
	case ItemType::ORB_MAN_STATUE:
		return {"Orb Statue", TEXTURE_ASSET_ID::ORB_MAN_STATUE, {1.f, 1.f, 1.f}};
	case ItemType::FENCE_GATE:
		return {"Fence Gate", TEXTURE_ASSET_ID::FENCE_GATE, {1.f, 1.f, 1.f}};
	case ItemType::BANNER_CROW:
		return {"Crow Banner", TEXTURE_ASSET_ID::BANNER_CROW, {1.f, 1.f, 1.f}};
	case ItemType::BANNER_CRYSTAL:
		return {"Crystal Banner", TEXTURE_ASSET_ID::BANNER_CRYSTAL, {1.f, 1.f, 1.f}};
	case ItemType::BANNER_HEART:
		return {"Heart Banner", TEXTURE_ASSET_ID::BANNER_HEART, {1.f, 1.f, 1.f}};
	case ItemType::BANNER_MUSHROOM:
		return {"Mushroom Banner", TEXTURE_ASSET_ID::BANNER_MUSHROOM, {1.f, 1.f, 1.f}};
	case ItemType::BANNER_SPACE:
		return {"Space Banner", TEXTURE_ASSET_ID::BANNER_SPACE, {1.f, 1.f, 1.f}};
	case ItemType::BANNER_SQUID:
		return {"Squid Banner", TEXTURE_ASSET_ID::BANNER_SQUID, {1.f, 1.f, 1.f}};
	case ItemType::CRYSTAL_BALL:
		return {"Crystal Ball", TEXTURE_ASSET_ID::CRYSTAL_BALL, {1.f, 1.f, 1.f}};
	case ItemType::CRYSTAL_SHELF:
		return {"Crystal Shelf", TEXTURE_ASSET_ID::CRYSTAL_SHELF, {1.f, 1.f, 1.f}};
	case ItemType::RUNE_STONE:
		return {"Rune Stone", TEXTURE_ASSET_ID::RUNE_STONE, {1.f, 1.f, 1.f}};
	case ItemType::THRONE:
		return {"Throne", TEXTURE_ASSET_ID::THRONE, {1.f, 1.f, 1.f}};
	case ItemType::WELL:
		return {"Well", TEXTURE_ASSET_ID::WELL, {1.f, 1.f, 1.f}};
	case ItemType::SILVER_FIRE_TROPHY:
		return {"Silver Fire Trophy", TEXTURE_ASSET_ID::SILVER_FIRE_TROPHY, {1.f, 1.f, 1.f}};
	case ItemType::SILVER_ICE_TROPHY:
		return {"Silver Ice Trophy", TEXTURE_ASSET_ID::SILVER_ICE_TROPHY, {1.f, 1.f, 1.f}};
	case ItemType::SILVER_LIGHTNING_TROPHY:
		return {"Silver Lightning Trophy", TEXTURE_ASSET_ID::SILVER_LIGHTNING_TROPHY, {1.f, 1.f, 1.f}};
	case ItemType::SILVER_WATER_TROPHY:
		return {"Silver Water Trophy", TEXTURE_ASSET_ID::SILVER_WATER_TROPHY, {1.f, 1.f, 1.f}};
	case ItemType::GOLD_FIRE_TROPHY:
		return {"Gold Fire Trophy", TEXTURE_ASSET_ID::GOLD_FIRE_TROPHY, {1.f, 1.f, 1.f}};
	case ItemType::GOLD_ICE_TROPHY:
		return {"Gold Ice Trophy", TEXTURE_ASSET_ID::GOLD_ICE_TROPHY, {1.f, 1.f, 1.f}};
	case ItemType::GOLD_LIGHTNING_TROPHY:
		return {"Gold Lightning Trophy", TEXTURE_ASSET_ID::GOLD_LIGHTNING_TROPHY, {1.f, 1.f, 1.f}};
	case ItemType::GOLD_WATER_TROPHY:
		return {"Gold Water Trophy", TEXTURE_ASSET_ID::GOLD_WATER_TROPHY, {1.f, 1.f, 1.f}};
	case ItemType::FINAL_TROPHY:
		return {"Final Trophy", TEXTURE_ASSET_ID::FINAL_TROPHY, {1.f, 1.f, 1.f}};
	}
	return {"Unknown", TEXTURE_ASSET_ID::SEED_BAG_BLUE, {1.f, 1.f, 1.f}};
}

static std::optional<ItemType> item_type_for_decoration(DecorationType type)
{
	switch (type)
	{
	case DecorationType::FENCE:
		return ItemType::FENCE;
	case DecorationType::FENCE_GATE:
		return ItemType::FENCE_GATE;
	case DecorationType::WOOD_PATH:
		return ItemType::WOOD_PATH;
	case DecorationType::TORCH:
		return std::nullopt;
	case DecorationType::BED:
		return ItemType::BED;
	case DecorationType::STONE_POT:
		return ItemType::STONE_POT;
	case DecorationType::CHRISTMAS_TREE:
		return ItemType::CHRISTMAS_TREE;
	case DecorationType::WOOD_BENCH:
		return ItemType::WOOD_BENCH;
	case DecorationType::PICNIC_BASKET:
		return ItemType::PICNIC_BASKET;
	case DecorationType::PICNIC_BLANKET:
		return ItemType::PICNIC_BLANKET;
	case DecorationType::STONE_BENCH:
		return ItemType::STONE_BENCH;
	case DecorationType::PRAYER_STATUE:
		return ItemType::PRAYER_STATUE;
	case DecorationType::POND:
		return ItemType::POND;
	case DecorationType::BIRDHOUSE:
		return ItemType::BIRDHOUSE;
	case DecorationType::FLOATING_CRYSTAL:
		return ItemType::FLOATING_CRYSTAL;
	case DecorationType::FROG_STATUE:
		return ItemType::FROG_STATUE;
	case DecorationType::ORB_MAN_STATUE:
		return ItemType::ORB_MAN_STATUE;
	case DecorationType::BANNER_CROW:
		return ItemType::BANNER_CROW;
	case DecorationType::BANNER_CRYSTAL:
		return ItemType::BANNER_CRYSTAL;
	case DecorationType::BANNER_HEART:
		return ItemType::BANNER_HEART;
	case DecorationType::BANNER_MUSHROOM:
		return ItemType::BANNER_MUSHROOM;
	case DecorationType::BANNER_SPACE:
		return ItemType::BANNER_SPACE;
	case DecorationType::BANNER_SQUID:
		return ItemType::BANNER_SQUID;
	case DecorationType::CRYSTAL_BALL:
		return ItemType::CRYSTAL_BALL;
	case DecorationType::CRYSTAL_SHELF:
		return ItemType::CRYSTAL_SHELF;
	case DecorationType::RUNE_STONE:
		return ItemType::RUNE_STONE;
	case DecorationType::THRONE:
		return ItemType::THRONE;
	case DecorationType::WELL:
		return ItemType::WELL;
	case DecorationType::SILVER_FIRE_TROPHY:
		return ItemType::SILVER_FIRE_TROPHY;
	case DecorationType::SILVER_ICE_TROPHY:
		return ItemType::SILVER_ICE_TROPHY;
	case DecorationType::SILVER_LIGHTNING_TROPHY:
		return ItemType::SILVER_LIGHTNING_TROPHY;
	case DecorationType::SILVER_WATER_TROPHY:
		return ItemType::SILVER_WATER_TROPHY;
	case DecorationType::GOLD_FIRE_TROPHY:
		return ItemType::GOLD_FIRE_TROPHY;
	case DecorationType::GOLD_ICE_TROPHY:
		return ItemType::GOLD_ICE_TROPHY;
	case DecorationType::GOLD_LIGHTNING_TROPHY:
		return ItemType::GOLD_LIGHTNING_TROPHY;
	case DecorationType::GOLD_WATER_TROPHY:
		return ItemType::GOLD_WATER_TROPHY;
	case DecorationType::FINAL_TROPHY:
		return ItemType::FINAL_TROPHY;
	}
	return std::nullopt;
}

static bool is_torch_item(ItemType type)
{
	return type >= ItemType::TORCH_FIRE && type <= ItemType::TORCH_LIGHTNING;
}

struct ItemIconFrame
{
	ivec2 grid = {1, 1};
	ivec2 cell = {0, 0};
};

static ItemIconFrame get_item_icon_frame(ItemType type)
{
	if (is_torch_item(type))
		return {{1, 8}, {0, 0}};

	switch (type)
	{
	case ItemType::FENCE:
		return {{4, 4}, {0, 3}};
	case ItemType::WOOD_PATH:
		return {{4, 4}, {0, 1}};
	case ItemType::FENCE_GATE:
		return {{1, 4}, {0, 3}};
	default:
		return {};
	}
}

static void apply_item_icon_frame(Entity entity, ItemType type)
{
	const ItemIconFrame icon = get_item_icon_frame(type);
	if (icon.grid.x == 1 && icon.grid.y == 1)
		return;

	Animation &animation = registry.animations.emplace(entity);
	animation.columns = icon.grid.x;
	animation.rows = icon.grid.y;
	animation.row = icon.cell.y;
	animation.direction = icon.cell.x;
}

static Element get_torch_element(ItemType type)
{
	switch (type)
	{
	case ItemType::TORCH_FIRE:
		return Element::FIRE;
	case ItemType::TORCH_ICE:
		return Element::ICE;
	case ItemType::TORCH_WATER:
		return Element::WATER;
	case ItemType::TORCH_LIGHTNING:
		return Element::LIGHTNING;
	default:
		return Element::NEUTRAL;
	}
}

static Element get_seed_element(ItemType type)
{
	switch (type)
	{
	case ItemType::SEED_1:
		return Element::WATER; // blue
	case ItemType::SEED_2:
		return Element::FIRE; // red
	case ItemType::SEED_3:
		return Element::LIGHTNING; // yellow
	case ItemType::SEED_4:
		return Element::ICE; // white
	default:
		return Element::NEUTRAL;
	}
}

static bool is_potion_item(ItemType type)
{
	return type >= ItemType::POTION_1 && type <= ItemType::POTION_6;
}

static std::string crafting_item_description(TEXTURE_ASSET_ID texture)
{
	switch (texture)
	{
	case TEXTURE_ASSET_ID::POTION_BLUE:
		return "Water potion: Turns ground to water, which water plants absorb to grow.";
	case TEXTURE_ASSET_ID::POTION_RED:
		return "Fire Potion: Turns ground to fire, which fire plants absorb to grow.";
	case TEXTURE_ASSET_ID::POTION_YELLOW:
		return "Lightning Potion: Turns ground to lightning, which lightning plants absorb to grow.";
	case TEXTURE_ASSET_ID::POTION_WHITE:
		return "Ice Potion: Turns ground to ice, which ice plants absorb to grow.";
	case TEXTURE_ASSET_ID::POTION_GREEN:
		return "Flower-clearing Potion: Destroys the flower on the targeted tile.";
	case TEXTURE_ASSET_ID::POTION_BLACK:
		return "obstacle-clearing: Destroys obstacles in an area, leaving behind materials to collect.";
	case TEXTURE_ASSET_ID::TORCH_RED:
		return "Fire torch: A decorative torch that burns a firey red.";
	case TEXTURE_ASSET_ID::TORCH_WHITE:
		return "Ice torch: A decorative torch that glows with a frosty light.";
	case TEXTURE_ASSET_ID::TORCH_BLUE:
		return "Water Torch: A decorative torch that burns a cool blue.";
	case TEXTURE_ASSET_ID::TORCH_YELLOW:
		return "Lightning torch: A decorative torch that glows with sparks of electricity.";
	case TEXTURE_ASSET_ID::WOOD_FENCE:
		return "Fence: A solid, wood fence guaranteed to keep out pests.";
	case TEXTURE_ASSET_ID::FENCE_GATE:
		return "Fence Gate: A gate that opens and closes when right clicked.";
	case TEXTURE_ASSET_ID::WOOD_PATH:
		return "Wood Path: A simple wood path to mark your routes.";
	case TEXTURE_ASSET_ID::BED:
		return "Bed: A comfy bed that strangely has no sheets under the blanket.";
	case TEXTURE_ASSET_ID::STONE_POT:
		return "Stone Pot: A simple decorative pot.";
	case TEXTURE_ASSET_ID::CHRISTMAS_TREE:
		return "Christmas Tree: A decorated tree to celebrate the holidays.";
	case TEXTURE_ASSET_ID::WOOD_BENCH:
		return "Wood Bench: A sturdy bench to take a break after a long day.";
	case TEXTURE_ASSET_ID::PICNIC_BASKET:
		return "Picnic Basket: A thatch basket to carry your lunch.";
	case TEXTURE_ASSET_ID::PICNIC_BLANKET:
		return "Picnic Blanket: A soft blanket perfect for a picnic.";
	case TEXTURE_ASSET_ID::STONE_BENCH:
		return "Stone Bench: A perfect spot to soak up the sun.";
	case TEXTURE_ASSET_ID::PRAYER_STATUE:
		return "Prayer Statue: A statue depicting a devoted follower in prayer.";
	case TEXTURE_ASSET_ID::POND:
		return "Pond: A small pool of water to cool off in on warm days.";
	case TEXTURE_ASSET_ID::BIRDHOUSE:
		return "Birdhouse: A small birdhouse. Maybe the Crow will like it?";
	case TEXTURE_ASSET_ID::FLOATING_CRYSTAL:
		return "Floating Crystal: A large crystal imbued with powerful magic which lets it float.";
	case TEXTURE_ASSET_ID::FROG_STATUE:
		return "Frog Statue: A statue of a frog from a distant land.";
	case TEXTURE_ASSET_ID::ORB_MAN_STATUE:
		return "Orb Statue: The orb held by this statue is rumored to come from another galaxy.";
	case TEXTURE_ASSET_ID::BANNER_CROW:
		return "Crow Banner: A banner depicting the Crow.";
	case TEXTURE_ASSET_ID::BANNER_CRYSTAL:
		return "Crystal Banner: A banner depicting a brilliant crystal.";
	case TEXTURE_ASSET_ID::BANNER_HEART:
		return "Heart Banner: A banner depicting a love heart.";
	case TEXTURE_ASSET_ID::BANNER_MUSHROOM:
		return "Mushroom Banner: A banner depicting some mushrooms.";
	case TEXTURE_ASSET_ID::BANNER_SPACE:
		return "Space Banner: A banner depicting some stars.";
	case TEXTURE_ASSET_ID::BANNER_SQUID:
		return "Squid Banner: A banner depicting a squid.";
	case TEXTURE_ASSET_ID::CRYSTAL_BALL:
		return "Crystal Ball: A foggy crystal said to reveal the future.";
	case TEXTURE_ASSET_ID::CRYSTAL_SHELF:
		return "Crystal Shelf: A crystalline shelf to store one's books.";
	case TEXTURE_ASSET_ID::RUNE_STONE:
		return "Rune Stone: An old looking rock with writing you can't decipher";
	case TEXTURE_ASSET_ID::THRONE:
		return "Throne: A chair fit for a ruler.";
	case TEXTURE_ASSET_ID::WELL:
		return "Well: A hole full of water. Maybe you can make a wish.";
	case TEXTURE_ASSET_ID::SILVER_FIRE_TROPHY:
		return "Silver Fire Trophy: A trophy to denote a moderate feat.";
	case TEXTURE_ASSET_ID::SILVER_ICE_TROPHY:
		return "Silver Ice Trophy: A trophy to denote a moderate feat.";
	case TEXTURE_ASSET_ID::SILVER_LIGHTNING_TROPHY:
		return "Silver Lightning Trophy: A trophy to denote a moderate feat.";
	case TEXTURE_ASSET_ID::SILVER_WATER_TROPHY:
		return "Silver Water Trophy: A trophy to denote a moderate feat.";
	case TEXTURE_ASSET_ID::GOLD_FIRE_TROPHY:
		return "Gold Fire Trophy: Only the truly worthy can call this their own.";
	case TEXTURE_ASSET_ID::GOLD_ICE_TROPHY:
		return "Gold Ice Trophy: Only the truly worthy can call this their own.";
	case TEXTURE_ASSET_ID::GOLD_LIGHTNING_TROPHY:
		return "Gold Lightning Trophy: Only the truly worthy can call this their own.";
	case TEXTURE_ASSET_ID::GOLD_WATER_TROPHY:
		return "Gold Water Trophy: Only the truly worthy can call this their own.";
	case TEXTURE_ASSET_ID::FINAL_TROPHY:
		return "Final Trophy: Grow the plants. Embrace the plants. Become the plant.";
	default:
		return {};
	}
}

// a small white square that follows the player (ring outline and counter pips)
static void spawn_ring_dot(vec2 center, vec2 offset, float size)
{
	Entity dot = Entity();
	Motion &m = registry.motions.emplace(dot);
	m.position = center + offset;
	m.scale = {size, size};
	registry.colors.insert(dot, {1.f, 1.f, 1.f});
	registry.renderRequests.insert(dot, {TEXTURE_ASSET_ID::TEXTURE_COUNT,
										 EFFECT_ASSET_ID::EGG,
										 GEOMETRY_BUFFER_ID::RAIN_DROP,
										 RENDER_LAYER::OVERLAY});
	registry.ringDots.emplace(dot, RingDot{offset});
}

// create the world
WorldSystem::WorldSystem()
{
}

WorldSystem::~WorldSystem()
{
	// destroy music components
	if (background_music != nullptr)
		Mix_FreeMusic(background_music);

	if (salmon_dead_sound != nullptr)
		Mix_FreeChunk(salmon_dead_sound);
	if (salmon_eat_sound != nullptr)
		Mix_FreeChunk(salmon_eat_sound);
	for (Mix_Chunk *chunk : crow_short_sounds)
		if (chunk != nullptr)
			Mix_FreeChunk(chunk);
	for (Mix_Chunk *chunk : crow_end_sounds)
		if (chunk != nullptr)
			Mix_FreeChunk(chunk);
	if (crow_caw_sound != nullptr)
		Mix_FreeChunk(crow_caw_sound);
	if (crow_steal_sound != nullptr)
		Mix_FreeChunk(crow_steal_sound);
	if (shake_sound != nullptr)
		Mix_FreeChunk(shake_sound);
	if (rating_announcement_sound != nullptr)
		Mix_FreeChunk(rating_announcement_sound);
	for (Mix_Chunk *chunk : item_pickup_sounds)
		if (chunk != nullptr)
			Mix_FreeChunk(chunk);
	for (Mix_Chunk *chunk : throw_sounds)
		if (chunk != nullptr)
			Mix_FreeChunk(chunk);
	for (Mix_Chunk *chunk : intro_layers)
		if (chunk != nullptr)
			Mix_FreeChunk(chunk);
	if (intro_lead_in != nullptr)
		Mix_FreeChunk(intro_lead_in);
	if (rain_sound != nullptr)
		Mix_FreeChunk(rain_sound);
	if (wind_sound != nullptr)
		Mix_FreeChunk(wind_sound);
	if (slime_scream_sound != nullptr)
		Mix_FreeChunk(slime_scream_sound);
	for (Mix_Chunk *chunk : build_sounds)
		if (chunk != nullptr)
			Mix_FreeChunk(chunk);
	if (bomb_sound != nullptr)
		Mix_FreeChunk(bomb_sound);
	for (Mix_Chunk *chunk : potion_splash_sounds)
		if (chunk != nullptr)
			Mix_FreeChunk(chunk);
	for (Mix_Chunk *chunk : slime_chew_sounds)
		if (chunk != nullptr)
			Mix_FreeChunk(chunk);
	if (crafting_success_sound != nullptr)
		Mix_FreeChunk(crafting_success_sound);
	if (crafting_fail_sound != nullptr)
		Mix_FreeChunk(crafting_fail_sound);
	if (ui_click_sound != nullptr)
		Mix_FreeChunk(ui_click_sound);
	if (menu_open_sound != nullptr)
		Mix_FreeChunk(menu_open_sound);
	if (menu_close_sound != nullptr)
		Mix_FreeChunk(menu_close_sound);
	if (inventory_open_sound != nullptr)
		Mix_FreeChunk(inventory_open_sound);
	if (inventory_close_sound != nullptr)
		Mix_FreeChunk(inventory_close_sound);
	for (Mix_Chunk *chunk : drainer_slurp_sounds)
		if (chunk != nullptr)
			Mix_FreeChunk(chunk);

	Mix_CloseAudio();

	// Destroy all created components
	registry.clear_all_components();

	// Close the window
	glfwDestroyWindow(window);
}

// Debugging
namespace
{
	void glfw_err_cb(int error, const char *desc)
	{
		fprintf(stderr, "%d: %s", error, desc);
	}
}

// World initialization
// Note, this has a lot of OpenGL specific things, could be moved to the renderer
GLFWwindow *WorldSystem::create_window()
{
	///////////////////////////////////////
	// Initialize GLFW
	glfwSetErrorCallback(glfw_err_cb);
	if (!glfwInit())
	{
		fprintf(stderr, "Failed to initialize GLFW");
		return nullptr;
	}

	//-------------------------------------------------------------------------
	// If you are on Linux or Windows, you can change these 2 numbers to 4 and 3 and
	// enable the glDebugMessageCallback to have OpenGL catch your mistakes for you.
	// GLFW / OGL Initialization
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GL_TRUE);
#if __APPLE__
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
	glfwWindowHint(GLFW_RESIZABLE, 0);

	// Create the main window (for rendering, keyboard, and mouse input)
	glfwWindowHint(GLFW_RESIZABLE, 0);
	glfwWindowHint(GLFW_AUTO_ICONIFY, GLFW_FALSE);
	window = glfwCreateWindow(window_width_px, window_height_px, "Bloom & Brew", nullptr, nullptr);
	if (window == nullptr)
	{
		fprintf(stderr, "Failed to glfwCreateWindow");
		return nullptr;
	}

	// Setting callbacks to member functions (that's why the redirect is needed)
	// Input is handled using GLFW, for more info see
	// http://www.glfw.org/docs/latest/input_guide.html
	glfwSetWindowUserPointer(window, this);
	auto key_redirect = [](GLFWwindow *wnd, int _0, int _1, int _2, int _3)
	{ ((WorldSystem *)glfwGetWindowUserPointer(wnd))->on_key(_0, _1, _2, _3); };
	auto cursor_pos_redirect = [](GLFWwindow *wnd, double _0, double _1)
	{
		WorldSystem *w = (WorldSystem *)glfwGetWindowUserPointer(wnd);
		w->on_mouse_move(w->to_game_coords({(float)_0, (float)_1}));
	};
	auto mouse_button_redirect = [](GLFWwindow *wnd, int _0, int _1, int _2)
	{ ((WorldSystem *)glfwGetWindowUserPointer(wnd))->on_mouse_button(_0, _1, _2); };
	auto scroll_redirect = [](GLFWwindow *wnd, double _0, double _1)
	{ ((WorldSystem *)glfwGetWindowUserPointer(wnd))->on_scroll(_0, _1); };
	glfwSetKeyCallback(window, key_redirect);
	glfwSetCursorPosCallback(window, cursor_pos_redirect);
	glfwSetMouseButtonCallback(window, mouse_button_redirect);
	glfwSetScrollCallback(window, scroll_redirect);
	load_cursors();

	//////////////////////////////////////
	// Loading music and sounds with SDL
	if (SDL_Init(SDL_INIT_AUDIO) < 0)
	{
		fprintf(stderr, "Failed to initialize SDL Audio");
		return nullptr;
	}
	if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) == -1)
	{
		fprintf(stderr, "Failed to open audio device");
		return nullptr;
	}

	background_music = Mix_LoadMUS(audio_path("music.wav").c_str());
	salmon_dead_sound = Mix_LoadWAV(audio_path("death_sound.wav").c_str());
	salmon_eat_sound = Mix_LoadWAV(audio_path("eat_sound.wav").c_str());
	rain_sound = Mix_LoadWAV(audio_path("rain_sound.wav").c_str());
	wind_sound = Mix_LoadWAV(audio_path("wind_sound.wav").c_str());
	slime_scream_sound = Mix_LoadWAV(audio_path("slime_scream.wav").c_str());

	if (background_music == nullptr || salmon_dead_sound == nullptr || salmon_eat_sound == nullptr ||
		rain_sound == nullptr || wind_sound == nullptr || slime_scream_sound == nullptr)
	{
		fprintf(stderr, "Failed to load sounds\n %s\n %s\n %s\n %s\n %s\n %s\n make sure the data directory is present",
				audio_path("music.wav").c_str(),
				audio_path("death_sound.wav").c_str(),
				audio_path("eat_sound.wav").c_str(),
				audio_path("rain_sound.wav").c_str(),
				audio_path("wind_sound.wav").c_str(),
				audio_path("slime_scream.wav").c_str());
		return nullptr;
	}

	const int INTRO_LAYER_COUNT = 3;
	Mix_AllocateChannels(16);									  // default is only 8 lol
		Mix_ReserveChannels(INTRO_FIRST_CHANNEL + INTRO_LAYER_COUNT + 1); 
	Mix_Volume(CROW_CHANNEL, CROW_VOICE_VOLUME);

	// const std::string CROW_VOICE = "Birdy";
	const std::string CROW_VOICE = "Chicky";
	for (int i = 1; i <= 40; i++)
	{
		std::string num = std::to_string(i);
		crow_short_sounds.push_back(Mix_LoadWAV(audio_path("crow/Dialogue_" + CROW_VOICE + "_Short_" + num + ".wav").c_str()));
		if (i <= 10)
			crow_end_sounds.push_back(Mix_LoadWAV(audio_path("crow/Dialogue_" + CROW_VOICE + "_End_" + num + ".wav").c_str()));
	}

	for (Mix_Chunk *chunk : crow_short_sounds)
		if (chunk == nullptr)
			fprintf(stderr, "Failed to load a crow voice sound: %s\n", Mix_GetError());
	for (Mix_Chunk *chunk : crow_end_sounds)
		if (chunk == nullptr)
			fprintf(stderr, "Failed to load a crow voice sound: %s\n", Mix_GetError());
	for (int i = 1; i <= 3; i++)
		item_pickup_sounds.push_back(Mix_LoadWAV(audio_path("pop/pop_" + std::to_string(i) + ".wav").c_str()));
	for (Mix_Chunk *chunk : item_pickup_sounds)
		if (chunk == nullptr)
			fprintf(stderr, "Failed to load an item pickup sound: %s\n", Mix_GetError());
		else
			Mix_VolumeChunk(chunk, MIX_MAX_VOLUME * ITEM_PICKUP_VOLUME);

	for (int i = 1; i <= 5; i++)
		build_sounds.push_back(Mix_LoadWAV(audio_path("building/build_" + std::to_string(i) + ".wav").c_str()));
	for (Mix_Chunk *chunk : build_sounds)
		if (chunk == nullptr)
			fprintf(stderr, "Failed to load a build sound: %s\n", Mix_GetError());
		else
			Mix_VolumeChunk(chunk, MIX_MAX_VOLUME * BUILD_VOLUME);

	bomb_sound = Mix_LoadWAV(audio_path("bomb_explosion.wav").c_str());
	if (bomb_sound == nullptr)
		fprintf(stderr, "Failed to load bomb sound: %s\n", Mix_GetError());
	else
		Mix_VolumeChunk(bomb_sound, MIX_MAX_VOLUME * BOMB_VOLUME);

	for (int i = 1; i <= 9; i++)
		potion_splash_sounds.push_back(Mix_LoadWAV(audio_path("potion_splash/potion_splash_" + std::to_string(i) + ".wav").c_str()));
	for (Mix_Chunk *chunk : potion_splash_sounds)
		if (chunk == nullptr)
			fprintf(stderr, "Failed to load a potion splash sound: %s\n", Mix_GetError());
		else
			Mix_VolumeChunk(chunk, MIX_MAX_VOLUME * POTION_SPLASH_VOLUME);
	for (int i = 1; i <= 3; i++)
		throw_sounds.push_back(Mix_LoadWAV(audio_path("throw/throw_" + std::to_string(i) + ".wav").c_str()));
	for (Mix_Chunk *chunk : throw_sounds)
		if (chunk == nullptr)
			fprintf(stderr, "Failed to load a throw sound: %s\n", Mix_GetError());
		else
			Mix_VolumeChunk(chunk, MIX_MAX_VOLUME * THROW_VOLUME);
	for (int i = 1; i <= 6; i++)
		slime_chew_sounds.push_back(Mix_LoadWAV(audio_path("slime_chew/chew_" + std::to_string(i) + ".wav").c_str()));
	for (Mix_Chunk *chunk : slime_chew_sounds)
		if (chunk == nullptr)
			fprintf(stderr, "Failed to load a slime chew sound: %s\n", Mix_GetError());
		else
			Mix_VolumeChunk(chunk, MIX_MAX_VOLUME * SLIME_CHEW_VOLUME);

	crafting_success_sound = Mix_LoadWAV(audio_path("crafting_success.wav").c_str());
	if (crafting_success_sound == nullptr)
		fprintf(stderr, "Failed to load crafting success sound: %s\n", Mix_GetError());
	else
		Mix_VolumeChunk(crafting_success_sound, MIX_MAX_VOLUME * CRAFTING_SUCCESS_VOLUME);

	const char *FOG_BIOMES[4] = {"crystal", "underwater", "space", "fairy"};
	for (int i = 0; i < 4; i++)
		fog_in_sounds[i] = load_sound(std::string("fog/fog_in_") + FOG_BIOMES[i] + ".wav", FOG_IN_VOLUME);
	fog_clear_sound = load_sound("fog/fog_clear.wav", FOG_CLEAR_VOLUME);
	crow_fly_in_sound = load_sound("crow/crow_fly_in.wav", CROW_FLY_VOLUME);
	crow_fly_out_sound = load_sound("crow/crow_fly_out.wav", CROW_FLY_VOLUME);
	letter_fall_sound = load_sound("letter_fall.wav", LETTER_FALL_VOLUME);
	slime_shoo_sounds = load_sounds("slime_shoo/slime_shoo", 3, SHOO_VOLUME);
	drainer_shoo_sounds = load_sounds("drainer_shoo/drainer_shoo", 3, SHOO_VOLUME);
	heatwave_sound = load_sound("weather/heatwave_loop.wav", HEATWAVE_VOLUME);
	snow_sound = load_sound("weather/snow_loop.wav", SNOW_VOLUME);
	ring_select_sounds = load_sounds("ui/ring_select", 8, RING_SELECT_VOLUME);
	lock_denied_sound = load_sound("ui/lock_denied.wav", LOCK_DENIED_VOLUME);
	morning_chime_sound = load_sound("world/morning_chime.wav", CHIME_VOLUME);
	dusk_chime_sound = load_sound("world/dusk_chime.wav", CHIME_VOLUME);
	torch_light_sound = load_sound("world/torch_light.wav", TORCH_LIGHT_VOLUME);
	plant_seed_sound = load_sound("flower/plant_seed.wav", PLANT_SEED_VOLUME);
	rune_burst_sound = load_sound("tutorial/rune_burst.wav", RUNE_VOLUME);
	seed_toss_sound = load_sound("tutorial/seed_toss.wav", SEED_TOSS_VOLUME);
	step_low_sound = Mix_LoadWAV(audio_path("steps/step_low.wav").c_str());
	step_high_sound = Mix_LoadWAV(audio_path("steps/step_high.wav").c_str());
	if (step_low_sound == nullptr || step_high_sound == nullptr)
		fprintf(stderr, "Failed to load step sounds: %s\n", Mix_GetError());
	if (step_low_sound != nullptr)
		Mix_VolumeChunk(step_low_sound, MIX_MAX_VOLUME * STEP_VOLUME);
	if (step_high_sound != nullptr)
		Mix_VolumeChunk(step_high_sound, MIX_MAX_VOLUME * STEP_VOLUME);
	// UI click sound
	ui_click_sound = Mix_LoadWAV(audio_path("ui_click.wav").c_str());
	// ui_click_sound = Mix_LoadWAV(audio_path("ui_click_pop.wav").c_str());
	if (ui_click_sound == nullptr)
		fprintf(stderr, "Failed to load ui click sound: %s\n", Mix_GetError());
	else
		Mix_VolumeChunk(ui_click_sound, MIX_MAX_VOLUME * UI_CLICK_VOLUME);

	menu_open_sound = Mix_LoadWAV(audio_path("menu_open.wav").c_str());
	menu_close_sound = Mix_LoadWAV(audio_path("menu_close.wav").c_str());
	if (menu_open_sound == nullptr || menu_close_sound == nullptr)
		fprintf(stderr, "Failed to load menu popup sound: %s\n", Mix_GetError());
	if (menu_open_sound != nullptr)
		Mix_VolumeChunk(menu_open_sound, MIX_MAX_VOLUME * MENU_OPEN_CLOSE_VOLUME);
	if (menu_close_sound != nullptr)
		Mix_VolumeChunk(menu_close_sound, MIX_MAX_VOLUME * MENU_OPEN_CLOSE_VOLUME);

	// inventory open/close sounds
	inventory_open_sound = Mix_LoadWAV(audio_path("inventory_open.wav").c_str());
	inventory_close_sound = Mix_LoadWAV(audio_path("inventory_close.wav").c_str());
	if (inventory_open_sound == nullptr || inventory_close_sound == nullptr)
		fprintf(stderr, "Failed to load inventory sound: %s\n", Mix_GetError());
	if (inventory_open_sound != nullptr)
		Mix_VolumeChunk(inventory_open_sound, MIX_MAX_VOLUME * INVENTORY_OPEN_CLOSE_VOLUME);
	if (inventory_close_sound != nullptr)
		Mix_VolumeChunk(inventory_close_sound, MIX_MAX_VOLUME * INVENTORY_OPEN_CLOSE_VOLUME);

	crafting_fail_sound = Mix_LoadWAV(audio_path("crafting_fail.wav").c_str());
	if (crafting_fail_sound == nullptr)
		fprintf(stderr, "Failed to load crafting fail sound: %s\n", Mix_GetError());
	else
		Mix_VolumeChunk(crafting_fail_sound, MIX_MAX_VOLUME * CRAFTING_FAIL_VOLUME);

	for (int i = 1; i <= 4; i++)
		drainer_slurp_sounds.push_back(Mix_LoadWAV(audio_path("drainer_slurp/slurp_" + std::to_string(i) + ".wav").c_str()));
	for (Mix_Chunk *chunk : drainer_slurp_sounds)
		if (chunk == nullptr)
			fprintf(stderr, "Failed to load a drainer slurp sound: %s\n", Mix_GetError());
		else
			Mix_VolumeChunk(chunk, MIX_MAX_VOLUME * DRAINER_SLURP_VOLUME);

	Mix_VolumeChunk(slime_scream_sound, MIX_MAX_VOLUME * SLIME_SCREAM_VOLUME);

	crow_caw_sound = Mix_LoadWAV(audio_path("crow/caw.wav").c_str());
	if (crow_caw_sound == nullptr)
		fprintf(stderr, "Failed to load crow caw: %s\n", Mix_GetError());
	crow_steal_sound = Mix_LoadWAV(audio_path("crow/steal.wav").c_str());
	if (crow_steal_sound == nullptr)
		fprintf(stderr, "Failed to load crow steal sound: %s\n", Mix_GetError());
	shake_sound = Mix_LoadWAV(audio_path("shake.wav").c_str());
	if (shake_sound == nullptr)
		fprintf(stderr, "Failed to load shake sound: %s\n", Mix_GetError());
	rating_announcement_sound = Mix_LoadWAV(audio_path("rating_announcement.wav").c_str());
	if (rating_announcement_sound == nullptr)
		fprintf(stderr, "Failed to load rating announcement sound: %s\n", Mix_GetError());
	else
		Mix_VolumeChunk(rating_announcement_sound, MIX_MAX_VOLUME * RATING_ANNOUNCEMENT_VOLUME);
	for (int i = 1; i <= INTRO_LAYER_COUNT; i++)
	{
		Mix_Chunk *layer = Mix_LoadWAV(audio_path("music/intro_layer_" + std::to_string(i) + ".wav").c_str());
		if (layer == nullptr)
			fprintf(stderr, "Failed to load intro layer %d: %s\n", i, Mix_GetError());
		intro_layers.push_back(layer); // keep nullptrs so layer numbers still match channels
		intro_layer_volumes.push_back(0.f);
	}

	intro_lead_in = Mix_LoadWAV(audio_path("music/intro_lead_in.wav").c_str());
	if (intro_lead_in == nullptr)
		fprintf(stderr, "Failed to load intro lead-in: %s\n", Mix_GetError());

	return window;
}

void WorldSystem::init(RenderSystem *renderer_arg, PotionSystem *potion_arg, PhysicsSystem *physics_arg,
					   DayNightSystem *day_night_arg, AISystem *ai_arg, ScoreSystem *score_arg, ParticleSystem *particle_arg)
{
	this->renderer = renderer_arg;
	cutscene.init(renderer_arg);
	tutorial.init(renderer_arg, this);
	tutorial.rune_strip_sound = load_sound("tutorial/rune_strip.wav", RUNE_VOLUME);
	tutorial.sky_potion_sound = load_sound("tutorial/sky_potion_fall.wav", SKY_POTION_VOLUME);
	this->potion_system = potion_arg;
	potion_system->bomb_sound = bomb_sound;
	potion_system->potion_splash_sounds = potion_splash_sounds;
	tutorial.splash_sounds = potion_splash_sounds;
	this->physics_system = physics_arg;
	this->day_night_system = day_night_arg;
	this->ai_system = ai_arg;
	ai_system->slime_slide_sounds = load_sounds("slime_slide/slime_slide", 3, SLIME_SLIDE_VOLUME);
	ai_system->mushroom_rock_sounds = load_sounds("mushroom/mushroom_rock", 2, MUSHROOM_ROCK_VOLUME);
	ai_system->mushroom_nom_sounds = load_sounds("mushroom/mushroom_nom", 2, MUSHROOM_NOM_VOLUME);
	ai_system->mushroom_snore_sound = load_sound("mushroom/mushroom_snore.wav", MUSHROOM_SNORE_VOLUME);
	this->score_system = score_arg;
	this->particle_system = particle_arg;
	particle_system->thunder_sounds = load_sounds("weather/thunder", 3, THUNDER_VOLUME);

	// Playing background music indefinitely
	Mix_VolumeMusic((int)(MIX_MAX_VOLUME * MUSIC_VOLUME));
	Mix_PlayMusic(background_music, -1);
	fprintf(stderr, "Loaded music\n");

	// Create the world only after Start New Game or a successful load
	setMenuOpen(true);
	renderer->home_open = true;
}

// Update our game world
bool WorldSystem::step(float elapsed_ms_since_last_update)
{
	static float log_timer_ms = 0.f;
static float worst_frame_ms = 0.f;
static int frames = 0;
log_timer_ms += elapsed_ms_since_last_update;
worst_frame_ms = std::max(worst_frame_ms, elapsed_ms_since_last_update);
frames++;
if (log_timer_ms > 5000.f)
{
	printf("[mem] entities=%zu renderRequests=%zu rain=%zu snow=%zu | avg %.1f ms, worst %.1f ms\n",
		   registry.motions.entities.size(), registry.renderRequests.entities.size(),
		   registry.rainDrops.size(), registry.snowflakes.size(),
		   log_timer_ms / frames, worst_frame_ms);
	log_timer_ms = 0.f;
	worst_frame_ms = 0.f;
	frames = 0;
}
if (elapsed_ms_since_last_update > 50.f)
	printf("[hitch] %.1f ms\n", elapsed_ms_since_last_update);
	
	const bool holding = !registry.rangeDots.entities.empty();
	const float GRID_FADE_MS = 150.f;
	const float target = holding ? 1.f : 0.f;
	const float max_change = elapsed_ms_since_last_update / GRID_FADE_MS;
	renderer->grid_alpha += glm::clamp(target - renderer->grid_alpha, -max_change, max_change);

	if (renderer->evaluation_letter_open)
		return true;

	cutscene.step(elapsed_ms_since_last_update);
	const float BAR_SLIDE_MS = 400.f;
	const float bar_target = cutscene.input_locked() ? 1.f : 0.f;
	const float max_move = elapsed_ms_since_last_update / BAR_SLIDE_MS;
	renderer->letterbox += glm::clamp(bar_target - renderer->letterbox, -max_move, max_move);

	if (!renderer->evaluation_letter_open)
	{
		if (is_crow_visit_paused())
		{
			if (active_visit_letter)
				bezier_system.update_bezier_animations(elapsed_ms_since_last_update, active_visit_letter);
		}
		else
		{
			bezier_system.update_bezier_animations(elapsed_ms_since_last_update);
		}
		update_letter_delivery_state();
	}

	const vec2 SEED_OFFSETS[4] = {{-20.f, 0.f}, {20.f, 0.f}, {-6.f, 10.f}, {6.f, 10.f}};
	if (active_visit_crow && registry.motions.has(*active_visit_crow))
	{
		const Motion &crow_motion = registry.motions.get(*active_visit_crow);
		const vec2 feet = crow_motion.position + vec2(0.f, abs(crow_motion.scale.y) / 2.f); // bottom edge of the crow sprite
		for (size_t i = 0; i < stolen_seeds.size(); i++)
		{
			registry.motions.get(stolen_seeds[i]).position = feet + SEED_OFFSETS[i];
			registry.heights.get(stolen_seeds[i]).h = registry.heights.get(*active_visit_crow).h;
		}
	}
	play_crow_voice(elapsed_ms_since_last_update, active_visit_crow ? cutscene.current_text() : "");
	update_weather_sound();
	if (!is_crow_visit_paused())
		play_slime_eating_sound(elapsed_ms_since_last_update);
	renderer->setCrowDialogueText(cutscene.current_text());
	update_music_duck(elapsed_ms_since_last_update);
	update_intro_music(elapsed_ms_since_last_update);

	// Cutscene.step might open the letter
	if (renderer->evaluation_letter_open)
		return true;

	tutorial.update_drips(elapsed_ms_since_last_update);
	update_biome_creators(elapsed_ms_since_last_update);
	for (int i = 0; i < (int)Biome::COUNT; i++)
	{
		biome_lock_error_ms[i] = std::max(0.f, biome_lock_error_ms[i] - elapsed_ms_since_last_update);

		renderer->biome_fog[i] = biome_fog_fade[i]; //the cutscene tweens already ease it

		//closed padlock on locked biomes in the game, nothing otherwise. cutscenes override it
		float lock = (world_mode == WorldMode::GAME && !biome_unlocked[i]) ? 0.f : -1.f;
		if (biome_lock_closing[i] >= 0.f)
			lock = biome_lock_closing[i];
		renderer->biome_lock_anim[i] = lock;
		renderer->biome_lock_error_ms[i] = biome_lock_error_ms[i];
	}

	if (renderer->inventory_open)
		refresh_inventory_view(); // materials still flying to the player land while it's open

	renderer->setCrowDialogueText(cutscene.current_text());

	// Queue mail
	queue_weekly_crow_visit_if_due();
	dispatch_crow_visits(elapsed_ms_since_last_update); // Combine weather information queue to this function
	renderer->show_tutorial_skip = world_mode == WorldMode::TUTORIAL && tutorial.is_active() && renderer->fade_alpha <= 0.f;
	update_guide();
	
	if (is_crow_visit_paused())
	{
		// Match input-lock behavior without advancing movement or gameplay timers.
		if (registry.motions.has(player))
			registry.motions.get(player).velocity = vec2(0.f);
		is_skidding = false;
		if (registry.animations.has(player))
		{
			Animation &anim = registry.animations.get(player);
			anim.play = false;
			anim.row = 1;
			anim.frame_index = 0;
			anim.timer_ms = 0.f;
		}
		clear_ring_hud();                 
		renderer->prompts_visible = false; 
		return true;
	}

	// // first weathers: crow explains (waits until nothing else is open)
	// if (world_mode == WorldMode::GAME && !cutscene.is_playing() && !crafting_open)
	// {
	// 	if (!has_flag(ProgressFlag::RAIN_TUTORIAL) && particle_system->is_raining())
	// 	{
	// 		set_flag(ProgressFlag::RAIN_TUTORIAL);
	// 		play_crow_visit(crow_lines(ProgressFlag::RAIN_TUTORIAL));

	// 	}else if (!has_flag(ProgressFlag::WIND_TUTORIAL) && particle_system->is_windy())
	// 	{
	// 		set_flag(ProgressFlag::WIND_TUTORIAL);
	// 		play_crow_visit(crow_lines(ProgressFlag::WIND_TUTORIAL));

	// 	}else if (!has_flag(ProgressFlag::WEATHER_3_TUTORIAL) && particle_system->is_sunny())
	// 	{
	// 		set_flag(ProgressFlag::WEATHER_3_TUTORIAL);
	// 		play_crow_visit(crow_lines(ProgressFlag::WEATHER_3_TUTORIAL));
	// 	}

	// }

	const glm::vec2 &world_mouse_pos = renderer->screenToWorld(mouse_pos);
	snap_to_soil_tile(world_mouse_pos);

	// if (world_mode == WorldMode::GAME && !results_open && !session_over && !cutscene.input_locked())
	// {
	// 	time_left_ms -= elapsed_ms_since_last_update;
	// 	if (time_left_ms <= 0.f)
	// 	{
	// 		time_left_ms = 0.f;
	// 		open_results();
	// 	}
	// }

	update_game_hud();

	// set velocity from keys currently held down
	if (registry.motions.has(player))
	{
		const float PLAYER_SPEED = 200.f;
		vec2 dir = {0.f, 0.f};
		if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
			dir.y -= 1.f;
		if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
			dir.y += 1.f;
		if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
			dir.x -= 1.f;
		if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
			dir.x += 1.f;

		vec2 move = (dir != vec2(0.f)) ? glm::normalize(dir) : dir;

		Motion &player_motion = registry.motions.get(player);
		is_skidding = false;

		if (crafting_open || cutscene.input_locked())
		{
			// can't move if crafting table is open
			player_motion.velocity = vec2(0.f);
		}
		else if (move != vec2(0.f))
		{
			// wind: faster walking with it, slower against it, no change walking across it
			const float wind_factor = 1.f + WIND_WALK_EFFECT * glm::dot(move, particle_system->get_wind_direction());
			player_motion.velocity = move * PLAYER_SPEED * wind_factor;
		}
		else if (particle_system->is_raining() && player_motion.velocity != vec2(0.f))
		{
			// wet ground: slow down evenly so a full-speed stop slides RAIN_SKID_DISTANCE_TILES
			const float skid_distance = RAIN_SKID_DISTANCE_TILES * ground_tile_size;
			const float skid_decel = (PLAYER_SPEED * PLAYER_SPEED) / (2.f * skid_distance); // px/s^2
			const float speed = glm::length(player_motion.velocity);
			const float new_speed = std::max(0.f, speed - skid_decel * elapsed_ms_since_last_update / 1000.f);

			player_motion.velocity = (new_speed > 0.f) ? player_motion.velocity / speed * new_speed : vec2(0.f);
			is_skidding = new_speed > 0.f;
		}
		else
		{
			player_motion.velocity = vec2(0.f);
		}

		// face walk directoin
		static const int DIR_TO_FACING[9] = {
			7, 0, 1,  // NW, N, NE
			6, -1, 2, // W, (none), E
			5, 4, 3	  // SW, S, SE
		};
		if (!is_aiming && !cutscene.input_locked())
		{
			int f = DIR_TO_FACING[((int)dir.y + 1) * 3 + ((int)dir.x + 1)];
			if (f >= 0)
				registry.players.get(player).facing = f;
		}
	}

	for (Entity e : registry.animations.entities)
	{
		if (registry.players.has(e))
			continue;

		Motion &motion = registry.motions.get(e);
		Animation &anim = registry.animations.get(e);

		vec2 dir = motion.velocity;

		if (dir != vec2(0.f, 0.f))
		{
			float ax = abs(dir.x);
			float ay = abs(dir.y);
			bool horizontal = (anim.direction == 1 || anim.direction == 3);
			const float SWITCH = 1.25f; // only letting other axis switch direction if more than 25% dominant from current
			if (horizontal ? (ay > ax * SWITCH) : (ax > ay * SWITCH))
				horizontal = !horizontal;
			anim.direction = horizontal ? (dir.x > 0.f ? 1 : 3) : (dir.y > 0.f ? 2 : 0);
		}
	}

	// Remove debug info from the last step
	while (registry.debugComponents.entities.size() > 0)
		registry.remove_all_components_of(registry.debugComponents.entities.back());

	draw_bezier_preview();

	// Draw collider outlines while T is held
	if (debugging.in_debug_mode)
	{
		const vec2 debug_cam = renderer->getCameraPosition();
		const vec2 debug_half_screen = vec2(window_width_px, window_height_px) / 2.f + vec2(200.f);
		// Mesh colliders: draw only outline edges (edges used by a single triangle), not the inner fan spokes
		for (Entity e : registry.collisionMeshes.entities)
		{
			const Motion &m = registry.motions.get(e);

			vec2 distance = abs(m.position - debug_cam); // same culling as draw
			vec2 half_size = abs(m.scale) / 2.f;
			if (distance.x > debug_half_screen.x + half_size.x || distance.y > debug_half_screen.y + half_size.y)
				continue;

			const CollisionMesh &cm = registry.collisionMeshes.get(e);
			std::map<std::pair<uint16_t, uint16_t>, int> edge_count;
			for (size_t i = 0; i + 2 < cm.indices.size(); i += 3)
				for (int k = 0; k < 3; k++)
				{
					uint16_t a = cm.indices[i + k], b = cm.indices[i + (k + 1) % 3];
					edge_count[{std::min(a, b), std::max(a, b)}]++;
				}
			for (auto &[edge, count] : edge_count)
			{
				if (count != 1)
					continue;
				glm::vec2 p0 = m.position + cm.vertices[edge.first] * m.scale;
				glm::vec2 p1 = m.position + cm.vertices[edge.second] * m.scale;
				glm::vec2 d = p1 - p0;
				Entity line = createLine((p0 + p1) / 2.f, {glm::length(d), 3.f});
				registry.motions.get(line).angle = atan2(d.y, d.x);
			}
		}

		for (Entity e : registry.colliders.entities)
		{
			if (registry.collisionMeshes.has(e))
				continue; // drawn as a mesh outline above
			const Motion &m = registry.motions.get(e);
			const Collider &c = registry.colliders.get(e);
			glm::vec2 ctr = m.position + c.offset;

			vec2 distance = abs(ctr - debug_cam); // culling
			vec2 half_size = c.size / 2.f;
			if (distance.x > debug_half_screen.x + half_size.x || distance.y > debug_half_screen.y + half_size.y)
				continue;

			float t = 3.f;													  // line thickness
			createLine(ctr + glm::vec2(0.f, -c.size.y / 2.f), {c.size.x, t}); // top
			createLine(ctr + glm::vec2(0.f, c.size.y / 2.f), {c.size.x, t});  // bottom
			createLine(ctr + glm::vec2(-c.size.x / 2.f, 0.f), {t, c.size.y}); // left
			createLine(ctr + glm::vec2(c.size.x / 2.f, 0.f), {t, c.size.y});  // right
		}
	}

	// Removing out of screen entities
	auto &motions_registry = registry.motions;

	// Remove entities that leave the screen on the left side
	// Iterate backwards to be able to remove without unterfering with the next object to visit
	// (the containers exchange the last element with the current)
	for (int i = (int)motions_registry.components.size() - 1; i >= 0; --i)
	{
		Motion &motion = motions_registry.components[i];
		if (motion.position.x + abs(motion.scale.x) < 0.f)
		{
			Entity e = motions_registry.entities[i];
			// don't remove the player or the crafting menu ui
			if (!registry.players.has(e) && !registry.craftingMenus.has(e))
				registry.remove_all_components_of(e);
		}
	}

	// Processing the Player state
	assert(registry.screenStates.components.size() <= 1);
	ScreenState &screen = registry.screenStates.components[0];

	float min_counter_ms = 3000.f;
	for (Entity entity : registry.deathTimers.entities)
	{
		// progress timer
		DeathTimer &counter = registry.deathTimers.get(entity);
		counter.counter_ms -= elapsed_ms_since_last_update;
		if (counter.counter_ms < min_counter_ms)
		{
			min_counter_ms = counter.counter_ms;
		}

		// restart the game once the death timer expired
		if (counter.counter_ms < 0)
		{
			registry.deathTimers.remove(entity);
			screen.darken_screen_factor = 0;
			restart_game();
			return true;
		}
	}

	// int flower_before = registry.flowers.entities.size();

	return true;
}

void WorldSystem::post_physics_step(float elapsed_ms_since_last_update)
{
	// keep the player inside the fog circle
	if (renderer->fog_wall_locked && registry.motions.has(player))
	{
		Motion &pm = registry.motions.get(player);
		const float wall_radius = renderer->fog_radius - 0.1f * ground_tile_size;
		const vec2 from_centre = pm.position - renderer->fog_centre;
		const float dist = glm::length(from_centre);
		if (dist > wall_radius)
			pm.position = renderer->fog_centre + from_centre / dist * wall_radius;
	}

	// locked biomes act like walls; slide along them instead of stopping dead.
	// Checks a body-sized box, not just the middle of the feet: the locked-biome fog is drawn over the
	// player, so if the head or a shoulder could go past the edge it looked like walking behind the biome
	if (world_mode == WorldMode::GAME && registry.motions.has(player))
	{
		Motion &pm = registry.motions.get(player);
		const vec2 size = glm::abs(pm.scale);
		const float half_width = size.x * 0.3f; // the sprite has empty space at the sides
		const float feet_y = size.y * 0.5f;
		const float head_y = -size.y * 0.35f;
		auto blocked = [&](vec2 p)
		{
			return is_biome_locked_at(p + vec2(0.f, feet_y)) ||
				   is_biome_locked_at(p + vec2(-half_width, feet_y)) ||
				   is_biome_locked_at(p + vec2(half_width, feet_y)) ||
				   is_biome_locked_at(p + vec2(-half_width, head_y)) ||
				   is_biome_locked_at(p + vec2(half_width, head_y));
		};
		if (blocked(pm.position))
		{
			const vec2 slide_x = {pm.position.x, last_player_pos.y};
			const vec2 slide_y = {last_player_pos.x, pm.position.y};
			if (!blocked(slide_x))
				pm.position = slide_x;
			else if (!blocked(slide_y))
				pm.position = slide_y;
			else if (!blocked(last_player_pos))
				pm.position = last_player_pos;
		}
		last_player_pos = pm.position;
	}

	if (tutorial.altar && registry.motions.has(player)) // same but reverse for altar
	{
		Motion &pm = registry.motions.get(player);
		const vec2 feet_offset = vec2(0.f, std::abs(pm.scale.y) / 2.f);
		const vec2 from_altar = (pm.position + feet_offset) - tutorial.altar_pos;
		const float dist = glm::length(from_altar) - 0.2f * ground_tile_size;
		if (dist < tutorial.ALTAR_RADIUS && dist > 0.001f)
			pm.position = tutorial.altar_pos + from_altar / dist * tutorial.ALTAR_RADIUS - feet_offset;
	}

	/* M1: Held object follows player */
	update_Holding_Object_Position();
	update_occlusion_fade(elapsed_ms_since_last_update);
	update_torches();
	collectSeed(elapsed_ms_since_last_update);
	collectMaterial(elapsed_ms_since_last_update);
	renderer->material_counts = material_counts;
	for (int i = 0; i < 4; ++i)
		renderer->crafting_seed_counts[i] = ring.slots[i].count;

	update_day_night(elapsed_ms_since_last_update);

	Entity target;
	bool has_target = find_click_target(target);

	for (size_t i = 0; i < registry.pulses.size(); i++)
	{
		const Entity e = registry.pulses.entities[i];
		Pulse &p = registry.pulses.components[i]; //no hash
		Motion &m = registry.motions.get(e);

		if (has_target && e == target)
			p.active = true;

		if (p.active)
		{
			p.counter_ms += elapsed_ms_since_last_update;
			if (p.counter_ms >= p.duration_ms)
			{
				p.counter_ms = 0;
			}
			float t = pulse_wave(p.counter_ms, p.duration_ms);
			m.scale = p.default_scale * mix(1.f, 1.f + p.intensity, t);
		}
		else
		{
			p.counter_ms = 0.f;
			m.scale = p.default_scale;
		}
		p.active = false;
	}

	/* Put Down Previews Update */
	bool show_preview = is_holding_object && is_in_garden &&
						(registry.objects.has(held_object) ||
						 (registry.seeds.has(held_object) && holding_usable(true)));
	// If mouse is on the feedable creature, disable planting preview
	if (show_preview && registry.seeds.has(held_object))
	{
		Entity feed_target;

		if (findFeedTarget(feed_target))
		{
			show_preview = false;
		}
	}

	// Range preview: ring around the player showinig how far they can reach
	{
		const Motion &player_motion = registry.motions.get(player);
		vec2 range_origin = player_motion.position;
		// same feet pos as calcualting seed placement
		vec2 player_feet_pos = player_motion.position + vec2(0.f, glm::abs(player_motion.scale.y) / 2.f);

		int range_tiles = -1;

		if (show_preview)
		{
			range_tiles = registry.seeds.has(held_object) ? MAX_SEED_PLACEMENT_RANGE_TILES : MAX_OBSTACLE_PLACEMENT_RANGE_TILES;
			range_origin = player_feet_pos;
		}
		else if (is_in_garden && is_holding_object && registry.potions.has(held_object))
		{
			range_tiles = MAX_THROW_RANGE_TILES;
			range_origin = player_feet_pos;
		}
		else if (is_in_garden && getSelectedDecorationType().has_value() && ring.slots[ring.held].count > 0)
		{
			range_tiles = MAX_OBSTACLE_PLACEMENT_RANGE_TILES;
			range_origin = player_feet_pos;
		}

		draw_range_ring(range_tiles, range_origin);
	}

	if (ring.open)
	{
		vec2 player_pos = registry.motions.get(player).position + RING_OFFSET;
		ring.hovered = get_ring_sector(last_mouse_pos);

		for (Entity dot : registry.ringDots.entities)
			registry.motions.get(dot).position = player_pos + registry.ringDots.get(dot).offset;

		for (Entity e : registry.radialSlots.entities)
		{
			RadialSlot &slot = registry.radialSlots.get(e);
			Motion &m = registry.motions.get(e);
			m.position = player_pos + slot.offset;
			m.scale = (slot.index == ring.hovered) ? RING_ICON_SIZE * 1.35f : RING_ICON_SIZE;
			Pulse &p = registry.pulses.get(e);
			bool is_hovered = (slot.index == ring.hovered);
			p.default_scale = is_hovered ? RING_ICON_SIZE * 1.2f : RING_ICON_SIZE;
			p.active = is_hovered;
		}
	}

	unequip_if_empty();
	update_ring_hud_dim(elapsed_ms_since_last_update);
	sync_ring_hud();

	if (show_preview)
	{
		bool can_place = false;
		vec2 position = mouse_aiming_pos;

		if (registry.objects.has(held_object))
		{
			calculatePlacementPosition(position, MAX_OBSTACLE_PLACEMENT_RANGE_TILES);
			can_place = canPlaceObstacle(
				position,
				registry.colliders.get(held_object).size,
				held_object);
		}

		if (registry.seeds.has(held_object))
		{
			calculatePlacementPosition(position, MAX_SEED_PLACEMENT_RANGE_TILES);
			can_place = canPlantAt(position);
		}
		// Create if there's no preview
		if (!placement_preview.has_value())
		{
			placement_preview = createPreviewEntity(held_object, position);
		}

		Entity preview = placement_preview.value();

		// If preview entity already exist, update the values only
		registry.motions.get(preview).position = position;
		registry.previewPlacement.get(preview).can_place = can_place;

		if (registry.animations.has(preview))
			registry.animations.remove(preview);

		// Update the seed texture when held seed changed
		const auto seed_texture = registry.renderRequests.get(held_object).used_texture;
		registry.renderRequests.get(preview).used_texture = getSproutTexture(seed_texture);
	}
	else if (placement_preview.has_value())
	{
		registry.remove_all_components_of(placement_preview.value());
		placement_preview.reset();
	}

	const std::optional<DecorationType> selected_decoration = getSelectedDecorationType();
	int decoration_count = 0;
	if (selected_decoration && ring.held >= 0 &&
		static_cast<std::size_t>(ring.held) < ring.slots.size())
	{
		decoration_count = ring.slots[ring.held].count;
	}

	const Motion &player_motion = registry.motions.get(player);
	vec2 player_feet = player_motion.position;
	player_feet.y += glm::abs(player_motion.scale.y) / 2.f;
	const vec2 line_target = decoration_system.isLinePlacementDragging()
								 ? renderer->screenToWorld(mouse_pos)
								 : mouse_aiming_pos;
	const vec2 clamped_line_target = clampTargetToTileRange(
		player_feet, line_target, MAX_OBSTACLE_PLACEMENT_RANGE_TILES);
	renderer->grid_centre = clamped_line_target;
	renderer->grid_radius = 3.f * ground_tile_size;
	vec2 torch_target = renderer->screenToWorld(mouse_pos);
	calculatePlacementPosition(torch_target, MAX_OBSTACLE_PLACEMENT_RANGE_TILES);
	decoration_system.updatePlacementPreview(
		renderer, selected_decoration, decoration_count,
		ring.open, is_in_garden, has_valid_throwing_target,
		player_motion.position, player_motion.scale, line_target,
		clamped_line_target, torch_target, held_torch,
		[this, selected_decoration](vec2 position, vec2 size)
		{
			return canPlaceObstacle(position, size, std::nullopt, 0, selected_decoration);
		});

	/* Pick Up Previews Update */
	registry.previewPickup.clear();

	if (!is_holding_object && !held_torch.has_value() && is_in_garden)
	{
		Entity target;

		if (findPickupTarget(target))
		{
			const bool is_pair_target =
				selected_decoration && registry.placedDecorations.has(target) &&
				is_picnic_decoration_pair(
					*selected_decoration, registry.placedDecorations.get(target).type);
			if (!is_pair_target)
			{
				auto &preview = registry.previewPickup.emplace(target);
				preview.can_pick_up = physics_system->isWithinInteractionRange(player, target);
			}
		}
	}

	/* Feed Preview Update */
	registry.previewFeed.clear();

	if (is_holding_object && registry.seeds.has(held_object))
	{
		Entity target;

		if (findFeedTarget(target))
		{
			FeedPreview &preview = registry.previewFeed.emplace(target);

			preview.can_feed =
				holding_usable(true) &&
				physics_system->isWithinInteractionRange(player, target);
		}
	}

	/* Aim Automatically while a usable potion is selected */
	Potion &potion = registry.potions.get(throwing_potion);

	if (!is_holding_object && !ring.open &&
		ring.held != NO_ITEM_EQUIPPED && is_potion_item(ring.slots[ring.held].type) &&
		holding_usable(false) && !potion.is_flying)
	{
		holdObject(throwing_potion);
	}

	is_aiming = holding_usable(false) && !ring.open && is_holding_object && registry.potions.has(held_object);
	potion.is_visible = potion.is_flying || (is_holding_object && registry.potions.has(held_object));

	if (is_aiming && !potion.is_flying)
	{
		const InventorySlot &slot = ring.slots[ring.held];
		ItemDef def = get_item_def(slot.type);

		registry.renderRequests.get(throwing_potion).used_texture = def.texture;

		if (registry.colors.has(throwing_potion))
			registry.colors.get(throwing_potion) = def.tint;
		else
			registry.colors.insert(throwing_potion, def.tint);

		registry.potions.get(throwing_potion).target_element = get_potion_element(slot.type);
		registry.potions.get(throwing_potion).destroys_obstacles = slot.type == ItemType::POTION_5;
		registry.potions.get(throwing_potion).destroys_flowers = slot.type == ItemType::POTION_6;
	}

	// Remove Previous Preview Entities when player is not aiming
	registry.previewThrowing.clear();
	registry.breakablePreviews.clear();

	for (Entity e : registry.previewDots.entities)
	{
		registry.motions.get(e).scale = vec2(0.f);
	}

	if (is_aiming)
	{
		int facing = get_facing_direction(last_mouse_pos);
		if (facing >= 0)
			registry.players.get(player).facing = facing;

		resolve_throw_target();

		// KNX : Potion Throwing Preview Drawing
		if (has_valid_throwing_target)
		{
			vec2 &target_pos = registry.motions.get(throwing_target_soil).position;
			vec2 &start_pos = registry.motions.get(player).position;
			vec2 initial_velocity = (target_pos - start_pos) / PotionSystem::FLIGHT_DURATION_SECONDS;
			vec2 wind_offset;
			const Entity landing_soil = wind_landing(wind_offset);
			for (Entity e : registry.previewDots.entities)
			{
				ThrowingDotPreview &preview_dot = registry.previewDots.get(e);
				Motion &motion = registry.motions.get(e);
				motion.scale = vec2(5.f, 5.f);
				float sample_time = preview_dot.time_fraction * PotionSystem::FLIGHT_DURATION_SECONDS;
				PotionSystem::TrajectoryPoint point = potion_system->calculate_trajectory_point(start_pos, initial_velocity, sample_time);
				const vec2 push = wind_offset * preview_dot.time_fraction * preview_dot.time_fraction;
				motion.position = point.position + push - vec2(0.f, point.height);
				preview_dot.ground_y = point.position.y + push.y;
			}

			Potion &potion = registry.potions.get(held_object);
			if (potion.destroys_flowers)
			{
				for (Entity flower : PotionSystem::find_flowers_on_tile(registry.grassTiles.get(landing_soil)))
					registry.breakablePreviews.emplace(flower);
			}
			else if (potion.destroys_obstacles)
			{
				std::vector<Entity> targets = PotionSystem::find_target_soils(registry.grassTiles.get(landing_soil));
				for (Entity obstacle : PotionSystem::find_breakable_targets(targets))
					registry.breakablePreviews.emplace(obstacle);
			}
			else
			{
				std::vector<Entity> targets = PotionSystem::find_target_soils(registry.grassTiles.get(landing_soil));
				for (Entity e : targets)
				{
					ThrowingElementPreview &preview = registry.previewThrowing.emplace(e);
					preview.element = potion.target_element;
				}
			}
		}
	}

	Animation &anim = registry.animations.get(player);

	// skidding on wet ground uses the idle pose, not the walk cycle
	bool moving = registry.motions.get(player).velocity != vec2(0, 0) && !is_skidding;

	if (moving)
	{
		anim.play = true;

		// footstep when the walk cycle reaches a foot-down frame (row 1)
		const AnimationSegment &seg = anim.segments[anim.current_segment];
		const int frame_row = seg.frames[anim.frame_index];
		if (anim.frame_index != last_walk_frame && frame_row == 1)
			play_step_sound(anim.frame_index == 0); // 1st foot low, 2nd foot high
		last_walk_frame = anim.frame_index;
	}
	else
	{
		anim.play = false;
		anim.row = is_aiming ? 2 : 1;		  // row of idle pose
		anim.frame_index = 0; // reset animation index
		anim.timer_ms = 0.f;
		last_walk_frame = -1; // so the next walk starts with a step
	}
}

void WorldSystem::skip_tutorial()
{
	tutorial.skip();
	world_mode = WorldMode::GAME;
	set_flag(ProgressFlag::TUTORIAL_DONE);
	cutscene.stop();
	restart_game();
	spawn_starting_enemies();
	first_visit = true;
	robbed = false;
}

// Reset the world state to its initial state
void WorldSystem::restart_game()
{
	test_letter.reset();
	stop_cutscene();
	renderer->dream_ground = 0.f;
	close_crafting();
	renderer->save_dialog = SaveDialogState::None;
	renderer->save_dialog_hovered = -1;
	save_dialog_pressed = -1;
	save_dialog_from_home = false;
	setMenuOpen(false);
	first_visible_recipe = 0;
	crafting_scrollbar_dragging = false;
	crafting_scrollbar_drag_offset = 0.f;
	decoration_system.clearPlacementPreview();

	// fresh regular worls
	const GameSaveData initial = make_initial_game_state();
	std::string setup_error;
	bool game_restart_success = restore_game_state(WorldSetupMode::NEW_GAME, initial, setup_error);

	if (game_restart_success)
	{
		std::cout << "[INFO] Initial Game World Setup Success" << std::endl;
	}
	else
	{
		std::cerr << "[ERROR] Initial Game World Setup Error : " << setup_error << std::endl;
	}
}

// colour the placeholder biome creature sprite to match its biome
static vec3 biome_creator_tint(int biome)
{
	const vec3 tints[] = {{0.65f, 0.65f, 1.f}, {0.9f, 0.8f, 1.f}, {0.55f, 0.85f, 1.f}, {1.f, 0.65f, 0.9f}};
	return (biome >= 1 && biome <= 4) ? tints[biome - 1] : vec3(1.f);
}

void WorldSystem::setup_game_world(WorldSetupMode mode, const GameSaveData &data)
{
	run_id = data.run_id;
	first_visit = false;

	// saved seed rebuilds the same biomes; new games and older saves get a fresh one (kept in int range for the save file)
	const int biome_seed = data.biomes.seed > 0 ? data.biomes.seed : 1 + (int)(std::random_device{}() % 2147483646u);
	generate_biome_map((uint32_t)biome_seed);
	renderer->upload_biome_map();
	spawn_biome_decor();

	// Replace all tutorial progress so loading or restarting cannot inherit the old game's hints
	flags.fill(false);
	set_flag(ProgressFlag::TUTORIAL_DONE); // Saves restore the main game only
	if (data.tutorial_progress.rain_tutorial)
		set_flag(ProgressFlag::RAIN_TUTORIAL);
	if (data.tutorial_progress.wind_tutorial)
		set_flag(ProgressFlag::WIND_TUTORIAL);
	if (data.tutorial_progress.snow_tutorial)
		set_flag(ProgressFlag::SNOW_TUTORIAL);
	if (data.tutorial_progress.heatwave_tutorial)
		set_flag(ProgressFlag::HEATWAVE_TUTORIAL);
	if (data.tutorial_progress.lightning_tutorial)
		set_flag(ProgressFlag::LIGHTNING_TUTORIAL);
	if (data.tutorial_progress.eater_tutorial)
		set_flag(ProgressFlag::EATER_TUTORIAL);
	if (data.tutorial_progress.drainer_tutorial)
		set_flag(ProgressFlag::DRAINER_TUTORIAL);
	if (data.tutorial_progress.creator_tutorial)
		set_flag(ProgressFlag::CREATOR_TUTORIAL);
	if (data.tutorial_progress.night_tutorial)
		set_flag(ProgressFlag::NIGHT_TUTORIAL);

	// Remaining session time
	// time_left_ms = data.time_left_ms;
	// update_timer_text();
	update_game_hud();

	// Day and Night
	days_passed = data.day_night.days_passed;
	day_night_system->is_night = data.day_night.is_night;
	day_night_system->timer_ms = data.day_night.timer_ms;

	// Crow state
	const CrowSaveData &crow = data.crow;

	next_weekly_crow_day = crow.next_weekly_crow_day;
	pending_weekly_crow_day = crow.pending_weekly_crow_day;
	weekly_crow_retry_day = crow.weekly_crow_retry_day;
	last_completed_weekly_crow_day = crow.last_completed_weekly_crow_day;
	crow_intro_completed = crow.crow_intro_completed;

	crow_evaluation_result = data.crow.issued_result;

	// Active visits are restored as pending work.
	active_weekly_crow_day.reset();
	active_crow_intro = false;
	crow_intro_mail_pending = !crow_intro_completed;

	renderer->day_time = day_night_system->timer_ms / DAY_NIGHT_SWITCH_MS;
	renderer->is_night = day_night_system->is_night;

	// Restore weather so future harvests use the same bonus as before saving.
	WeatherType loaded_weather = WeatherType::SUNNY;
	ParticleSystem::weather_from_name(data.weather, loaded_weather);
	particle_system->set_weather(loaded_weather);

	// Grass Garden
	createGarden();

	/* Put each soil tile into the lookup map */
	grass_tile_lookup.clear();
	grass_tile_lookup.reserve(registry.grassTiles.components.size());

	for (int i = static_cast<int>(registry.grassTiles.components.size()) - 1; i >= 0; --i)
	{
		const GrassTile &tile = registry.grassTiles.components[i];
		const int key = tile.row * garden_columns + tile.column;

		grass_tile_lookup.emplace(key, registry.grassTiles.entities[i]);
	}

	// Restore garden tile elements
	for (const GrassTileSaveData &saved_tile : data.grass_tiles)
	{
		const int key = saved_tile.row * garden_columns + saved_tile.col;

		const Entity tile_entity = grass_tile_lookup.at(key);
		registry.grassTiles.get(tile_entity).element = saved_tile.element;
		registry.grassTiles.get(tile_entity).charge = saved_tile.charge;
	}

	// Player
	player = createPlayer(renderer, data.player.position);
	registry.players.get(player).facing = data.player.facing;

	// Inventory
	ring = RingState();
	ring.slots.clear();
	biome_unlocked = {true, false, false, false, false}; // regular grass open, biomes locked
	for (int biome : data.biomes.unlocked)
		biome_unlocked[biome] = true;
	for (int i = 0; i < (int)Biome::COUNT; i++)
	{
		biome_fog_fade[i] = biome_unlocked[i] ? 0.f : 1.f;
		biome_lock_open_ms[i] = biome_unlocked[i] ? BIOME_LOCK_OPEN_MS : 0.f;
		biome_lock_error_ms[i] = 0.f;
	}

	// Owned materials
	material_counts = data.material_counts;
	renderer->material_counts = material_counts;

	for (const InventorySlotSaveData &slot : data.inventory.slots)
	{
		ring.slots.push_back({slot.type, slot.count});
	}

	if (data.inventory.loadout.size() == RING_ITEM_SLOTS)
		std::copy(data.inventory.loadout.begin(), data.inventory.loadout.end(), ring.loadout.begin());

	ring.held = NO_ITEM_EQUIPPED;

	createCraftingTable(renderer, (vec2(garden_columns / 2, garden_rows / 2) + 0.5f) * ground_tile_size);

	if (mode == WorldSetupMode::NEW_GAME)
	{
		spawn_biome_objects(); // decorations are already placed, so objects avoid them

		// ONLY USE FOR DEBUGGING/TESTING!
		// DON'T PUSH THIS UNCOMMENTED!!!
		/*
		createPlantEater(renderer, {10.f, 10.f});
		createPlantEater(renderer, {9.f, 10.f});
		createPlantEater(renderer, {8.f, 10.f});
		createPlantEater(renderer, {7.f, 10.f});
		createPlantDrainer(renderer, {6.f, 10.f});
		createPlantDrainer(renderer, {5.f, 10.f});
		createPlantDrainer(renderer, {4.f, 10.f});
		createObstacleCreator(renderer, {1000.f, 900.f});
		createObstacleCreator(renderer, {100.f, 500.f});
		createObstacleCreator(renderer, {400.f, 100.f});
		createObstacleCreator(renderer, {2000.f, 100.f});
		createObstacleCreator(renderer, {700.f, 2000.f});
		createObstacleCreator(renderer, {800.f, 1500.f});
		createObstacleCreator(renderer, {1500.f, 850.f});
		createObstacleCreator(renderer, {1500.f, 1500.f});
		createObstacleCreator(renderer, {2000.f, 1800.f});
		*/
	
		/* Initaite map with random rock position */
		const float map_density = garden_rows * garden_columns / (50.f * 50.f); // counts were tuned for a 50x50 map
		int rock_num = (int)(13 * map_density);
		const int max_spawn_attempts = rock_num * 10;
		int i = 0;

		std::vector<ivec2> spawned_tiles;

		struct TileRect
		{
			int col_min, col_max, row_min, row_max;
		};
		const TileRect clear_zones[] = {
			// AREA WERE NOTHING CAN SPAWN FROM BEGINNING
			{50, 0, 50, 0}};

		auto spaced = [&](int row, int col, int spacing)
		{
			const vec2 ALTAR_TILE = vec2(garden_columns / 2, garden_rows / 2);
			if (glm::distance(vec2(col, row), ALTAR_TILE) < 5.f)
				return false;
			for (vec2 plot : {vec2(-5.f, -5.f), vec2(5.f, -5.f), vec2(-5.f, 5.f), vec2(5.f, 5.f)})
				if (glm::distance(vec2(col, row), ALTAR_TILE + plot) < 2.f)
					return false;

			for (const TileRect &z : clear_zones) // CHECKS TO PREVENT SPAWNING IN UNWANTED AREAS
				if (col >= z.col_min && col <= z.col_max && row >= z.row_min && row <= z.row_max)
					return false;

			for (int dr = -1; dr <= 1; dr++)
				for (int dc = -1; dc <= 1; dc++)
					if (biome_at_tile(row + dr, col + dc) != Biome::GARDEN)
						return false;

			for (ivec2 t : spawned_tiles)
				if (abs(t.x - col) <= spacing && abs(t.y - row) <= spacing)
					return false;
			return true;
		};

		/* Initiate map with random tree positions*/
		int tree_num = (int)(10 * map_density);
		for (int attempt = 0, placed = 0; attempt < tree_num * 10 && placed < tree_num; attempt++)
		{
			int row = 1 + rand() % (garden_rows - 2);
			int column = 1 + rand() % (garden_columns - 2);
			vec2 pos = vec2(column + 0.5f, row + 0.5f) * ground_tile_size;

			if (!spaced(row, column, 4) || !canPlaceObstacle(pos, vec2(TREE_BB_WIDTH, TREE_BB_HEIGHT))) // trees spaced 2 away
				continue;
			createTree(renderer, pos);
			spawned_tiles.push_back({column, row});
			placed++;
		}

		/* Initiate map with random branch positions*/
		int branch_num = (int)(8 * map_density);
		for (int attempt = 0, placed = 0; attempt < branch_num * 10 && placed < branch_num; attempt++)
		{
			int row = 1 + rand() % (garden_rows - 2);
			int column = 1 + rand() % (garden_columns - 2);
			vec2 pos = vec2(column + 0.5f, row + 0.5f) * ground_tile_size;

			if (!spaced(row, column, 3) || !canPlaceObstacle(pos, vec2(BRANCH_BB_WIDTH, BRANCH_BB_HEIGHT)))
				continue;
			createBranch(renderer, pos);
			spawned_tiles.push_back({column, row});
			placed++;
		}

		for (int attempt = 0; attempt < max_spawn_attempts && i < rock_num; attempt++)
		{
			int row = 1 + rand() % (garden_rows - 2);
			int column = 1 + rand() % (garden_columns - 2);
			vec2 pos = vec2(column + 0.5f, row + 0.5f) * ground_tile_size;

			if (!spaced(row, column, 3) || !canPlaceObstacle(pos, vec2(ROCK_BB_WIDTH, ROCK_BB_HEIGHT)))
			{
				continue;
			}

			createRock(renderer, pos, rand() % 3 == 0);
			spawned_tiles.push_back({column, row});
			i++;
		}



		

		/* Initiate map with random mushroom positions*/
		int mushroom_num = (int)(5 * map_density);
		for (int attempt = 0, placed = 0; attempt < mushroom_num * 10 && placed < mushroom_num; attempt++)
		{
			int row = 1 + rand() % (garden_rows - 2);
			int column = 1 + rand() % (garden_columns - 2);
			vec2 pos = vec2(column + 0.5f, row + 0.5f) * ground_tile_size;

			if (!spaced(row, column, 3) || !canPlaceObstacle(pos, vec2(MUSHROOM_BB_WIDTH, MUSHROOM_BB_HEIGHT)))
				continue;
			createMushroom(renderer, pos);
			spawned_tiles.push_back({column, row});
			placed++;
		}

		int seed_num = (int)(12 * map_density);
		for (int attempt = 0, placed = 0; attempt < seed_num * 20 && placed < seed_num; attempt++)
		{
			int row = 1 + rand() % (garden_rows - 2);
			int column = 1 + rand() % (garden_columns - 2);
			vec2 pos = vec2(column + 0.5f, row + 0.5f) * ground_tile_size;

			// not in the starting area, and a free spot away from other objects
			if (!spaced(row, column, 0) || !canPlaceSeed(pos))
				continue;

			Entity seed = createSeed(renderer, pos);
			RenderRequest &request = registry.renderRequests.get(seed);
			request.layer = RENDER_LAYER::WORLD;

			if (placed < 3 * map_density)
			{
				request.used_texture = TEXTURE_ASSET_ID::SEED_BAG_BLUE;
			}
			else if (placed < 6 * map_density)
			{
				request.used_texture = TEXTURE_ASSET_ID::SEED_BAG_RED;
			}
			else if (placed < 9 * map_density)
			{
				request.used_texture = TEXTURE_ASSET_ID::SEED_BAG_YELLOW;
			}
			else
			{
				request.used_texture = TEXTURE_ASSET_ID::SEED_BAG_WHITE;
			}
			placed++;
		}
	}
	else
	{
		/* Restore Saved Data */
		// Rocks
		for (const RockSaveData &rock : data.world_objects.rocks)
		{
			createRock(renderer, rock.position, rock.small);
		}

		// Seed bags
		for (const SeedBagSaveData &bag : data.world_objects.seed_bags)
		{
			Entity seed = createSeed(renderer, bag.position);
			const ItemDef def = get_item_def(bag.seed_type);

			RenderRequest &request = registry.renderRequests.get(seed);
			request.used_texture = def.texture;
			request.layer = bag.collecting ? RENDER_LAYER::OVERLAY : RENDER_LAYER::WORLD;

			registry.colors.insert(seed, def.tint);

			registry.seeds.get(seed).amount = bag.amount;
			registry.seeds.get(seed).pickup_delay_ms = bag.pickup_delay_ms;
			registry.seeds.get(seed).collecting = bag.collecting;
		}

		// Mushrooms
		for (const glm::vec2 &position : data.world_objects.mushrooms)
		{
			createMushroom(renderer, position);
		}

		// Trees
		for (const glm::vec2 &position : data.world_objects.trees)
		{
			createTree(renderer, position);
		}

		// Branches
		for (const glm::vec2 &position : data.world_objects.branches)
		{
			createBranch(renderer, position);
		}

		// Biome objects (the biome map was already rebuilt from the saved seed, so the position gives the biome)
		for (const glm::vec2 &position : data.world_objects.biome_objects)
		{
			const Biome biome = biome_at(position);
			if (biome != Biome::GARDEN)
				createBiomeObject(renderer, position, (int)biome);
		}

		// Decorations
		for (const glm::vec2 &position : data.world_objects.fences)
		{
			decoration_system.createDecoration(renderer, DecorationType::FENCE, position);
		}
		for (const FenceGateSaveData &gate : data.world_objects.fence_gates)
		{
			const Entity entity =
				decoration_system.createDecoration(renderer, DecorationType::FENCE_GATE, gate.position);
			decoration_system.setFenceGateOpen(entity, gate.open);
		}
		for (const glm::vec2 &position : data.world_objects.wood_paths)
		{
			decoration_system.createDecoration(renderer, DecorationType::WOOD_PATH, position);
		}
		for (const glm::vec2 &position : data.world_objects.beds)
		{
			decoration_system.createDecoration(renderer, DecorationType::BED, position);
		}
		for (const glm::vec2 &position : data.world_objects.stone_pots)
		{
			decoration_system.createDecoration(renderer, DecorationType::STONE_POT, position);
		}
		for (const glm::vec2 &position : data.world_objects.christmas_trees)
		{
			decoration_system.createDecoration(renderer, DecorationType::CHRISTMAS_TREE, position);
		}
		for (const glm::vec2 &position : data.world_objects.wood_benches)
		{
			decoration_system.createDecoration(renderer, DecorationType::WOOD_BENCH, position);
		}
		for (const glm::vec2 &position : data.world_objects.picnic_baskets)
		{
			decoration_system.createDecoration(renderer, DecorationType::PICNIC_BASKET, position);
		}
		for (const glm::vec2 &position : data.world_objects.picnic_blankets)
		{
			decoration_system.createDecoration(renderer, DecorationType::PICNIC_BLANKET, position);
		}
		for (const glm::vec2 &position : data.world_objects.stone_benches)
		{
			decoration_system.createDecoration(renderer, DecorationType::STONE_BENCH, position);
		}
		for (const glm::vec2 &position : data.world_objects.prayer_statues)
		{
			decoration_system.createDecoration(renderer, DecorationType::PRAYER_STATUE, position);
		}
		for (const glm::vec2 &position : data.world_objects.ponds)
		{
			decoration_system.createDecoration(renderer, DecorationType::POND, position);
		}
		for (const glm::vec2 &position : data.world_objects.birdhouses)
		{
			decoration_system.createDecoration(renderer, DecorationType::BIRDHOUSE, position);
		}
		for (const glm::vec2 &position : data.world_objects.floating_crystals)
		{
			decoration_system.createDecoration(renderer, DecorationType::FLOATING_CRYSTAL, position);
		}
		for (const glm::vec2 &position : data.world_objects.frog_statues)
		{
			decoration_system.createDecoration(renderer, DecorationType::FROG_STATUE, position);
		}
		for (const glm::vec2 &position : data.world_objects.orb_man_statues)
		{
			decoration_system.createDecoration(renderer, DecorationType::ORB_MAN_STATUE, position);
		}
		for (const glm::vec2 &position : data.world_objects.banner_crows)
		{
			decoration_system.createDecoration(renderer, DecorationType::BANNER_CROW, position);
		}
		for (const glm::vec2 &position : data.world_objects.banner_crystals)
		{
			decoration_system.createDecoration(renderer, DecorationType::BANNER_CRYSTAL, position);
		}
		for (const glm::vec2 &position : data.world_objects.banner_hearts)
		{
			decoration_system.createDecoration(renderer, DecorationType::BANNER_HEART, position);
		}
		for (const glm::vec2 &position : data.world_objects.banner_mushrooms)
		{
			decoration_system.createDecoration(renderer, DecorationType::BANNER_MUSHROOM, position);
		}
		for (const glm::vec2 &position : data.world_objects.banner_spaces)
		{
			decoration_system.createDecoration(renderer, DecorationType::BANNER_SPACE, position);
		}
		for (const glm::vec2 &position : data.world_objects.banner_squids)
		{
			decoration_system.createDecoration(renderer, DecorationType::BANNER_SQUID, position);
		}
		for (const glm::vec2 &position : data.world_objects.crystal_balls)
		{
			decoration_system.createDecoration(renderer, DecorationType::CRYSTAL_BALL, position);
		}
		for (const glm::vec2 &position : data.world_objects.crystal_shelves)
		{
			decoration_system.createDecoration(renderer, DecorationType::CRYSTAL_SHELF, position);
		}
		for (const glm::vec2 &position : data.world_objects.rune_stones)
		{
			decoration_system.createDecoration(renderer, DecorationType::RUNE_STONE, position);
		}
		for (const glm::vec2 &position : data.world_objects.thrones)
		{
			decoration_system.createDecoration(renderer, DecorationType::THRONE, position);
		}
		for (const glm::vec2 &position : data.world_objects.wells)
		{
			decoration_system.createDecoration(renderer, DecorationType::WELL, position);
		}
		for (const glm::vec2 &position : data.world_objects.silver_fire_trophies)
		{
			decoration_system.createDecoration(renderer, DecorationType::SILVER_FIRE_TROPHY, position);
		}
		for (const glm::vec2 &position : data.world_objects.silver_ice_trophies)
		{
			decoration_system.createDecoration(renderer, DecorationType::SILVER_ICE_TROPHY, position);
		}
		for (const glm::vec2 &position : data.world_objects.silver_lightning_trophies)
		{
			decoration_system.createDecoration(renderer, DecorationType::SILVER_LIGHTNING_TROPHY, position);
		}
		for (const glm::vec2 &position : data.world_objects.silver_water_trophies)
		{
			decoration_system.createDecoration(renderer, DecorationType::SILVER_WATER_TROPHY, position);
		}
		for (const glm::vec2 &position : data.world_objects.gold_fire_trophies)
		{
			decoration_system.createDecoration(renderer, DecorationType::GOLD_FIRE_TROPHY, position);
		}
		for (const glm::vec2 &position : data.world_objects.gold_ice_trophies)
		{
			decoration_system.createDecoration(renderer, DecorationType::GOLD_ICE_TROPHY, position);
		}
		for (const glm::vec2 &position : data.world_objects.gold_lightning_trophies)
		{
			decoration_system.createDecoration(renderer, DecorationType::GOLD_LIGHTNING_TROPHY, position);
		}
		for (const glm::vec2 &position : data.world_objects.gold_water_trophies)
		{
			decoration_system.createDecoration(renderer, DecorationType::GOLD_WATER_TROPHY, position);
		}
		for (const glm::vec2 &position : data.world_objects.final_trophies)
		{
			decoration_system.createDecoration(renderer, DecorationType::FINAL_TROPHY, position);
		}
		decoration_system.refreshConnections();

		// Save-file flower ID -> newly created flower Entity
		std::unordered_map<int, Entity> restored_flowers;

		// Flowers
		for (const FlowerSaveData &saved : data.flowers)
		{
			Entity entity = createFlower(renderer, saved.position, saved.mature_texture, saved.stage);

			registry.motions.get(entity).position = saved.position;

			Flower &flower = registry.flowers.get(entity);

			flower.growth_timer_ms = saved.growth_timer_ms;
			flower.seed_spawn_timer_ms = saved.seed_spawn_timer_ms;
			flower.growth_paused = saved.growth_paused;
			flower.next_seed_slot = saved.next_seed_slot;

			restored_flowers.emplace(saved.id, entity);
		}

		// Harvested seeds
		for (const HarvestedSeedSaveData &saved : data.harvested_seeds)
		{
			// Resume logical collection, not the interrupted visual spawn arc.
			const vec2 position = saved.landing_position.value_or(saved.position);
			Entity entity = createSeed(renderer, position);
			registry.motions.get(entity).position = position;
			registry.heights.get(entity).h = 0.f;

			Seed &seed = registry.seeds.get(entity);
			seed.is_harvested = true;
			seed.amount = saved.amount;
			seed.pickup_delay_ms = std::max(0.f, saved.pickup_delay_ms);
			seed.collecting = saved.collecting;

			seed.source_flower = Entity{0};

			if (saved.source_flower_id != 0)
			{
				seed.source_flower = restored_flowers.at(saved.source_flower_id);
			}

			const ItemDef def = get_item_def(saved.seed_type);

			RenderRequest &request = registry.renderRequests.get(entity);
			request.used_texture = def.texture;
			request.layer = saved.collecting ? RENDER_LAYER::OVERLAY : RENDER_LAYER::WORLD;
		}

		// Plant eaters and drainers
		for (const PlantEaterSaveData &saved : data.ai.plant_eaters)
		{
			Entity entity = saved.drains
								? createPlantDrainer(renderer, saved.position)
								: createPlantEater(renderer, saved.position);

			Motion &motion = registry.motions.get(entity);
			motion.position = saved.position;
			motion.velocity = {0.f, 0.f};

			PlantEater &eater = registry.plantEaters.get(entity);

			eater.state = saved.state;
			eater.timer_ms = saved.timer_ms;
			eater.spawn_offscreen = saved.spawn_offscreen;
			eater.drains = saved.drains;

			eater.hunger = saved.hunger;
			eater.fear = saved.fear;

			eater.target_tile = saved.target_tile;
			eater.plant_id = 0;
			if (saved.target_flower_id != 0)
			{
				Entity target = restored_flowers.at(saved.target_flower_id);

				eater.plant_id = static_cast<unsigned int>(target);

				PlantClaim &claim = registry.plantClaims.emplace(target);
				claim.claimed_by = static_cast<unsigned int>(entity);
			}

			eater.last_known_player_tile = saved.last_known_player_tile;
			eater.confidence = saved.confidence;

			Path &path = registry.paths.get(entity);
			path.tiles = saved.path.tiles;
			path.index = static_cast<std::size_t>(saved.path.index);

			registry.shooables.get(entity).shooed = saved.shooed;

			// Show the appropriate animation even while paused.
			Animation &animation = registry.animations.get(entity);
			animation.current_segment = eater.state == EaterState::FLEEING ? 1 : 0;

			animation.play =
				eater.state == EaterState::MOVING ||
				eater.state == EaterState::EATING ||
				eater.state == EaterState::LEAVING ||
				eater.state == EaterState::FLEEING;
		}

		// Obstacle creators
		for (const ObstacleCreatorSaveData &saved : data.ai.obstacle_creators)
		{
			const Entity entity = createObstacleCreator(renderer, saved.position);

			Motion &motion = registry.motions.get(entity);
			motion.position = saved.position;
			motion.velocity = {0.f, 0.f};

			ObstacleCreator &creator = registry.obstacleCreators.get(entity);
			creator.state = saved.state;
			creator.timer_ms = saved.timer_ms;
			creator.spawn_offscreen = saved.spawn_offscreen;

			Path &path = registry.paths.get(entity);
			path.tiles = saved.path.tiles;
			path.index = static_cast<std::size_t>(saved.path.index);

			// saved inside a biome (the map grew and biomes got bigger): respawn it on a garden tile instead,
			// since biomes only have their own creator and the garden AI can't walk there
			if (biome_at(saved.position) != Biome::GARDEN)
			{
				creator.state = CreatorState::SPAWNING;
				creator.spawn_offscreen = true; // SPAWNING picks a random walkable (garden) tile
				path.tiles.clear();
				path.index = 0;
			}

			registry.feedables.get(entity).fed = saved.fed;

			Animation &animation = registry.animations.get(entity);
			animation.current_segment = creator.state == CreatorState::SLEEPING ? 1 : 0;

			animation.play =
				creator.state == CreatorState::WANDERING ||
				creator.state == CreatorState::SLEEPING;
		}

		// Biome creators (older saves have none; update_biome_creators adds any missing)
		for (const BiomeCreatorSaveData &saved : data.biome_creators)
		{
			// saves from when biomes were bigger can have the creator outside its (now smaller) biome: start it at the centre
			const bool inside = biome_at(saved.position + vec2(0.f, ground_tile_size * 0.5f)) == (Biome)saved.biome;
			const Entity entity = createBiomeCreator(renderer, inside ? saved.position : biome_center((Biome)saved.biome),
													 saved.biome, biome_creator_tint(saved.biome));
			BiomeCreator &creator = registry.biomeCreators.get(entity);
			creator.target = inside ? saved.target : registry.motions.get(entity).position;
			creator.timer_ms = saved.timer_ms;
			creator.moving = inside && saved.moving;
		}

		// Placed torches
		for (const TorchSaveData &saved : data.torches)
		{
			decoration_system.createTorch(renderer, saved.position, saved.element, false);
		}

		// Dropped materials
		for (const MaterialSaveData &saved : data.materials)
		{
			Entity entity = createMaterial(renderer, saved.position, saved.type);

			registry.motions.get(entity).position = saved.position;

			Material &material = registry.materials.get(entity);
			material.amount = saved.amount;
			material.pickup_delay_ms = saved.pickup_delay_ms;
			material.collecting = saved.collecting;
		}
	}

	// Recreate the runtime potion entity
	throwing_potion = createPotion(renderer, registry.motions.get(player).position, TEXTURE_ASSET_ID::POTION_BLUE);

	if (data.potion_flight)
	{
		const PotionFlightSaveData &saved = *data.potion_flight;

		Potion &potion = registry.potions.get(throwing_potion);
		Motion &motion = registry.motions.get(throwing_potion);

		potion.start_pos = saved.start_pos;
		potion.elapsed_seconds = saved.elapsed_seconds;
		potion.wind_offset = saved.wind_offset;
		potion.target_soil = grass_tile_lookup.at(saved.target_tile.y * garden_columns + saved.target_tile.x);
		potion.target_element = saved.target_element;

		potion.destroys_obstacles = saved.destroys_obstacles;
		potion.destroys_flowers = saved.destroys_flowers;
		potion.splatters = saved.splatters;

		potion.is_flying = true;
		potion.is_visible = true;
		motion.velocity = saved.velocity;

		const auto point = potion_system->calculate_trajectory_point(saved.start_pos, saved.velocity, saved.elapsed_seconds);
		const float progress = saved.elapsed_seconds / PotionSystem::FLIGHT_DURATION_SECONDS;

		motion.position = point.position + saved.wind_offset * progress * progress;
		registry.heights.get(throwing_potion).h = point.height;

		const ItemType type = saved.destroys_flowers					   ? ItemType::POTION_6
							  : saved.destroys_obstacles				   ? ItemType::POTION_5
							  : saved.target_element == Element::FIRE	   ? ItemType::POTION_2
							  : saved.target_element == Element::LIGHTNING ? ItemType::POTION_3
							  : saved.target_element == Element::ICE	   ? ItemType::POTION_4
																		   : ItemType::POTION_1;
		const ItemDef def = get_item_def(type);

		registry.renderRequests.get(throwing_potion).used_texture = def.texture;
		registry.colors.insert(throwing_potion, def.tint);
	}

	// Recreate trajectory preview dots
	for (int i = 0; i < POTION_PREVIEW_DOT_COUNT; i++)
	{
		float time_fraction = static_cast<float>(i) / (POTION_PREVIEW_DOT_COUNT - 1);

		createPreviewDot(vec2(5, 5), time_fraction);
	}

	// Held Object -> Inventory Selected Slot
	const int selected = data.inventory.selected_slot;
	if (selected >= 0 && ring_position_of(selected) != NO_ITEM_EQUIPPED)
	{
		equip_slot(selected);
		update_Holding_Object_Position();
		update_torches();
	}
}

// switch between day and night cycle
void WorldSystem::update_day_night(float elapsed_ms)
{
	if (world_mode != WorldMode::GAME)
	{
		day_night_system->reset();
		renderer->day_time = day_night_system->timer_ms / DAY_NIGHT_SWITCH_MS; // always bright during tutorial
	}
	else
	{
		const bool was_night = day_night_system->is_night;
		day_night_system->step(elapsed_ms);
		if (was_night && !day_night_system->is_night)
		{
			++days_passed;
			spawn_enemies_for_new_day();
			spawn_seeds_for_new_day();

			// a full day/night cycle finished: pick the weather for the new day
			particle_system->choose_random_weather();
		}

		if (was_night && !day_night_system->is_night)
			play_sound(morning_chime_sound);
		else if (!was_night && day_night_system->is_night)
			play_sound(dusk_chime_sound);

		renderer->day_time = day_night_system->timer_ms / DAY_NIGHT_SWITCH_MS;
	}
	renderer->is_night = day_night_system->is_night;
	renderer->current_day = days_passed + 1;
}

void WorldSystem::spawn_seeds_for_new_day()
{
	constexpr int seed_limit = 3;
	constexpr int max_spawn_attempts = 120;
	const std::array<TEXTURE_ASSET_ID, 4> seed_textures = {
		TEXTURE_ASSET_ID::SEED_BAG_BLUE,
		TEXTURE_ASSET_ID::SEED_BAG_RED,
		TEXTURE_ASSET_ID::SEED_BAG_YELLOW,
		TEXTURE_ASSET_ID::SEED_BAG_WHITE};
	std::array<int, 4> seed_counts = {};
	int full_types = 0;

	// Count ground bags once, including flower drops but excluding held/collecting bags
	for (Entity seed : registry.seeds.entities)
	{
		if ((is_holding_object && held_object == seed) || registry.seeds.get(seed).collecting)
			continue;

		const auto texture = registry.renderRequests.get(seed).used_texture;
		for (size_t i = 0; i < seed_textures.size(); i++) {
			if (texture == seed_textures[i] && seed_counts[i] < seed_limit) {
				if (++seed_counts[i] == seed_limit)
					full_types++;
				break;
			}
		}
		if (full_types == static_cast<int>(seed_textures.size()))
			break;
	}

	printf("[Day %d] Ground seeds before replenishment: blue=%d%s, red=%d%s, yellow=%d%s, white=%d%s\n",
		days_passed + 1,
		seed_counts[0], seed_counts[0] == seed_limit ? "+" : "",
		seed_counts[1], seed_counts[1] == seed_limit ? "+" : "",
		seed_counts[2], seed_counts[2] == seed_limit ? "+" : "",
		seed_counts[3], seed_counts[3] == seed_limit ? "+" : "");

	for (size_t i = 0; i < seed_textures.size(); i++)
	{
		if (seed_counts[i] >= seed_limit)
			continue;

		for (int attempt = 0; attempt < max_spawn_attempts; ++attempt){
			const int row = 1 + rand() % (garden_rows - 2);
			const int column = 1 + rand() % (garden_columns - 2);
			// Match initial seed placement: outside the altar area and inside the garden
			if (glm::distance(vec2(column, row), vec2(garden_columns / 2, garden_rows / 2)) < 12.f)
				continue;

			bool in_garden = true;
			for (int dr = -1; dr <= 1; ++dr)
				for (int dc = -1; dc <= 1; ++dc)
					if (biome_at_tile(row + dr, column + dc) != Biome::GARDEN)
						in_garden = false;

			vec2 position = vec2(column + 0.5f, row + 0.5f) * ground_tile_size;
			if (!in_garden || !canPlaceSeed(position))
				continue;

			Entity seed = createSeed(renderer, position);
			RenderRequest &request = registry.renderRequests.get(seed);
			request.used_texture = seed_textures[i];
			request.layer = RENDER_LAYER::WORLD;
			break; // At most one new bag per element each day
		}
	}
}

void WorldSystem::spawn_enemies_for_new_day()
{
	const int flower_count = static_cast<int>(registry.flowers.entities.size());
	const int difficulty_steps = std::min(days_passed / 4, flower_count / FLOWERS_PER_DIFFICULTY_STEP);
	const int desired_eaters = std::min(MAX_PLANT_EATERS, difficulty_steps);
	const int desired_drainers = std::min(MAX_PLANT_DRAINERS, difficulty_steps - 1);
	const int desired_creators = std::min(MAX_OBSTACLE_CREATORS, difficulty_steps);
	const vec2 spawn_position = renderer->getCameraPosition();
	int eaters = 0;
	int drainers = 0;
	for (Entity e : registry.plantEaters.entities)
		(registry.plantEaters.get(e).drains ? drainers : eaters)++;
	while (eaters < desired_eaters)
	{
		Entity eater = createPlantEater(renderer, spawn_position);
		registry.plantEaters.get(eater).spawn_offscreen = true;
		eaters++;
	}
	while (drainers < desired_drainers)
	{
		Entity drainer = createPlantDrainer(renderer, spawn_position);
		registry.plantEaters.get(drainer).spawn_offscreen = true;
		drainers++;
	}
	while (static_cast<int>(registry.obstacleCreators.entities.size()) < desired_creators)
	{
		Entity creator = createObstacleCreator(renderer, spawn_position);
		registry.obstacleCreators.get(creator).spawn_offscreen = true;
	}
}

// Compute collisions between entities
void WorldSystem::handle_collisions()
{
	// 	// Loop over all collisions detected by the physics system
	auto &collisionsRegistry = registry.collisions;
	for (uint i = 0; i < collisionsRegistry.components.size(); i++)
	{
		// The entity and its collider
		// Entity entity = collisionsRegistry.entities[i];
		// Entity entity_other = collisionsRegistry.components[i].other;
	}

	// Remove all collisions from this simulation step
	registry.collisions.clear();
}

// Should the game be over ?
bool WorldSystem::is_over() const
{
	return bool(glfwWindowShouldClose(window));
}

// On key callback
void WorldSystem::on_key(int key, int, int action, int mod)
{
	if (renderer->home_open && !renderer->manual_open && !renderer->score_history_open && renderer->save_dialog == SaveDialogState::None)
		return;

	if (renderer->evaluation_letter_open)
	{
		if (action == GLFW_RELEASE)
		{
			if (key == GLFW_KEY_ESCAPE || key == GLFW_KEY_ENTER)
			{
				close_evaluation_letter();
			}
			else if (key == GLFW_KEY_J)
			{
				stop_cutscene();
			}
		}

		return;
	}

	if (action == GLFW_RELEASE && key == GLFW_KEY_J && cutscene.is_playing())
	{
		stop_cutscene();
		return;
	}

	// ESC key to pause the game
	if (action == GLFW_RELEASE && key == GLFW_KEY_ESCAPE)
	{
		if (renderer->save_dialog != SaveDialogState::None)
			close_save_dialog();
		else if (renderer->score_history_open)
		{
			setMenuOpen(true);
			renderer->home_open = true;
		}
		else if (renderer->manual_open)
		{
			const bool return_home = renderer->home_open;
			setMenuOpen(true);
			renderer->home_open = return_home;
		}
		else if (renderer->menu_open)
		{
			if (!renderer->home_open)
				Mix_PlayChannel(-1, menu_close_sound, 0);
			setMenuOpen(false);
		}
		else if (crafting_open)
			close_crafting();
		else if (renderer->inventory_open)
			close_inventory();
		else
		{
			Mix_PlayChannel(-1, menu_open_sound, 0);
			setMenuOpen(true);
		}
		return;
	}

	if (renderer->menu_open)
		return;

	if (crafting_open)
	{
		if (action == GLFW_PRESS && key == inventory_key())
			close_crafting();
		return;
	}

	if (renderer->inventory_open)
	{
		if (action == GLFW_PRESS && key == inventory_key())
			close_inventory();
		return;
	}

	// crafting menu: Esc closes it
	// if (crafting_open)
	// {
	// 	if (action == GLFW_RELEASE && key == GLFW_KEY_ESCAPE)
	// 	{
	// 		close_crafting();
	// 	}
	// 	return; // ignore every other key while the menu is open
	// }

	// commented out all of this code to change player movement as the current method causes the restart movement bug

	// Motion &player_motion = registry.motions.get(player);
	/*
	// Move salmon with WASD keys
	// W and S move forward and backward, A and D turn left and right
	if (key == GLFW_KEY_W || key == GLFW_KEY_UP)
	{
		if (action == GLFW_PRESS)
			player_motion.velocity.y -= 100.f;
		else if (action == GLFW_RELEASE)
			player_motion.velocity.y += 100.f;
	}
	else if (key == GLFW_KEY_S || key == GLFW_KEY_DOWN)
	{
		if (action == GLFW_PRESS)
			player_motion.velocity.y += 100.f;
		else if (action == GLFW_RELEASE)
			player_motion.velocity.y -= 100.f;
	}
	else if (key == GLFW_KEY_A || key == GLFW_KEY_LEFT)
	{
		if (action == GLFW_PRESS)
			player_motion.velocity.x -= 100.f;
		else if (action == GLFW_RELEASE)
			player_motion.velocity.x += 100.f;
	}
	else if (key == GLFW_KEY_D || key == GLFW_KEY_RIGHT)
	{
		if (action == GLFW_PRESS)
			player_motion.velocity.x += 100.f;
		else if (action == GLFW_RELEASE)
			player_motion.velocity.x -= 100.f;
	}
	*/

	// Debugging (now press)
	if (action == GLFW_RELEASE && key == GLFW_KEY_T)
	{
		debugging.in_debug_mode = !debugging.in_debug_mode;
		printf("Debug mode %s\n", debugging.in_debug_mode ? "on" : "off");
		load_cursors();
	}
	if (debugging.in_debug_mode)
	{
		if (action == GLFW_RELEASE && key == GLFW_KEY_Z)
			renderer->camera_zoom = (renderer->camera_zoom >= 3.f) ? 1.f : renderer->camera_zoom + 1.f;
		if (action == GLFW_RELEASE && key == GLFW_KEY_C)
		{
			renderer->camera_override = !renderer->camera_override;
			renderer->camera_override_focus = registry.motions.get(player).position;
		}

		if (action == GLFW_RELEASE && key == GLFW_KEY_Y)
		{
			particle_system->toggle_rain();
		}

		// debug: switch between sunny and wind
		if (action == GLFW_RELEASE && key == GLFW_KEY_U)
		{
			particle_system->toggle_wind();
		}

		// debug: cycle through every weather
		if (action == GLFW_RELEASE && key == GLFW_KEY_I)
		{
			particle_system->cycle_extra_weather();
		}

		// debug: switch between day and night, starting at the beginning of it
		if (action == GLFW_RELEASE && key == GLFW_KEY_P && world_mode == WorldMode::GAME)
		{
			day_night_system->is_night = !day_night_system->is_night;
			day_night_system->timer_ms = 0.f;
			printf("Switched to %s\n", day_night_system->is_night ? "night" : "day");
		}

		if (action == GLFW_RELEASE && key == GLFW_KEY_H && world_mode == WorldMode::GAME)
		{
			// tiles that already have a flower, so we don't double plant
			std::vector<bool> taken(garden_rows * garden_columns, false);
			for (Entity f : registry.flowers.entities)
			{
				const vec2 local = registry.motions.get(f).position - world_bounds.min;
				const int col = (int)(local.x / ground_tile_size);
				const int row = (int)(local.y / ground_tile_size);
				if (col >= 0 && col < garden_columns && row >= 0 && row < garden_rows) // a held flower could be off the grid
					taken[row * garden_columns + col] = true;
			}

			const TEXTURE_ASSET_ID colours[4] = {TEXTURE_ASSET_ID::FLOWER_BLUE, TEXTURE_ASSET_ID::FLOWER_RED,
												 TEXTURE_ASSET_ID::FLOWER_YELLOW, TEXTURE_ASSET_ID::FLOWER_WHITE};
			int planted = 0;
			for (size_t i = 0; i < registry.grassTiles.size(); i++)
			{
				GrassTile &tile = registry.grassTiles.components[i];
				if (!tile.plantable || taken[tile.row * garden_columns + tile.column])
					continue;

				// use the tile's own position so flower == tile checks (canPlantAt etc.) still match exactly
				const vec2 pos = registry.motions.get(registry.grassTiles.entities[i]).position;
				if (is_biome_locked_at(pos))
					continue;

				Entity flower = createFlower(renderer, pos, colours[planted % 4]); // defaults to MATURE
				registry.flowers.get(flower).seed_spawn_timer_ms = SEED_SPAWN_TIME_MS * (rand() / (float)RAND_MAX);

				// charge the tile with the right element so this flower actively makes seeds
				tile.element = registry.flowers.get(flower).required_element;
				tile.charge = TILE_CHARGE_MAX;
				planted++;
			}
			printf("[stress] planted %d flowers (total %zu)\n", planted, registry.flowers.size());
		}

		// Debugging for testing: give 10 each item type and 60 minutes.
		if (action == GLFW_PRESS && key == GLFW_KEY_0)
		{
			for (InventorySlot &slot : ring.slots)
			{
				slot.count += 10;
			}
			material_counts.fill(10);
			// time_left_ms = 60.f * 60.f * 1000.f;
		}

		if (action == GLFW_PRESS && key == GLFW_KEY_TAB)
		{
			hud_hotbar = !hud_hotbar;
			clear_ring_hud(); // sync_ring_hud rebuilds it next frame in the new layout
		}
		// f for fps
		if (action == GLFW_RELEASE && key == GLFW_KEY_F)
		{
			renderer->show_fps = !renderer->show_fps;
			printf("FPS counter %s\n", renderer->show_fps ? "on" : "off");
		}

		if (action == GLFW_RELEASE && key == GLFW_KEY_F11)
		{
			renderer->options[5] = !renderer->options[5];
			set_fullscreen(renderer->options[5]);
		}

		// Temp : Finish current night
		if (action == GLFW_RELEASE && key == GLFW_KEY_N && world_mode == WorldMode::GAME)
		{
			day_night_system->is_night = true;
			day_night_system->timer_ms = DAY_NIGHT_SWITCH_MS;
			return;
		}

		// Resetting game
		if (action == GLFW_RELEASE && key == GLFW_KEY_R)
		{
			int w, h;
			glfwGetWindowSize(window, &w, &h);
			stop_cutscene();
			restart_game();
		}

		// temp: cutscene test (works rn :3)
		// if (action == GLFW_RELEASE && key == GLFW_KEY_K && !cutscene.is_playing())
		//	play_crow_visit({"CAW! this is a developer test message", "You weren't supposed to see this...","so...","ya like jazz? o-o","okok, in all seriousness I have been struggling these days", "no one to annoy...","no one to bitch about","until you came along, fuckface","you suck :) and that gives me purpose","thank you for existing", "later dumbass, CAW!"});

		if (action == GLFW_RELEASE && key == GLFW_KEY_K && !cutscene.is_playing())
		{
			stop_cutscene();
			const vec2 start = registry.motions.get(player).position;
			const vec3 fog = FOG_WALL_COLOUR;
			const float side = (start.x < world_bounds.max.x / 2.f) ? 1.f : -1.f;
			const vec2 perch = start + vec2(100.f * side, 0.f);
			Entity crow = createCrow(renderer, perch + vec2(500.f * side, 0.f));
			active_visit_crow = crow;
			registry.heights.get(crow).h = 500.f;

			Cutscene s;
			s.lock_input(true)
				.fade(fog, 1.f, 0.f)
				.with()
				.zoom_to(6.f, 0.f)
				.fade(fog, 0.f, 2500.f)
				.with()
				.zoom_to(3.f, 2500.f)
				.zoom_to(1.f, 0.f) // snap out
				.camera_to((start + perch) * 0.5f, 1200.f)
				.with();
			crow_arrive(s, crow, perch, 0);
			s.call([this]
				   { show_panel(TEXTURE_ASSET_ID::TUTORIAL_POTION_THROWING); }) // test
				.say("Rain makes potions SPLATTER everywhere.")
				.say("Good luck aiming, CAW!")
				.call([this]
					  { hide_panel(); })
				.say("walk away from me")
				.camera_to_player(600.f)
				.lock_input(false)
				.wait_until([this, start]
							{ return glm::distance(registry.motions.get(player).position, start) > 150.f; })
				.lock_input(true)
				.say("rude");
			crow_leave(s, crow, perch + vec2(500.f * side, 0.f));
			s.call([this]
				   { cleanup_visit_crow(); })
				.lock_input(false);
			cutscene.play(s);
		}

		if (action == GLFW_RELEASE && key == GLFW_KEY_L && tutorial.altar && !cutscene.input_locked())
		{
			play_tutorial_finale();
			return;
		}

		// Temp : Bezier Preview Toggle
		if (action == GLFW_RELEASE && key == GLFW_KEY_B)
		{
			show_bezier_preview = !show_bezier_preview;
			printf("Bezier preview %s\n", show_bezier_preview ? "on" : "off");
			return;
		}
		// Temporary: Letter Animation Test
		if (action == GLFW_RELEASE && key == GLFW_KEY_L)
		{
			if (world_mode == WorldMode::GAME && !cutscene.is_playing())
			{
				play_crow_visit(
					{"CAW! That was your first evaluation letter.",
					 "Next time, I'll have real ratings for you."},
					true);
			}
			return;
		}
	}

	if (action == GLFW_PRESS && key == inventory_key())
	{
		wake_ring_hud();
		open_inventory();
	}

	if (action == GLFW_PRESS && key == GLFW_KEY_Q && !ring.open)
	{
		wake_ring_hud();
		empty_hands();
		ring.held = NO_ITEM_EQUIPPED;
	}

	// 1-8 equip ring items, E opens the inventory
	if (action == GLFW_PRESS && key >= GLFW_KEY_1 && key <= GLFW_KEY_8)
	{
		const int position = key - GLFW_KEY_1;
		wake_ring_hud();
		if (ring.loadout[position] != NO_ITEM_EQUIPPED)
			equip_slot(ring.loadout[position]);
	}
}

void WorldSystem::on_scroll(double xoffset, double yoffset)
{
	if (renderer->home_open || renderer->menu_open)
		return;

	if (renderer->inventory_open)
	{
		const float max_scroll = getInventoryMaxScroll((int)renderer->inventory_items.size());
		renderer->inventory_scroll = glm::clamp(renderer->inventory_scroll - (float)yoffset * CRAFTING_SCROLL_SPEED, 0.f, max_scroll);
		on_mouse_move(mouse_pos);
		return;
	}

	if (!crafting_open)
		return;

	const float max_scroll = getCraftingMaxScroll((int)renderer->crafting_items.size());
	renderer->crafting_scroll = glm::clamp(renderer->crafting_scroll - (float)yoffset * CRAFTING_SCROLL_SPEED, 0.f, max_scroll);
	on_mouse_move(mouse_pos);
}

void WorldSystem::on_mouse_move(vec2 mouse_position)
{
	mouse_pos = mouse_position;
	if (renderer->home_open && renderer->save_dialog == SaveDialogState::None)
		return;
	if (renderer->manual_open)
	{
		renderer->menu_button_hovered = false;
		renderer->menu_item_hovered = -1;
		return;
	}
	if (renderer->inventory_open)
	{
		renderer->menu_button_hovered = false;
		renderer->inventory_hovered_item = -1;
		renderer->inventory_hovered_button = -1;

		const UIRect view = getInventoryGridViewRect();
		const float max_scroll = getInventoryMaxScroll((int)renderer->inventory_items.size());

		if (inventory_scrollbar_dragging)
		{
			const UIRect track = getScrollbarTrackRect(view);
			const UIRect thumb = getScrollbarThumbRect(view, renderer->inventory_scroll, max_scroll);
			const float travel = track.size.y - thumb.size.y;
			const float thumb_top = glm::clamp(mouse_position.y - inventory_scrollbar_drag_offset,
											   track.position.y, track.position.y + travel);
			renderer->inventory_scroll = travel > 0.f ? (thumb_top - track.position.y) / travel * max_scroll : 0.f;
		}

		if (view.contains(mouse_position))
			for (int i = 0; i < (int)renderer->inventory_items.size(); i++)
				if (getInventoryScrolledCellRect(i, renderer->inventory_scroll).contains(mouse_position))
					renderer->inventory_hovered_item = i;

		if (getInventoryCloseRect().contains(mouse_position))
			renderer->inventory_hovered_button = 2;
		return;
	}

	/*if (!renderer->home_open && crafting_open && crafting_scrollbar_dragging)
	{
		const vec2 center = renderer->getCameraPosition();
		const vec2 mouse_world = renderer->screenToWorldFlat(mouse_position);
		const float thumb_height = CRAFTING_SCROLLBAR_HEIGHT * CRAFTING_VISIBLE_RECIPES / NUM_RECIPES;
		const float thumb_travel = CRAFTING_SCROLLBAR_HEIGHT - thumb_height;
		const float min_thumb_center = center.y - CRAFTING_SCROLLBAR_HEIGHT / 2.f + thumb_height / 2.f;
		const float max_thumb_center = min_thumb_center + thumb_travel;
		const float thumb_center = glm::clamp(mouse_world.y - crafting_scrollbar_drag_offset,
											  min_thumb_center, max_thumb_center);
		const float progress = (thumb_center - min_thumb_center) / thumb_travel;
		const int max_first_recipe = NUM_RECIPES - CRAFTING_VISIBLE_RECIPES;
		const int next_first_recipe = static_cast<int>(std::round(progress * max_first_recipe));
		if (next_first_recipe != first_visible_recipe)
		{
			first_visible_recipe = next_first_recipe;
			rebuild_crafting_menu();
		}
		return;
	}*/

	// vec2 mouse_world_pos = renderer->screenToWorld(mouse_pos);

	/* UI */
	// Save dialog hover check
	if (renderer->save_dialog != SaveDialogState::None)
	{
		renderer->menu_button_hovered = false;
		renderer->menu_item_hovered = -1;
		renderer->save_dialog_hovered = -1;

		const bool confirmation =
			renderer->save_dialog == SaveDialogState::ChooseTutorial ||
			renderer->save_dialog == SaveDialogState::ConfirmLoad ||
			renderer->save_dialog == SaveDialogState::ConfirmOverwrite ||
			renderer->save_dialog == SaveDialogState::ConfirmSaveAndReturnHome ||
			renderer->save_dialog == SaveDialogState::ConfirmReturnHomeWithoutSave;

		const int button_count = confirmation ? 2 : 1;

		for (int index = 0; index < button_count; ++index)
		{
			if (getSaveDialogButtonRect(index, confirmation).contains(mouse_pos))
			{
				renderer->save_dialog_hovered = index;
				break;
			}
		}

		return;
	}

	// Menu button hover check
	renderer->menu_button_hovered = getMenuButtonRect().contains(mouse_position);
	renderer->mouse_position = mouse_position;

	// Find menu item that is hovered
	if (renderer->menu_open)
	{
		renderer->menu_button_hovered = false;
		renderer->menu_item_hovered = -1;

		for (int index = 0; index < 5; ++index)
		{
			if (getMenuItemRect(index).contains(mouse_pos))
			{
				renderer->menu_item_hovered = index;
				break;
			}
		}

		return;
	}

	if (crafting_open)
	{
		if (crafting_scrollbar_dragging)
		{
			const UIRect view = getCraftingGridViewRect();
			const float max_scroll = getCraftingMaxScroll((int)renderer->crafting_items.size());
			const UIRect track = getScrollbarTrackRect(view);
			const UIRect thumb = getScrollbarThumbRect(view, renderer->crafting_scroll, max_scroll);
			const float travel = track.size.y - thumb.size.y; 
			const float thumb_top = clamp(mouse_position.y - crafting_scrollbar_drag_offset, track.position.y, track.position.y + travel);
			renderer->crafting_scroll = travel > 0.f ? (thumb_top - track.position.y) / travel * max_scroll : 0.f;
		}
		renderer->crafting_hovered_item = -1;
		renderer->crafting_hovered_button = -1;
		for (int i = 0; i < (int)renderer->crafting_items.size(); i++)
		{
			const UIRect cell = getCraftingCellRect(i, renderer->crafting_scroll);
			if (getCraftingGridViewRect().contains(mouse_pos) && cell.contains(mouse_pos))
				renderer->crafting_hovered_item = i;
		}
		if (getCraftingButtonRect().contains(mouse_position))
			renderer->crafting_hovered_button = 0;
		if (getInventoryCloseRect().contains(mouse_position))
			renderer->crafting_hovered_button = 1;
		return;
	}

	// ring stuff
	last_mouse_pos = mouse_position;
	if (ring.open)
	{
		ring.hovered = get_ring_sector(mouse_position);
	}
}

// Garden tile under a world position. Positions past the garden's edge use the closest edge tile.
bool WorldSystem::find_garden_tile_near(vec2 world_pos, Entity &out_tile) const
{
	const vec2 local = world_pos - world_bounds.min;
	const int col = glm::clamp(static_cast<int>(std::floor(local.x / ground_tile_size)), 0, garden_columns - 1);
	const int row = glm::clamp(static_cast<int>(std::floor(local.y / ground_tile_size)), 0, garden_rows - 1);

	const auto it = grass_tile_lookup.find(row * garden_columns + col);
	if (it == grass_tile_lookup.end())
		return false;

	out_tile = it->second;
	return true;
}

void WorldSystem::snap_to_soil_tile(const glm::vec2 &mouse_world_pos)
{
	/* Snap the target position to the center of the selected garden tile */
	has_valid_throwing_target = false;
	float garden_w = garden_columns * ground_tile_size;
	float garden_h = garden_rows * ground_tile_size;
	vec2 soil_origin = world_bounds.min;

	float local_x = mouse_world_pos.x - soil_origin.x;
	float local_y = mouse_world_pos.y - soil_origin.y;
	if (local_x >= 0 && local_x < garden_w && local_y >= 0 && local_y < garden_h)
	{
		is_in_garden = true;
		int col = static_cast<int>(local_x / ground_tile_size);
		int row = static_cast<int>(local_y / ground_tile_size);

		const int key = row * garden_columns + col;
		const auto it = grass_tile_lookup.find(key);

		if (it != grass_tile_lookup.end())
		{
			throwing_target_soil = it->second;
			has_valid_throwing_target = true;
			mouse_aiming_pos = registry.motions.get(throwing_target_soil).position;
		}

		// for (int i = (int)registry.grassTiles.components.size() - 1; i >= 0; --i)
		// {
		// 	GrassTile &tile = registry.grassTiles.components[i];
		// 	if (tile.column == col && tile.row == row)
		// 	{
		// 		throwing_target_soil = registry.grassTiles.entities[i];
		// 		has_valid_throwing_target = true;
		// 		mouse_aiming_pos = registry.motions.get(throwing_target_soil).position;
		// 		break;
		// 	}
		// }

		// mouse_aiming_pos.x = soil_origin.x + (col + 0.5f) * ground_tile_size;
		// mouse_aiming_pos.y = soil_origin.y + (row + 0.5f) * ground_tile_size;
	}
	else
	{
		is_in_garden = false;
	}
}

static float range_ring_radius(int range_tiles)
{
	return (range_tiles + 0.5f) * ground_tile_size;
}

bool WorldSystem::is_within_throw_range()
{
	if (!has_valid_throwing_target)
		return false;

	const Motion &player_motion = registry.motions.get(player);
	const vec2 player_feet_pos = player_motion.position + vec2(0.f, glm::abs(player_motion.scale.y) / 2.f);
	const glm::vec2 &tile_pos = registry.motions.get(throwing_target_soil).position;

	float distance = glm::distance(player_feet_pos, tile_pos);

	if (distance <= range_ring_radius(MAX_THROW_RANGE_TILES))
	{
		return true;
	}

	return false;
}

vec2 WorldSystem::clampTargetToTileRange(vec2 origin, vec2 target, int range_tiles)
{
	const float radius = range_ring_radius(range_tiles) - 1.f;
	const vec2 offset = target - origin;
	if (glm::length(offset) > radius)
		target = origin + glm::normalize(offset) * radius;

	const vec2 target_tile = glm::floor((target - world_bounds.min) / ground_tile_size);
	return world_bounds.min + (target_tile + vec2(0.5f)) * ground_tile_size;
}

void WorldSystem::resolve_throw_target()
{
	if (!has_valid_throwing_target)
		return;
	if (is_within_throw_range())
		return;

	const Motion &player_motion = registry.motions.get(player);
	const vec2 player_feet_pos = player_motion.position + vec2(0.f, glm::abs(player_motion.scale.y) / 2.f);
	const vec2 tile_pos =
		registry.motions.get(throwing_target_soil).position;

	vec2 clamped_pos = clampTargetToTileRange(player_feet_pos, tile_pos, MAX_THROW_RANGE_TILES);

	snap_to_soil_tile(clamped_pos);
}

void WorldSystem::on_mouse_button(int button, int action, int mod)
{
	if (cursors[0] && cursors[1] && cursors[2])
	{
		if (action == GLFW_RELEASE)
			glfwSetCursor(window, cursors[0]);
		else if (button == GLFW_MOUSE_BUTTON_LEFT)
			glfwSetCursor(window, cursors[1]);
		else if (button == GLFW_MOUSE_BUTTON_RIGHT)
			glfwSetCursor(window, cursors[2]);
	}

	if (renderer->options_open)
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
			for (int i = 0; i < 7; i++)
				if (getOptionsButtonRect(i).contains(mouse_pos))
				{
					if (i == 6)
						renderer->options_open = false;
					else
					{
						renderer->options[i] = !renderer->options[i];
						if (i == 5)
							set_fullscreen(renderer->options[5]);
						hud_hotbar = renderer->options[0];
						clear_ring_hud();
						load_cursors();
						Mix_Volume(-1, renderer->options[3] ? 0 : MIX_MAX_VOLUME);
						Mix_Volume(CROW_CHANNEL, renderer->options[3] ? 0 : CROW_VOICE_VOLUME);
						Mix_VolumeMusic(renderer->options[2] ? 0 : (int)(MIX_MAX_VOLUME * MUSIC_VOLUME));
					}
					play_ui_click();
				}
		return;
	}

	if (renderer->evaluation_letter_open)
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT)
		{
			const bool inside = getEvaluationLetterCloseRect().contains(mouse_pos);

			if (action == GLFW_PRESS)
			{
				letter_close_pressed = inside;
			}
			else if (action == GLFW_RELEASE)
			{
				const bool activate = letter_close_pressed && inside;
				letter_close_pressed = false;

				if (activate)
					close_evaluation_letter();
			}
		}

		return;
	}

	if (renderer->score_history_open)
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT)
		{
			const bool inside = getScoreHistoryBackRect().contains(mouse_pos);
			if (action == GLFW_PRESS)
			{
				score_history_back_pressed = inside;
			}
			else if (action == GLFW_RELEASE)
			{
				const bool activate = score_history_back_pressed && inside;
				score_history_back_pressed = false;
				if (activate)
				{
					setMenuOpen(true);
					renderer->home_open = true;
				}
			}
		}
		return;
	}

	// Manual
	if (renderer->manual_open)
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT)
		{
			int hit_item = -1;
			for (int index = 0; index <= MANUAL_BACK_INDEX; ++index)
			{
				if (getManualButtonRect(index).contains(mouse_pos))
				{
					hit_item = index;
					break;
				}
			}

			if (action == GLFW_PRESS)
			{
				manual_item_pressed = hit_item;
			}
			else if (action == GLFW_RELEASE)
			{
				const int pressed_item = manual_item_pressed;
				manual_item_pressed = -1;
				if (pressed_item >= 0 && pressed_item == hit_item)
				{
					if (hit_item == MANUAL_BACK_INDEX)
					{
						const bool return_home = renderer->home_open;
						setMenuOpen(true);
						renderer->home_open = return_home;
					}
					else
						renderer->manual_page = static_cast<ManualPage>(hit_item);
				}
			}
		}
		return;
	}

	// inventory popup: handle its own clicks, nothing reaches the world or the MENU button
		if (renderer->inventory_open)
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE)
			inventory_scrollbar_dragging = false;

		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
		{
			const UIRect view = getInventoryGridViewRect();
			const float max_scroll = getInventoryMaxScroll((int)renderer->inventory_items.size());

			if (max_scroll > 0.f && getScrollbarTrackRect(view).contains(mouse_pos))
			{
				const UIRect thumb = getScrollbarThumbRect(view, renderer->inventory_scroll, max_scroll);
				inventory_scrollbar_drag_offset = thumb.contains(mouse_pos)
													  ? mouse_pos.y - thumb.position.y
													  : thumb.size.y / 2.f;
				inventory_scrollbar_dragging = true;
				on_mouse_move(mouse_pos);
				return;
			}

			if (view.contains(mouse_pos))
			{
				for (int i = 0; i < (int)renderer->inventory_items.size(); i++)
				{
					if (getInventoryScrolledCellRect(i, renderer->inventory_scroll).contains(mouse_pos))
					{
						renderer->inventory_selected = i;
						if (ring_position_of(i) == NO_ITEM_EQUIPPED)
						{
							add_selected_to_ring();
							if (ring_position_of(i) != NO_ITEM_EQUIPPED)
								equip_slot(i);
						}
						else
							remove_selected_from_ring();
						return;
					}
				}
			}

			if (getInventoryCloseRect().contains(mouse_pos))
				close_inventory();
		}
		return;
	}

	// Crafting Menu
	/*if (!renderer->home_open && crafting_open && button == GLFW_MOUSE_BUTTON_LEFT)
	{
		if (action == GLFW_RELEASE && crafting_scrollbar_dragging)
		{
			crafting_scrollbar_dragging = false;
			return;
		}

		if (action == GLFW_PRESS)
		{
			const vec2 center = renderer->getCameraPosition();
			const vec2 click = renderer->screenToWorldFlat(mouse_pos);
			const float track_x = center.x + CRAFTING_SCROLLBAR_X_OFFSET;
			const float track_top = center.y - CRAFTING_SCROLLBAR_HEIGHT / 2.f;
			const float track_bottom = center.y + CRAFTING_SCROLLBAR_HEIGHT / 2.f;
			if (std::abs(click.x - track_x) <= CRAFTING_SCROLLBAR_WIDTH / 2.f &&
				click.y >= track_top && click.y <= track_bottom)
			{
				const float thumb_height = CRAFTING_SCROLLBAR_HEIGHT * CRAFTING_VISIBLE_RECIPES / NUM_RECIPES;
				const float thumb_travel = CRAFTING_SCROLLBAR_HEIGHT - thumb_height;
				const int max_first_recipe = NUM_RECIPES - CRAFTING_VISIBLE_RECIPES;
				const float scroll_progress = max_first_recipe > 0
												  ? static_cast<float>(first_visible_recipe) / max_first_recipe
												  : 0.f;
				const float thumb_center = track_top + thumb_height / 2.f + scroll_progress * thumb_travel;
				if (std::abs(click.y - thumb_center) <= thumb_height / 2.f)
				{
					crafting_scrollbar_drag_offset = click.y - thumb_center;
				}
				else
				{
					const float min_thumb_center = track_top + thumb_height / 2.f;
					const float target_center = glm::clamp(click.y, min_thumb_center, min_thumb_center + thumb_travel);
					const float progress = (target_center - min_thumb_center) / thumb_travel;
					first_visible_recipe = static_cast<int>(std::round(progress * max_first_recipe));
					crafting_scrollbar_drag_offset = 0.f;
					rebuild_crafting_menu();
				}
				crafting_scrollbar_dragging = true;
				return;
			}
		}
	}*/

	/* UI */
	// Handle the dialog before the menu underneath
	if (renderer->save_dialog != SaveDialogState::None)
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT)
		{
			const bool confirmation =
				renderer->save_dialog == SaveDialogState::ChooseTutorial ||
				renderer->save_dialog == SaveDialogState::ConfirmLoad ||
				renderer->save_dialog == SaveDialogState::ConfirmOverwrite ||
				renderer->save_dialog == SaveDialogState::ConfirmSaveAndReturnHome ||
				renderer->save_dialog == SaveDialogState::ConfirmReturnHomeWithoutSave;

			const int button_count = confirmation ? 2 : 1;
			int hit_button = -1;

			for (int index = 0; index < button_count; ++index)
			{
				if (getSaveDialogButtonRect(index, confirmation).contains(mouse_pos))
				{
					hit_button = index;
					break;
				}
			}

			if (action == GLFW_PRESS)
			{
				save_dialog_pressed = hit_button;
			}
			else if (action == GLFW_RELEASE)
			{
				const int pressed_button = save_dialog_pressed;
				save_dialog_pressed = -1;

				// Only activate when pressed and released on the same button
				if (pressed_button >= 0 && pressed_button == hit_button)
				{
					handle_save_dialog_button(pressed_button);
				}
			}
		}

		// Block every mouse button from reaching the menu or game
		return;
	}

	// Home Buttons
	if (renderer->home_open)
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT)
		{
			int hit_item = -1;
			for (int index = 0; index < 6; ++index)
			{
				if (getHomeButtonRect(index).contains(mouse_pos))
				{
					hit_item = index;
					break;
				}
			}
			if (action == GLFW_PRESS)
			{
				home_item_pressed = hit_item;
			}
			else if (action == GLFW_RELEASE)
			{
				const int pressed_item = home_item_pressed;
				home_item_pressed = -1;

				if (pressed_item >= 0 && pressed_item == hit_item)
				{
					if (hit_item != 5) // no sound for QUIT
						play_ui_click();
					if (hit_item == 0)
					{
						open_save_dialog(SaveDialogState::ChooseTutorial);
					}
					else if (hit_item == 1)
					{
						// Load
						open_save_dialog(SaveDialogState::ConfirmLoad);
					}
					else if (hit_item == 2)
					{
						// Score History
						std::vector<ScoreSaveData> scores;
						std::string error;
						std::string saved_run_id;
						std::error_code save_error;
						const bool save_exists = std::filesystem::exists(SAVE_PATH, save_error);
						renderer->score_history_ratings.fill(0);
						renderer->score_history_grade.clear();
						renderer->score_history_text.clear();

						if (save_error)
						{
							renderer->score_history_text = "Could not read saved game";
							std::cerr << "[ERROR] Save lookup: " << save_error.message() << '\n';
						}
						else if (!save_exists)
						{
							renderer->score_history_text = "No saved game yet";
						}
						else if (!SaveSystem::readSavedRunId(SAVE_PATH, saved_run_id, error))
						{
							renderer->score_history_text = "Could not read saved game";
							std::cerr << "[ERROR] Saved game identity: " << error << '\n';
						}
						else if (saved_run_id.empty())
						{
							renderer->score_history_text = "No linked evaluation for this saved game";
						}
						else if (!SaveSystem::loadScore(scores, SCORE_PATH, error))
						{
							renderer->score_history_text = "Could not load scores";
							std::cerr << "[ERROR] Score load: " << error << '\n';
						}
						else
						{
							const CrowEvaluationResult *latest = nullptr;

							for (const ScoreSaveData &score : scores)
							{
								if (score.run_id == saved_run_id && score.evaluation &&
									(!latest || score.evaluation->scheduled_day > latest->scheduled_day))
									latest = &*score.evaluation;
							}

							if (latest)
							{
								renderer->score_history_ratings = {
									latest->flower_rating, latest->element_variety_rating,
									latest->decoration_rating, latest->decoration_variety_rating};
								renderer->score_history_grade = latest->grade;
								renderer->score_history_text = "DAY " + std::to_string(static_cast<long long>(latest->scheduled_day) + 1);
							}
							else
							{
								renderer->score_history_text = "No evaluations for this saved game yet";
							}
						}

						renderer->score_history_open = true;
						score_history_back_pressed = false;
					}
					else if (hit_item == 3)
					{
						// Manual overlays Home and returns here when closed.
						renderer->manual_page = ManualPage::GettingStarted;
						renderer->manual_open = true;
						manual_item_pressed = -1;
					}
					else if (hit_item == 4)
					{
						renderer->options_open = true;
					}
					else if (hit_item == 5)
					{
						// Quit
						glfwSetWindowShouldClose(window, GLFW_TRUE);
					}
				}
			}
		}
		return;
	}

	// Menu Panel Click
	if (renderer->menu_open)
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT)
		{
			int hit_item = -1;

			// Find clicked menu panel button
			for (int index = 0; index < 5; ++index)
			{
				if (getMenuItemRect(index).contains(mouse_pos))
				{
					hit_item = index;
					break;
				}
			}

			if (action == GLFW_PRESS)
			{
				menu_item_pressed = hit_item;
			}
			else if (action == GLFW_RELEASE)
			{
				const int pressed_item = menu_item_pressed;
				menu_item_pressed = -1;

				// Only clicked when relased at the same item
				if (pressed_item >= 0 && pressed_item == hit_item)
				{
					if (hit_item != 0) // no click sound for Resume
						play_ui_click();
					if (hit_item == 0)
					{
						// Resume
						Mix_PlayChannel(-1, menu_close_sound, 0);
						setMenuOpen(false);
					}

					if (hit_item == 1)
					{
						renderer->manual_page = ManualPage::GettingStarted;
						renderer->manual_open = true;
						manual_item_pressed = -1;
						renderer->menu_item_hovered = -1;
					}

					if (hit_item == 2)
					{
						if (tutorial.is_active())
						{
							open_save_dialog(SaveDialogState::LoadUnavailableInTutorial);
							return;
						}

						// Ask before replacing the current game
						open_save_dialog(SaveDialogState::ConfirmLoad);
					}

					if (hit_item == 3)
					{
						if (tutorial.is_active())
						{
							open_save_dialog(SaveDialogState::SaveUnavailableInTutorial);
							return;
						}

						std::error_code error;
						const bool save_exists = std::filesystem::exists(SAVE_PATH, error);

						if (error)
						{
							std::cerr << "[ERROR] Could not check save file: " << error.message() << '\n';
							open_save_dialog(SaveDialogState::SaveFailed);
						}
						else if (save_exists)
						{
							open_save_dialog(SaveDialogState::ConfirmOverwrite);
						}
						else
						{
							save_game_from_menu();
						}
					}

					if (hit_item == 4)
					{
						open_save_dialog(tutorial.is_active()
											 ? SaveDialogState::ConfirmReturnHomeWithoutSave
											 : SaveDialogState::ConfirmSaveAndReturnHome);
					}
				}
			}
		}

		return;
	}

	// Menu Click
	if (button == GLFW_MOUSE_BUTTON_LEFT)
	{
		const bool inside = getMenuButtonRect().contains(mouse_pos) && renderer->fade_alpha <= 0.f;

		if (action == GLFW_PRESS && inside)
		{
			menu_button_pressed = true;
			return;
		}

		if (action == GLFW_RELEASE && menu_button_pressed)
		{
			menu_button_pressed = false;

			if (inside)
			{
				std::cout << "[UI] Menu clicked\n";
				Mix_PlayChannel(-1, menu_open_sound, 0);
				setMenuOpen(true);
			}

			return;
		}
	}

	if (world_mode == WorldMode::TUTORIAL && button == GLFW_MOUSE_BUTTON_LEFT &&
		getTutorialSkipRect().contains(mouse_pos) && renderer->fade_alpha <= 0.f)
	{
		if (action == GLFW_RELEASE)
			skip_tutorial();
		return;
	}

	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
		dialogue_click_started = cutscene.input_locked(); // remember if this click began during dialogue

	if (cutscene.input_locked())
	{
		const bool click_was_ours = dialogue_click_started;
		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE)
			dialogue_click_started = false;
		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE && click_was_ours && !cutscene.current_text().empty())
		{
			if (getCrowDialogueSkipRect().contains(mouse_pos)){
				if (renderer->show_crow_dialogue_skip)
					cutscene.skip_dialogue();
			}
			else {
				renderer->setCrowDialogueText(cutscene.current_text());
				if (!renderer->advanceCrowDialoguePage())
					cutscene.click(); // Advance SAY only after its last page
			}
		}
		return;
	}

	// while the crafting menu is open, clicks only go to its buttons
	if (crafting_open)
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE)
			crafting_scrollbar_dragging = false;

		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
		{
			//click the track to jump 
			const UIRect view = getCraftingGridViewRect();
			const float max_scroll = getCraftingMaxScroll((int)renderer->crafting_items.size());
			if (max_scroll > 0.f && getScrollbarTrackRect(view).contains(mouse_pos))
			{
				const UIRect thumb = getScrollbarThumbRect(view, renderer->crafting_scroll, max_scroll);
				if (thumb.contains(mouse_pos))
					crafting_scrollbar_drag_offset = mouse_pos.y - thumb.position.y; 
				else
					crafting_scrollbar_drag_offset = thumb.size.y / 2.f; 
				crafting_scrollbar_dragging = true;
				on_mouse_move(mouse_pos); 
				return;
			}

			for (int i = 0; i < (int)renderer->crafting_items.size(); i++)
			{
				const UIRect cell = getCraftingCellRect(i, renderer->crafting_scroll);
				if (getCraftingGridViewRect().contains(mouse_pos) && cell.contains(mouse_pos))
				{
					renderer->crafting_selected = i;
					return;
				}
			}

			if (getInventoryCloseRect().contains(mouse_pos))
				close_crafting();
			else if (getCraftingButtonRect().contains(mouse_pos) && renderer->crafting_selected >= 0)
				craft(crafting_recipe_ids[renderer->crafting_selected]);
		}
		return;
	}

	if (ring.open)
	{
		return;
	}

	// clicking a ring slot equips that item (the INV slot opens the inventory), same as pressing its key
	if (button == GLFW_MOUSE_BUTTON_LEFT)
	{
		const int position = get_hud_slot(mouse_pos);
		if (position != NO_ITEM_EQUIPPED)
		{
			if (action == GLFW_PRESS)
			{
				wake_ring_hud();
				if (position == RING_INVENTORY_SLOT)
					open_inventory();
				else if (ring.loadout[position] != NO_ITEM_EQUIPPED)
					equip_slot(ring.loadout[position]);
			}
			return; // the click was on the ring, so it doesn't also throw or place something
		}
	}

	// right click for ai interaction and gates
	if (button == GLFW_MOUSE_BUTTON_RIGHT)
	{
		if (action == GLFW_PRESS)
		{
			shooCreature();
			feedCreature(button, action);

			for (Entity decoration : registry.placedDecorations.entities)
			{
				if (registry.placedDecorations.get(decoration).type == DecorationType::FENCE_GATE &&
					is_mouse_over(decoration) &&
					physics_system->isWithinInteractionRange(player, decoration))
				{
					decoration_system.toggleFenceGate(decoration);
					return;
				}
			}
		}
	}

	if (tutorial.altar && button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
	{
		const bool clicked_centre = glm::distance(renderer->screenToWorld(mouse_pos), tutorial.altar_pos) <= tutorial.ALTAR_RADIUS;
		const Motion &pm = registry.motions.get(player);
		const vec2 feet = pm.position + vec2(0.f, std::abs(pm.scale.y) / 2.f);
		const bool player_close = glm::distance(feet, tutorial.altar_pos) <= tutorial.ALTAR_RADIUS + 0.5f * ground_tile_size;
		if (clicked_centre && player_close)
		{
			open_crafting();
			return; // this click is used up
		}
	}

	if (world_mode == WorldMode::GAME && button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
	{
		for (int b = 1; b < (int)Biome::COUNT; b++)
		{
			if (is_biome_locked((Biome)b) && renderer->biome_lock_hit(b, mouse_pos))
			{
				try_unlock_biome((Biome)b);
				return;
			}
		}
	}

	const std::optional<DecorationType> selected_decoration = getSelectedDecorationType();
	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
	{
		// open the crafting menu if the player is close to a crafting table
		for (Entity table : registry.craftingTables.entities)
		{
			Motion &table_motion = registry.motions.get(table);
			vec2 distance = glm::abs(renderer->screenToWorld(mouse_pos) - (table_motion.position + table_motion.sprite_offset));
			vec2 half_size = glm::abs(table_motion.scale) / 2.f;
			if (physics_system->isWithinInteractionRange(player, table) && distance.x <= half_size.x && distance.y <= half_size.y)
			{
				open_crafting();
				return; // this click is used up, don't also shoo or pick something up
			}
		}

		if (!(selected_decoration &&
			  isHoveringOverPicnicPair(*selected_decoration)) &&
			pickUpObject())
		{
			return;
		}
	}

	if (selected_decoration &&
		decoration_system.isLinePlaceable(*selected_decoration))
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE &&
			decoration_system.isLinePlacementDragging())
		{
			if (is_in_garden && ring.slots[ring.held].count > 0)
			{
				vec2 player_feet = registry.motions.get(player).position;
				player_feet.y += glm::abs(registry.motions.get(player).scale.y) / 2.f;
				const vec2 target = renderer->screenToWorld(mouse_pos);
				const vec2 clamped_target = clampTargetToTileRange(
					player_feet, target, MAX_OBSTACLE_PLACEMENT_RANGE_TILES);
				const std::vector<vec2> positions = decoration_system.getLinePositions(
					ring.slots[ring.held].count, target, clamped_target);
				InventorySlot &slot = ring.slots[ring.held];
				const int placed = decoration_system.placeLine(
					renderer, *selected_decoration, positions, slot.count,
					[this, placing_type = *selected_decoration](vec2 position, vec2 size)
					{
						return canPlaceObstacle(position, size, std::nullopt, 0, placing_type);
					});
				slot.count -= placed;
				if (placed > 0)
					play_build_sound();
				if (slot.count == 0)
					ring.held = NO_ITEM_EQUIPPED;
			}
			decoration_system.endLinePlacement();
			return;
		}

		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS && is_in_garden)
		{
			if (pickUpObject())
				return;

			if (ring.slots[ring.held].count <= 0)
				return;

			vec2 player_feet = registry.motions.get(player).position;
			player_feet.y += glm::abs(registry.motions.get(player).scale.y) / 2.f;
			const vec2 start_position = clampTargetToTileRange(
				player_feet, mouse_aiming_pos, MAX_OBSTACLE_PLACEMENT_RANGE_TILES);
			const ivec2 start_tile = ivec2(glm::floor(
				(start_position - world_bounds.min) / ground_tile_size));
			decoration_system.beginLinePlacement(start_tile);
		}
		return;
	}

	if (selected_decoration == DecorationType::TORCH && held_torch.has_value() &&
		button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
	{
		vec2 position = mouse_aiming_pos;
		calculatePlacementPosition(position, MAX_OBSTACLE_PLACEMENT_RANGE_TILES);
		InventorySlot &slot = ring.slots[ring.held];
		const Element element = registry.torches.get(held_torch.value()).element;
		const bool placed = is_in_garden && slot.count > 0 && decoration_system.placeTorch(renderer, position, element, held_torch, has_valid_throwing_target, [this](vec2 obstacle_position, vec2 size)
																						   { return canPlaceObstacle(obstacle_position, size, std::nullopt, 0); });
		if (placed)
		{
			play_sound(torch_light_sound);
			--slot.count;
			if (slot.count == 0)
			{
				empty_hands();
				ring.held = NO_ITEM_EQUIPPED;
			}
		}
		return;
	}

	if (selected_decoration &&
		decoration_system.isSinglePlaceable(*selected_decoration) &&
		button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
	{
		if (!isHoveringOverPicnicPair(*selected_decoration) && pickUpObject())
			return;

		vec2 position = mouse_aiming_pos;
		calculatePlacementPosition(position, MAX_OBSTACLE_PLACEMENT_RANGE_TILES);
		InventorySlot &slot = ring.slots[ring.held];
		const bool placed = is_in_garden && slot.count > 0 &&
							decoration_system.placeSingle(
								renderer, *selected_decoration, position,
								[this, placing_type = *selected_decoration](vec2 obstacle_position, vec2 size)
								{
									return canPlaceObstacle(obstacle_position, size, std::nullopt, 0, placing_type);
								});
		if (placed)
		{
			if (*selected_decoration == DecorationType::FENCE_GATE)
				play_build_sound();
			--slot.count;
			if (slot.count == 0)
				ring.held = NO_ITEM_EQUIPPED;
		}
		return;
	}

	// Put down the held rock.
	if (is_holding_object && button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS && registry.objects.has(held_object))
	{
		placeHoldingObject(mouse_aiming_pos);
		return;
	}

	/* seed planting -> sprouts */
	if (is_holding_object && registry.seeds.has(held_object))
	{
		/* Testing: number of flowers before: */
		// int flowers_before = registry.flowers.entities.size();

		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE && is_in_garden)
		{
			placeHoldingObject(mouse_aiming_pos);
		}
		return;
	}

	if (is_holding_object && !registry.potions.has(held_object))
	{
		return;
	}

	/* Potion Throwing */
	if (button != GLFW_MOUSE_BUTTON_LEFT)
		return;

	Potion &potion = registry.potions.get(throwing_potion);

	if (potion.is_flying || ring.open || !holding_usable(false))
		return;

	if (is_aiming && action == GLFW_PRESS && is_in_garden && has_valid_throwing_target)
	{
		const InventorySlot &slot = ring.slots[ring.held];

		potion.target_element = get_potion_element(slot.type);
		potion.destroys_obstacles = slot.type == ItemType::POTION_5;
		potion.destroys_flowers = slot.type == ItemType::POTION_6;

		// wind blows the potion downwind of where it was aimed: it lands (and splashes) on another tile
		vec2 wind_offset;
		const Entity landing_soil = wind_landing(wind_offset);

		// rain makes the potion splatter: the tiles around the centre are random (see PotionSystem::find_splatter_soils)
		potion.splatters = particle_system->is_raining();

		potion.target_soil = landing_soil;
		potion_system->launchPotion(throwing_potion, mouse_aiming_pos, wind_offset);
		play_throw_sound();
		is_holding_object = false;
		registry.sortFollows.remove(held_object);

		// Potion& potion = registry.potions.get(throwing_potion);

		use_held_item();
	}
}

/* Shoo a creature the mouse is on, if the player is close enough */
bool WorldSystem::shooCreature()
{
	if (!is_in_garden)
	{
		return false;
	}

	for (Entity creature : registry.shooables.entities)
	{
		if (is_mouse_over(creature))
		{
			if (physics_system->isWithinInteractionRange(player, creature))
			{
				registry.shooables.get(creature).shooed = true;
				is_aiming = false;
				EaterState state = registry.plantEaters.get(creature).state;
				if (state == EaterState::EVALUATING || state == EaterState::MOVING || state == EaterState::EATING)
				{
					if (registry.plantEaters.get(creature).drains)
						play_random(drainer_shoo_sounds);
					else
						play_random(slime_shoo_sounds);
				}
			}
			return true;
		}
	}
	return false;
}

bool WorldSystem::feedCreature(int button, int action)
{
	Entity target;
	if (!findFeedTarget(target))
		return false;

	if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS &&
		physics_system->isWithinInteractionRange(player, target) && holding_usable(true))
	{
		registry.feedables.get(target).fed = true;
		use_held_item();

		if (!holding_usable(true))
		{
			empty_hands();
		}
	}
	return false;
}

bool WorldSystem::findFeedTarget(Entity &target)
{
	for (Entity creature : registry.feedables.entities)
	{
		Motion &creature_motion = registry.motions.get(creature);
		vec2 distance = glm::abs(renderer->screenToWorld(mouse_pos) - creature_motion.position);
		vec2 half_size = glm::abs(creature_motion.scale) / 2.f;
		if (distance.x <= half_size.x && distance.y <= half_size.y)
		{
			target = creature;
			return true;
		}
	}
	return false;
}

void WorldSystem::collectSeed(float elapsed_ms)
{
	const vec2 player_position = registry.motions.get(player).position;

	std::vector<Entity> collected_seeds;

	// by index: the seed and its entity come straight from the arrays (no hash lookup per seed)
	for (size_t i = 0; i < registry.seeds.size(); i++)
	{
		const Entity seed = registry.seeds.entities[i];
		Seed &cur_seed = registry.seeds.components[i];

		if (is_holding_object && held_object == seed)
		{
			continue;
		}

		if (cur_seed.pickup_delay_ms > 0.f)
		{
			cur_seed.pickup_delay_ms = std::max(0.f, cur_seed.pickup_delay_ms - elapsed_ms);
			continue;
		}

		Motion &seed_motion = registry.motions.get(seed);
		vec2 direction = player_position - seed_motion.position;
		float distance = glm::length(direction);

		// far from the player and not already flying to them: nothing to do (almost every seed stops here)
		if (!cur_seed.collecting && distance > 1.5f * ground_tile_size)
		{
			continue;
		}

		// Spawn and collection timers can start on different frames. Let the arc
		// finish before magnet collection starts writing this seed's position.
		if (cur_seed.is_harvested && bezier_system.get_active_endpoint(seed))
			continue;

		// trigger distance
		if (!cur_seed.collecting)
		{
			// Check if any rock is covering the seed
			bool covered_by_rock = false;
			for (Entity rock : registry.rocks.entities)
			{
				if (!registry.solids.has(rock))
				{
					continue;
				}

				if (registry.motions.get(rock).position == seed_motion.position)
				{
					covered_by_rock = true;
					break;
				}
			}
			if (covered_by_rock)
			{
				continue;
			}

			cur_seed.collecting = true;
			registry.renderRequests.get(seed).layer = RENDER_LAYER::OVERLAY;
		}

		// collecting seed movement speed
		float movement = 300.f * elapsed_ms / 1000.f;
		if (distance > movement)
		{
			seed_motion.position += direction / distance * movement;
			continue;
		}

		for (InventorySlot &slot : ring.slots)
		{
			if (get_item_def(slot.type).texture == registry.renderRequests.get(seed).used_texture)
			{
				slot.count += cur_seed.amount;
				play_item_pickup_sound();

				// Check the player harvesting successfully in tutorial
				if (tutorial.is_active() && cur_seed.is_harvested && cur_seed.source_flower == tutorial.planted_seed)
				{
					tutorial.harvested = true;
				}
				collected_seeds.push_back(seed);
				break;
			}
		}
	}

	for (Entity seed : collected_seeds)
	{
		registry.remove_all_components_of(seed);
	}
}

void WorldSystem::collectMaterial(float elapsed_ms)
{
	Motion &player_motion = registry.motions.get(player);
	const vec2 player_position = player_motion.position;
	std::vector<Entity> collected_materials;

	for (Entity material : registry.materials.entities)
	{
		Material &cur_material = registry.materials.get(material);
		if (cur_material.pickup_delay_ms > 0.f)
		{
			cur_material.pickup_delay_ms -= elapsed_ms;
			continue;
		}

		Motion &material_motion = registry.motions.get(material);
		const vec2 direction = player_position - material_motion.position;
		const float distance = glm::length(direction);

		if (!cur_material.collecting)
		{
			if (distance > 1.5f * ground_tile_size)
				continue;

			cur_material.collecting = true;
		}

		const float movement = 300.f * elapsed_ms / 1000.f;
		if (distance > movement)
		{
			material_motion.position += direction / distance * movement;
			continue;
		}

		material_counts[static_cast<size_t>(cur_material.type)] += cur_material.amount;
		play_item_pickup_sound();
		collected_materials.push_back(material);
	}

	for (Entity material : collected_materials)
		registry.remove_all_components_of(material);
}

/*Pick up an obstacle/decoration*/
bool WorldSystem::pickUpObject()
{
	if (is_holding_object || !is_in_garden)
	{
		return false;
	}

	for (Entity decoration : registry.placedDecorations.entities)
	{
		const DecorationType type = registry.placedDecorations.get(decoration).type;
		if (type == DecorationType::TORCH)
			continue;

		if (!is_mouse_over(decoration))
			continue;

		if (physics_system->isWithinInteractionRange(player, decoration))
		{
			const std::optional<ItemType> item_type = item_type_for_decoration(type);
			if (!item_type)
				continue;
			for (InventorySlot &slot : ring.slots)
			{
				if (slot.type == item_type.value())
				{
					++slot.count;
					play_item_pickup_sound();
					registry.remove_all_components_of(decoration);
					decoration_system.refreshConnections();
					is_aiming = false;
					return true;
				}
			}
		}
		return true;
	}

	for (Entity obstacle : registry.objects.entities)
	{
		if (is_in_garden && is_mouse_over(obstacle) && registry.objects.get(obstacle).can_pickup)
		{
			if (physics_system->isWithinInteractionRange(player, obstacle))
			{
				holdObject(obstacle);
				is_aiming = false;
			}
			return true;
		}
	}

	for (Entity torch : registry.torches.entities)
	{
		// Torch light entities have a large hitbox, but are not inventory items.
		if (registry.renderRequests.get(torch).used_effect == EFFECT_ASSET_ID::TORCH)
			continue;

		if (is_mouse_over(torch))
		{
			if (physics_system->isWithinInteractionRange(player, torch))
			{
				// Add the torch to its matching inventory slot.
				for (InventorySlot &slot : ring.slots)
				{
					if (get_item_def(slot.type).texture == registry.renderRequests.get(torch).used_texture)
					{
						const vec2 torch_position = registry.motions.get(torch).position;
						const Element element = registry.torches.get(torch).element;
						std::optional<Entity> torch_glow;
						for (Entity candidate : registry.torches.entities)
						{
							if (registry.renderRequests.get(candidate).used_effect == EFFECT_ASSET_ID::TORCH &&
								registry.torches.get(candidate).element == element &&
								glm::distance(registry.motions.get(candidate).position, torch_position) <= 1.f)
							{
								torch_glow = candidate;
								break;
							}
						}

						slot.count++;
						play_item_pickup_sound();
						registry.remove_all_components_of(torch);
						if (torch_glow.has_value())
							registry.remove_all_components_of(torch_glow.value());
						is_aiming = false;
						return true;
					}
				}
			}
			return true;
		}
	}

	// for (Entity flower : registry.flowers.entities)
	// {
	// 	if (is_mouse_over(flower) && physics_system->isWithinInteractionRange(player, flower))
	// 	{
	// 		holdObject(flower);
	// 		is_aiming = false;
	// 		return true;
	// 	}
	// }

	return false;
}

bool WorldSystem::findPickupTarget(Entity &out)
{
	for (Entity obstacle : registry.objects.entities)
	{
		if (is_mouse_over(obstacle) && registry.objects.get(obstacle).can_pickup)
		{
			out = obstacle;
			return true;
		}
	}

	for (Entity torch : registry.torches.entities)
	{
		const RenderRequest &render_request = registry.renderRequests.get(torch);
		if (render_request.used_effect == EFFECT_ASSET_ID::TORCH ||
			render_request.layer != RENDER_LAYER::WORLD ||
			(held_torch.has_value() && torch == held_torch.value()))
		{
			continue;
		}

		if (is_mouse_over(torch))
		{
			out = torch;
			return true;
		}
	}

	return false;
}

/* */
void WorldSystem::holdObject(Entity object)
{
	if (is_holding_object || !registry.motions.has(object))
	{
		return;
	}

	held_object = object;
	is_holding_object = true;
	registry.solids.remove(object);
	float h = HELD_ITEM_HEIGHT;
	if (registry.seeds.has(object))
		h -= (POTION_BB_HEIGHT - std::abs(registry.motions.get(object).scale.y)) / 2.f;
	registry.heights.get(held_object).h = h;
	registry.heights.get(held_object).h = h;
	held_item_base_h = h;
	registry.sortFollows.remove(object);
	registry.sortFollows.emplace(object, SortFollow{player, 0.1f});

	// // Stop growing the flower
	// if (registry.flowers.has(object))
	// {
	// 	registry.flowers.get(object).growth_paused = true;
	// }

	// std::cout << "Holding objec? " << is_holding_object << std::endl;
}

/* Check and place the held rock, flower, or seeds. */
void WorldSystem::placeHoldingObject(vec2 position)
{
	if (!is_holding_object || !is_in_garden)
	{
		return;
	}

	if (registry.objects.has(held_object))
	{
		calculatePlacementPosition(position, MAX_OBSTACLE_PLACEMENT_RANGE_TILES);

		if (!canPlaceObstacle(
				position,
				registry.colliders.get(held_object).size,
				held_object))
		{
			return;
		}

		if (registry.objects.get(held_object).solid)
			registry.solids.emplace(held_object);
	}
	else if (registry.seeds.has(held_object))
	{
		calculatePlacementPosition(position, MAX_SEED_PLACEMENT_RANGE_TILES);

		if (!canPlantAt(position))
		{
			return;
		}

		plantSeed(position);
		return;
	}
	else
	{
		return;
	}

	registry.motions.get(held_object).position = position;
	registry.heights.get(held_object).h = 0;
	registry.sortFollows.remove(held_object);
	registry.renderRequests.get(held_object).layer = RENDER_LAYER::WORLD;

	// Resume growing the flower
	// if (registry.flowers.has(held_object))
	// {
	// 	registry.flowers.get(held_object).growth_paused = false;
	// }
	is_holding_object = false;
}

bool WorldSystem::canPlantAt(glm::vec2 &position)
{
	// Flowers and seeds need an empty, plantable tile near the player.
	const vec2 local = position - world_bounds.min;

	if (!(local.x >= 0 &&
		  local.x < garden_columns * ground_tile_size &&
		  local.y >= 0 &&
		  local.y < garden_rows * ground_tile_size))
	{
		return false;
	}

	const int col = static_cast<int>(local.x / ground_tile_size);
	const int row = static_cast<int>(local.y / ground_tile_size);

	const auto it = grass_tile_lookup.find(row * garden_columns + col);
	if (it == grass_tile_lookup.end())
	{
		return false;
	}

	// Plantable Check
	const Entity grass = it->second;

	if (!registry.grassTiles.get(grass).plantable)
	{
		return false;
	}

	for (const auto &plot : tutorial.tutorial_plots)
	{
		const bool same_tile = glm::distance(plot.position, position) < 0.5f * ground_tile_size;
		if (same_tile && ring.held != NO_ITEM_EQUIPPED &&
			get_seed_element(ring.slots[ring.held].type) != plot.element)
			return false;
	}

	// If flower already exists
	for (Entity flower : registry.flowers.entities)
	{
		if (flower != held_object && registry.motions.get(flower).position == position)
		{
			return false;
		}
	}

	// Colliders check
	const vec2 seed_half_size = vec2(ground_tile_size / 2.f);

	auto overlaps_seed_tile = [&](Entity obstacle) -> bool
	{
		const Motion &motion = registry.motions.get(obstacle);
		const auto &collider = registry.colliders.get(obstacle);

		const vec2 obstacle_center = motion.position + collider.offset;
		const vec2 distance = glm::abs(position - obstacle_center);
		const vec2 combined_half_size = seed_half_size + collider.size / 2.f;

		return distance.x < combined_half_size.x &&
			   distance.y < combined_half_size.y;
	};

	for (Entity rock : registry.rocks.entities)
	{
		if (overlaps_seed_tile(rock))
		{
			return false;
		}
	}

	for (Entity table : registry.craftingTables.entities)
	{
		if (overlaps_seed_tile(table))
		{
			return false;
		}
	}

	return true;
}

bool WorldSystem::canPlaceSeed(vec2 position)
{
	const ivec2 tile = ivec2(glm::floor(position / ground_tile_size));

	// 2 tiles away from every object
	for (Entity object : registry.objects.entities)
	{
		const ivec2 object_tile = ivec2(glm::floor(registry.motions.get(object).position / ground_tile_size));
		if (abs(object_tile.x - tile.x) <= 1 && abs(object_tile.y - tile.y) <= 1)
			return false;
	}

	return canPlaceObstacle(position, vec2(ground_tile_size * 0.5f), std::nullopt, 0);
}

bool WorldSystem::isHoveringOverPicnicPair(DecorationType type)
{
	for (Entity decoration : registry.placedDecorations.entities)
	{
		if (is_picnic_decoration_pair(
				type, registry.placedDecorations.get(decoration).type) &&
			is_mouse_over(decoration))
		{
			return true;
		}
	}

	return false;
}

bool WorldSystem::canPlaceObstacle(
	glm::vec2 &position,
	vec2 obstacle_size,
	std::optional<Entity> ignored_obstacle,
	int tile_margin,
	std::optional<DecorationType> deco_type)
{
	vec2 half_size = obstacle_size / 2.f;

	if (world_mode == WorldMode::GAME && is_biome_locked_at(position))
		return false;

	// Should be within the world
	if (position.x - half_size.x < world_bounds.min.x ||
		position.x + half_size.x > world_bounds.max.x ||
		position.y - half_size.y < world_bounds.min.y ||
		position.y + half_size.y > world_bounds.max.y)
	{
		return false;
	}

	// Wood paths and picnic blankets can go under the player
	const bool ignores_player = (deco_type == DecorationType::WOOD_PATH || deco_type == DecorationType::PICNIC_BLANKET);

	// Should not be placed where player is at
	if (!ignores_player)
	{
		const Motion &player_motion = registry.motions.get(player);
		const vec2 player_half_size = glm::abs(player_motion.scale) / 2.f;
		const vec2 player_distance = glm::abs(player_motion.position - position);
		const vec2 combined_half_size = half_size + player_half_size;

		if (player_distance.x < combined_half_size.x && player_distance.y < combined_half_size.y)
		{
			return false;
		}
	}

	const vec2 local = position;
	const int center_column = static_cast<int>(local.x / ground_tile_size);
	const int center_row = static_cast<int>(local.y / ground_tile_size);

	for (int i = -tile_margin; i <= tile_margin; i++)
	{
		for (int j = -tile_margin; j <= tile_margin; j++)
		{
			vec2 check_position = position + vec2(i, j) * ground_tile_size;

			const int column = center_column + i;
			const int row = center_row + j;
			if (column < 0 || column >= garden_columns || row < 0 || row >= garden_rows)
			{
				return false;
			}

			const auto tile = grass_tile_lookup.find(row * garden_columns + column);
			if (tile == grass_tile_lookup.end() || !registry.grassTiles.get(tile->second).plantable)
			{
				return false;
			}

			for (Entity flower : registry.flowers.entities)
			{
				if (registry.motions.get(flower).position == check_position)
				{
					return false;
				}
			}

			for (Entity seed : registry.seeds.entities)
			{
				if (registry.motions.get(seed).position == check_position)
				{
					return false;
				}
			}
		}
	}
	for (Entity obstacle : registry.objects.entities)
	{
		if (ignored_obstacle && obstacle == *ignored_obstacle)
		{
			continue;
		}
		// check if the obstacle and ignored obstacle are picnic blanket and basket
		if (deco_type && registry.placedDecorations.has(obstacle))
		{
			if (deco_type == DecorationType::PICNIC_BLANKET &&
				registry.placedDecorations.get(obstacle).type == DecorationType::PICNIC_BASKET)
			{
				continue;
			}
			if (deco_type == DecorationType::PICNIC_BASKET &&
				registry.placedDecorations.get(obstacle).type == DecorationType::PICNIC_BLANKET)
			{
				continue;
			}
		}


		const Collider &collider = registry.colliders.get(obstacle);
		vec2 distance = glm::abs(registry.motions.get(obstacle).position + collider.offset - position); // from its collision box
		vec2 combined_half_size = half_size + collider.size / 2.f;
		if (distance.x < combined_half_size.x && distance.y < combined_half_size.y)
		{
			return false;
		}
	}

	for (Entity ai : registry.plantEaters.entities)
	{
		Motion &ai_motion = registry.motions.get(ai);
		vec2 distance = glm::abs(ai_motion.position - position);
		vec2 combined_half_size = half_size + glm::abs(ai_motion.scale) / 2.f;
		if (distance.x < combined_half_size.x && distance.y < combined_half_size.y)
		{
			return false;
		}
	}

	for (Entity ai : registry.obstacleCreators.entities)
	{
		Motion &ai_motion = registry.motions.get(ai);
		vec2 distance = glm::abs(ai_motion.position - position);
		vec2 combined_half_size = half_size + glm::abs(ai_motion.scale) / 2.f;
		if (distance.x < combined_half_size.x && distance.y < combined_half_size.y)
		{
			return false;
		}
	}

	for (Entity table : registry.craftingTables.entities)
	{
		Motion &table_motion = registry.motions.get(table);
		vec2 distance = glm::abs(table_motion.position - position);
		vec2 combined_half_size = half_size + glm::abs(table_motion.scale) / 2.f;
		if (distance.x < combined_half_size.x && distance.y < combined_half_size.y)
		{
			return false;
		}
	}

	return true;
}

void WorldSystem::calculatePlacementPosition(glm::vec2 &position, int range_tiles)
{
	const Motion &player_motion = registry.motions.get(player);

	vec2 player_feet_pos = player_motion.position;
	player_feet_pos.y += glm::abs(player_motion.scale.y) / 2.f;

	const vec2 mouse_world_pos = renderer->screenToWorld(mouse_pos);

	position = clampTargetToTileRange(player_feet_pos, mouse_world_pos, range_tiles);
}

std::optional<DecorationType> WorldSystem::getSelectedDecorationType() const
{
	if (is_holding_object || ring.held < 0 ||
		static_cast<std::size_t>(ring.held) >= ring.slots.size())
	{
		return std::nullopt;
	}

	const ItemType selected_item = ring.slots[ring.held].type;
	if (is_torch_item(selected_item))
	{
		if (held_torch.has_value())
			return DecorationType::TORCH;
		return std::nullopt;
	}

	switch (selected_item)
	{
	case ItemType::FENCE:
		return DecorationType::FENCE;
	case ItemType::FENCE_GATE:
		return DecorationType::FENCE_GATE;
	case ItemType::WOOD_PATH:
		return DecorationType::WOOD_PATH;
	case ItemType::BED:
		return DecorationType::BED;
	case ItemType::STONE_POT:
		return DecorationType::STONE_POT;
	case ItemType::CHRISTMAS_TREE:
		return DecorationType::CHRISTMAS_TREE;
	case ItemType::WOOD_BENCH:
		return DecorationType::WOOD_BENCH;
	case ItemType::PICNIC_BASKET:
		return DecorationType::PICNIC_BASKET;
	case ItemType::PICNIC_BLANKET:
		return DecorationType::PICNIC_BLANKET;
	case ItemType::STONE_BENCH:
		return DecorationType::STONE_BENCH;
	case ItemType::PRAYER_STATUE:
		return DecorationType::PRAYER_STATUE;
	case ItemType::POND:
		return DecorationType::POND;
	case ItemType::BIRDHOUSE:
		return DecorationType::BIRDHOUSE;
	case ItemType::FLOATING_CRYSTAL:
		return DecorationType::FLOATING_CRYSTAL;
	case ItemType::FROG_STATUE:
		return DecorationType::FROG_STATUE;
	case ItemType::ORB_MAN_STATUE:
		return DecorationType::ORB_MAN_STATUE;
	case ItemType::BANNER_CROW:
		return DecorationType::BANNER_CROW;
	case ItemType::BANNER_CRYSTAL:
		return DecorationType::BANNER_CRYSTAL;
	case ItemType::BANNER_HEART:
		return DecorationType::BANNER_HEART;
	case ItemType::BANNER_MUSHROOM:
		return DecorationType::BANNER_MUSHROOM;
	case ItemType::BANNER_SPACE:
		return DecorationType::BANNER_SPACE;
	case ItemType::BANNER_SQUID:
		return DecorationType::BANNER_SQUID;
	case ItemType::CRYSTAL_BALL:
		return DecorationType::CRYSTAL_BALL;
	case ItemType::CRYSTAL_SHELF:
		return DecorationType::CRYSTAL_SHELF;
	case ItemType::RUNE_STONE:
		return DecorationType::RUNE_STONE;
	case ItemType::THRONE:
		return DecorationType::THRONE;
	case ItemType::WELL:
		return DecorationType::WELL;
	case ItemType::SILVER_FIRE_TROPHY:
		return DecorationType::SILVER_FIRE_TROPHY;
	case ItemType::SILVER_ICE_TROPHY:
		return DecorationType::SILVER_ICE_TROPHY;
	case ItemType::SILVER_LIGHTNING_TROPHY:
		return DecorationType::SILVER_LIGHTNING_TROPHY;
	case ItemType::SILVER_WATER_TROPHY:
		return DecorationType::SILVER_WATER_TROPHY;
	case ItemType::GOLD_FIRE_TROPHY:
		return DecorationType::GOLD_FIRE_TROPHY;
	case ItemType::GOLD_ICE_TROPHY:
		return DecorationType::GOLD_ICE_TROPHY;
	case ItemType::GOLD_LIGHTNING_TROPHY:
		return DecorationType::GOLD_LIGHTNING_TROPHY;
	case ItemType::GOLD_WATER_TROPHY:
		return DecorationType::GOLD_WATER_TROPHY;
	case ItemType::FINAL_TROPHY:
		return DecorationType::FINAL_TROPHY;
	default:
		return std::nullopt;
	}
}

// Plant seed after the planting position has been checked.
void WorldSystem::plantSeed(vec2 position)
{
	if (!holding_usable(true))
	{
		return;
	}

	consumeHeldSeed(position);

	if (tutorial.is_active())
	{
		tutorial.seed_plant = true;
	}
}

void WorldSystem::consumeHeldSeed(vec2 position)
{
	registry.remove_all_components_of(held_object);
	is_holding_object = false;
	is_aiming = false;

	TEXTURE_ASSET_ID flower_texture = TEXTURE_ASSET_ID::FLOWER_BLUE;

	InventorySlot &slot = ring.slots[ring.held];
	switch (slot.type)
	{
	case ItemType::SEED_2:
		flower_texture = TEXTURE_ASSET_ID::FLOWER_RED;
		break;
	case ItemType::SEED_3:
		flower_texture = TEXTURE_ASSET_ID::FLOWER_YELLOW;
		break;
	case ItemType::SEED_4:
		flower_texture = TEXTURE_ASSET_ID::FLOWER_WHITE;
		break;
	default:
		break;
	}

	use_held_item();

	Entity flower = createFlower(renderer, position, flower_texture, GrowthStage::SPROUT);
	play_sound(plant_seed_sound);
	if (tutorial.is_active() && !tutorial.seed_plant)
	{
		tutorial.planted_seed = flower;
	}

	if (holding_usable(true))
	{
		ItemDef def = get_item_def(ring.slots[ring.held].type);
		Entity seed_bag = createSeed(renderer, registry.motions.get(player).position);
		registry.renderRequests.get(seed_bag).used_texture = def.texture;
		registry.colors.insert(seed_bag, def.tint);
		holdObject(seed_bag);
	}
}

/* Held object will follow players position */
void WorldSystem::update_Holding_Object_Position()
{
	if (is_holding_object)
	{
		registry.motions.get(held_object).position = registry.motions.get(player).position;

		const float WALK_BOB = 4.f;			
		const float THROW_POSE_RAISE = 4.f; 
		const Animation &anim = registry.animations.get(player);
		const bool bobbing = anim.play && (anim.row == 0 || anim.row == 2); 
		const bool throw_pose = !anim.play && is_aiming;					

		float h = held_item_base_h;
		if (bobbing)
			h += WALK_BOB;
		if (throw_pose)
			h += THROW_POSE_RAISE;
		registry.heights.get(held_object).h = h;
	}
}

/* Debug: Check flowers numbers match with expected. */
void WorldSystem::printFlowersNumber(std::string action, int flowers_before)
{
	std::cout << action << " Flowers before: " << flowers_before
			  << ", after: " << registry.flowers.entities.size()
			  << std::endl;
}

void WorldSystem::update_game_hud()
{
	renderer->show_game_hud = world_mode == WorldMode::GAME;
	renderer->prompt_holding_item = ring.held != NO_ITEM_EQUIPPED;
	renderer->prompts_visible = !cutscene.input_locked();
}

// show the crafting menu centred on the screen (the camera follows the player)
void WorldSystem::open_crafting()
{
	if (crafting_open)
		return;
	crafting_open = true;
	renderer->crafting_open = true;
	renderer->crafting_selected = -1;
	renderer->crafting_hovered_item = -1;
	renderer->crafting_hovered_button = -1;
	renderer->crafting_scroll = 0.f;
	refresh_crafting_view();
}

// redraw the menu so the buttons match the current seed counts
void WorldSystem::rebuild_crafting_menu()
{
	while (registry.craftingMenus.entities.size() > 0)
		registry.remove_all_components_of(registry.craftingMenus.entities.back());

	bool can_craft[NUM_RECIPES];
	for (int i = 0; i < 4; ++i)
		renderer->crafting_seed_counts[i] = ring.slots[i].count;
	renderer->material_counts = material_counts;
	for (int i = 0; i < NUM_RECIPES; i++)
	{
		can_craft[i] = true;
		for (const Recipe::Ingredient &ingredient : RECIPES[i].ingredients)
		{
			const int available = ingredient.type == Recipe::Ingredient::Type::SEED
									  ? ring.slots[ingredient.index].count
									  : material_counts[ingredient.index];
			if (available < ingredient.count)
			{
				can_craft[i] = false;
				break;
			}
		}
	}

	createCraftingMenu(renderer, renderer->getCameraPosition(), can_craft, first_visible_recipe);
}

// true if the player has every ingredient (the loop craft() and rebuild_crafting_menu() both had)
bool WorldSystem::can_craft_recipe(int recipe)
{
	for (const Recipe::Ingredient &ingredient : RECIPES[recipe].ingredients)
	{
		const int available = ingredient.type == Recipe::Ingredient::Type::SEED
								  ? ring.slots[ingredient.index].count
								  : material_counts[ingredient.index];
		if (available < ingredient.count)
			return false;
	}
	return true;
}

// Consume recipe ingredients and add the resulting potion to inventory.
void WorldSystem::craft(int recipe)
{
	const Recipe &selected_recipe = RECIPES[recipe];
	if (!can_craft_recipe(recipe))
	{
		printf("Not enough ingredients for recipe %d\n", recipe);
		Mix_PlayChannel(-1, crafting_fail_sound, 0);
		return;
	}

	for (const Recipe::Ingredient &ingredient : selected_recipe.ingredients)
	{
		if (ingredient.type == Recipe::Ingredient::Type::SEED)
			ring.slots[ingredient.index].count -= ingredient.count;
		else
			material_counts[ingredient.index] -= ingredient.count;
	}

	InventorySlot &crafted_item = ring.slots[recipe + 4];
	crafted_item.count += selected_recipe.amount;
	renderer->material_counts = material_counts;
	printf("Crafted %s. Inventory: %d\n", get_item_def(crafted_item.type).name, crafted_item.count);
	Mix_PlayChannel(-1, crafting_success_sound, 0);

	if (tutorial.is_active())
	{
		tutorial.crafted = true;
	}

	refresh_crafting_view(); // was rebuild_crafting_menu();
}

// void WorldSystem::open_results()
// {
// 	if (results_open || session_over) return;
// 	close_crafting();
// 	if (ring.open)
// 		close_ring();

// 	score_system->count_flowers(is_holding_object, held_object);

// 	results_open = true;
// 	session_over = true;
// 	createResultsMenu(renderer->getCameraPosition());
// 	renderer->results_lines = {
// 		"Flowers: " + std::to_string(score_system->flower_score()) +
// 			"  (Sprout " + std::to_string(score_system->sprouts) +
// 			"  Bud " + std::to_string(score_system->buds) +
// 			"  Mature " + std::to_string(score_system->matures) + ")",
// 		"Debris Broken: " + std::to_string(score_system->debris_score()),
// 		"Plant Eaters Shooed: " + std::to_string(score_system->shoo_score()),
// 		"Obstacle Creators Slept: " + std::to_string(score_system->sleep_score()),
// 		"Flowers Lost: " + std::to_string(score_system->flower_lost_score()),
// 		"All Colours Bonus: " + std::to_string(score_system->colour_bonus()),
// 		"Total Score: " + std::to_string(score_system->total_score()),
// 	};

// 	// Save Score
// 	ScoreSaveData score;
// 	score.total_score = score_system->total_score();
// 	std::string error;
// 	if (SaveSystem::saveScore(score, SCORE_PATH, error)) {
// 		SaveSystem::printScoreData(score);
// 	} else {
// 		std::cerr << "[ERROR] Score save: " << error << '\n';
// 		renderer->results_lines.back() += " (history not saved)";
// 	}
// }

// void WorldSystem::update_timer_text()
// {
// 	if (world_mode != WorldMode::GAME)
// 	{
// 		renderer->timer_text.clear();
// 		return;
// 	}

// 	const int seconds = static_cast<int>(std::ceil(static_cast<double>(time_left_ms) / 1000.0));

// 	renderer->timer_text =
// 		std::to_string(seconds / 60) + ":" +
// 		(seconds % 60 < 10 ? "0" : "") +
// 		std::to_string(seconds % 60);
// }

void WorldSystem::close_crafting()
{
	if (!crafting_open)
		return;
	crafting_open = false;
	renderer->crafting_open = false;
	renderer->crafting_selected = -1;
	renderer->crafting_hovered_item = -1;
	renderer->crafting_hovered_button = -1;
	printf("Crafting menu closed\n");
}
// finding the sector of the hotbar ring being used
int WorldSystem::get_ring_sector(vec2 mouse)
{
	vec2 player_pos = registry.motions.get(player).position + RING_OFFSET;
	vec2 d = renderer->screenToWorld(mouse) - player_pos;
	if (length(d) < RING_DEADZONE)
		return -1;

	int n = (int)ring.slots.size();
	float slice = 2.f * M_PI / n;
	float angle = atan2(d.y, d.x);	   // -pi..pi, y points down
	angle += M_PI / 2.f + slice / 2.f; // slot 0 centred at the top
	angle = fmod(angle + 2.f * M_PI, 2.f * M_PI);
	return (int)(angle / slice);
}

int WorldSystem::get_facing_direction(vec2 mouse) // adapted from get ring sector
{
	const float FACING_DEADZONE = 10.f;
	vec2 d = renderer->screenToWorld(mouse) - registry.motions.get(player).position;
	if (length(d) < FACING_DEADZONE)
		return -1;
	return facing_toward(d);
}

// what happens when the player opens the ring
void WorldSystem::open_ring()
{
	if (ring.open)
		return; // never build a second ring
	decoration_system.clearPlacementPreview();
	ring.open = true;
	ring.hovered = NO_ITEM_EQUIPPED;
	// cancel_throw();  // hook in once the potion throw state exists

	vec2 player_pos = registry.motions.get(player).position;

	// white ring outline
	const int RING_DOTS = 64;
	for (int i = 0; i < RING_DOTS; i++)
	{
		float a = i * 2.f * M_PI / RING_DOTS;
		spawn_ring_dot(player_pos, RING_RADIUS * vec2(cos(a), sin(a)), 6.f);
	}

	// item icons, slot 0 at the top, going clockwise
	int n = (int)ring.slots.size();
	float slice = 2.f * M_PI / n;
	for (int i = 0; i < n; i++)
	{
		float a = -M_PI / 2.f + i * slice; // same layout as the sector math
		vec2 offset = RING_RADIUS * vec2(cos(a), sin(a));
		InventorySlot &slot = ring.slots[i];
		ItemDef def = get_item_def(slot.type);

		Entity e = createSprite(renderer, player_pos + offset, RING_ICON_SIZE, def.texture, RENDER_LAYER::OVERLAY);
		if (is_torch_item(slot.type))
			registry.torches.emplace(e, Torch{get_torch_element(slot.type)});
		apply_item_icon_frame(e, slot.type);
		// dim the icon when the player has none left
		registry.colors.insert(e, slot.count > 0 ? def.tint : def.tint * 0.35f);
		registry.radialSlots.emplace(e, RadialSlot{i, offset, slot.count});
		registry.pulses.emplace(e);
		registry.pulses.get(e).default_scale = RING_ICON_SIZE;
		registry.pulses.get(e).intensity = 0.12f;

		// counter: one pip per item, rows of 5 under the icon
	}
}

// helper to make player be able to hold nothing in their hands
void WorldSystem::empty_hands()
{
	if (is_holding_object && registry.seeds.has(held_object))
	{
		registry.remove_all_components_of(held_object);
		is_holding_object = false;
	}
	else if (is_holding_object && registry.potions.has(held_object))
	{
		registry.potions.get(held_object).is_visible = false;
		is_holding_object = false;
		registry.sortFollows.remove(held_object);
	}

	if (held_torch_light.has_value())
		registry.remove_all_components_of(held_torch_light.value());
	if (held_torch.has_value())
		registry.remove_all_components_of(held_torch.value());
	held_torch.reset();
	held_torch_light.reset();
}

void WorldSystem::update_torches()
{
	if (!held_torch.has_value() || !held_torch_light.has_value() ||
		!registry.motions.has(player))
		return;

	if (!registry.sortFollows.has(held_torch.value()))
		registry.sortFollows.emplace(held_torch.value(), SortFollow{player, 0.1f});

	const vec2 player_position = registry.motions.get(player).position;
	registry.motions.get(held_torch.value()).position = player_position + vec2(20.f, -8.f);
	registry.motions.get(held_torch_light.value()).position = player_position;
}
// what happens when you close the ring
void WorldSystem::close_ring()
{
	if (!ring.open)
		return;

	if (ring.hovered != NO_ITEM_EQUIPPED)
	{
		ring.held = ring.hovered;
		InventorySlot &slot = ring.slots[ring.held];

		empty_hands();

		if (!is_holding_object && is_torch_item(slot.type) && slot.count > 0)
		{
			const std::pair<Entity, Entity> torch = decoration_system.createTorch(
				renderer, registry.motions.get(player).position,
				get_torch_element(slot.type), true);
			held_torch = torch.first;
			held_torch_light = torch.second;
		}
		// Equip the selected seed bag if hands are free and have seeds remain.
		else if (!is_holding_object && holding_usable(true))
		{
			ItemDef def = get_item_def(slot.type);
			Entity seed_bag = createSeed(renderer, registry.motions.get(player).position);

			// match the selected seed bag
			registry.renderRequests.get(seed_bag).used_texture = def.texture;
			registry.colors.insert(seed_bag, def.tint);
			holdObject(seed_bag);
		}
		else if (!is_holding_object && is_potion_item(slot.type) &&
				 holding_usable(false) && !registry.potions.get(throwing_potion).is_flying)
		{
			holdObject(throwing_potion);
		}

		printf("Holding %s (x%d)\n", get_item_def(slot.type).name, slot.count);
	}

	// remove the ring outline and counter pips
	while (registry.ringDots.entities.size() > 0)
		registry.remove_all_components_of(registry.ringDots.entities.back());

	// remove the item icons
	while (registry.radialSlots.entities.size() > 0)
		registry.remove_all_components_of(registry.radialSlots.entities.back());

	ring.open = false;
}

vec2 WorldSystem::hud_icon_size() const
{
	return hud_hotbar ? HOTBAR_ICON_SIZE : RING_HUD_ICON_SIZE;
}

vec2 WorldSystem::hud_cell_size() const
{
	return hud_hotbar ? vec2(HOTBAR_SPACING - 6.f) : vec2(RING_HUD_CELL);
}

vec2 WorldSystem::hud_center() const
{
	if (hud_hotbar)
		return HOTBAR_CENTER;
	return world_mode == WorldMode::TUTORIAL ? RING_HUD_CENTER_TUTORIAL : RING_HUD_CENTER;
}

// offset of HUD position i from hud_center()
vec2 WorldSystem::hud_slot_offset(int i) const
{
	if (hud_hotbar)
		return vec2((i - (RING_HUD_SLOTS - 1) / 2.f) * HOTBAR_SPACING, 0.f);

	// ring: slot 0 at the top, going clockwise
	const float slice = 2.f * M_PI / RING_HUD_SLOTS;
	const float a = -M_PI / 2.f + i * slice;
	return RING_HUD_RADIUS * vec2(cos(a), sin(a));
}

void WorldSystem::build_ring_hud()
{
	// 9 positions, slot 0 at the top, going clockwise
	for (int i = 0; i < RING_HUD_SLOTS; i++)
	{
		vec2 offset = hud_slot_offset(i);
		vec2 pos = hud_center() + offset;

		// paper cell behind the icon, like an inventory cell (wood for the inventory button,
		// green for the held item, see sync_ring_hud)
		const TEXTURE_ASSET_ID cell_texture = (i == RING_INVENTORY_SLOT) ? TEXTURE_ASSET_ID::UI_BTN_WOOD : TEXTURE_ASSET_ID::UI_BTN_PAPER;
		Entity bg = createSprite(renderer, pos, hud_cell_size(), cell_texture, RENDER_LAYER::HUD);
		registry.colors.insert(bg, {1.f, 1.f, 1.f});
		registry.ringDots.emplace(bg, RingDot{offset, i});

		RadialSlot rs{i, offset, -1};
		rs.cell_size = hud_cell_size();
		Entity e;

		if (i == RING_INVENTORY_SLOT || ring.loadout[i] == NO_ITEM_EQUIPPED)
		{
			// no icon: the inventory slot just shows its INV label, an empty slot shows the bare cell
			e = Entity();
			Motion &m = registry.motions.emplace(e);
			m.position = pos;
			m.scale = hud_icon_size();
			if (i == RING_INVENTORY_SLOT)
			{
				rs.label = "INV";
				rs.key = "E";
			}
		}
		else
		{
			const InventorySlot &slot = ring.slots[ring.loadout[i]];
			ItemDef def = get_item_def(slot.type);
			e = createSprite(renderer, pos, hud_icon_size(), def.texture, RENDER_LAYER::HUD);
			if (is_torch_item(slot.type))
				registry.torches.emplace(e, Torch{get_torch_element(slot.type)});
			apply_item_icon_frame(e, slot.type);
			registry.colors.insert(e, slot.count > 0 ? def.tint : def.tint * 0.35f);
			rs.count = slot.count;
		}

		registry.radialSlots.emplace(e, rs);
		registry.pulses.emplace(e);
		registry.pulses.get(e).default_scale = registry.motions.get(e).scale;
		registry.pulses.get(e).intensity = 0.12f;
	}

	built_loadout = ring.loadout;
}

// called every frame: makes sure the ring exists and matches the inventory
void WorldSystem::sync_ring_hud()
{
	const bool show = !cutscene.input_locked();
	if (!show)
	{
		if (registry.radialSlots.entities.size() > 0)
			clear_ring_hud();
		return;
	}

	// rebuild if missing (e.g. after a restart) or if what's in the ring changed
	if (registry.radialSlots.entities.size() != RING_HUD_SLOTS || built_loadout != ring.loadout)
	{
		clear_ring_hud();
		build_ring_hud();
	}

	// cells follow the ring's position, and the held item's cell is drawn bigger
	for (Entity bg : registry.ringDots.entities)
	{
		const RingDot &dot = registry.ringDots.get(bg);
		Motion &m = registry.motions.get(bg);
		m.position = hud_center() + dot.offset;
		const bool held = dot.slot >= 0 && dot.slot < RING_ITEM_SLOTS &&
						  ring.loadout[dot.slot] != NO_ITEM_EQUIPPED && ring.loadout[dot.slot] == ring.held;
		m.scale = hud_cell_size() * (held ? RING_HUD_HELD_CELL_SCALE : 1.f);
	}

	const float icon_brightness = glm::mix(1.f, RING_HUD_IDLE_BRIGHTNESS, ring_dim);
	const float icon_alpha = glm::mix(1.f, RING_HUD_IDLE_ALPHA, ring_dim);

	for (Entity e : registry.radialSlots.entities)
	{
		RadialSlot &rs = registry.radialSlots.get(e);
		vec2 size = hud_icon_size();

		if (rs.index < RING_ITEM_SLOTS)
		{
			const int item = ring.loadout[rs.index];
			if (item != NO_ITEM_EQUIPPED)
			{
				const InventorySlot &slot = ring.slots[item];
				ItemDef def = get_item_def(slot.type);
				rs.count = slot.count;
				registry.colors.get(e) = (slot.count > 0 ? def.tint : def.tint * 0.35f) * icon_brightness;
				if (item == ring.held)
					size *= 1.3f; // equipped item is drawn bigger
			}
		}

		// follow the ring's position and grey out with it
		registry.motions.get(e).position = hud_center() + rs.offset;
		if (!registry.fades.has(e))
			registry.fades.emplace(e, Fade{1.f, 0.f, false});
		registry.fades.get(e).alpha = icon_alpha;

		// the pulse system sets the icon's size from default_scale every frame
		Pulse &p = registry.pulses.get(e);
		p.default_scale = size;
		p.active = false;
	}
}

// fade the ring towards grey while idle and back to full brightness while it's being used
void WorldSystem::update_ring_hud_dim(float elapsed_ms)
{
	ring_awake_ms = std::max(0.f, ring_awake_ms - elapsed_ms);
	const float target = (ring_awake_ms > 0.f || !renderer->options[4]) ? 0.f : 1.f;
	ring_dim += (target - ring_dim) * std::min(1.f, elapsed_ms / 1000.f * RING_HUD_FADE_SPEED);
	renderer->ring_hud_tint = glm::mix(vec4(1.f), vec4(vec3(RING_HUD_IDLE_BRIGHTNESS), RING_HUD_IDLE_ALPHA), ring_dim);
}

// once the held item runs out (used up, crafted with, stolen...), put it away so the hands are empty
void WorldSystem::unequip_if_empty()
{
	if (ring.held == NO_ITEM_EQUIPPED || ring.slots[ring.held].count > 0)
		return;
	decoration_system.clearPlacementPreview();
	empty_hands();
	ring.held = NO_ITEM_EQUIPPED;
}

void WorldSystem::clear_ring_hud()
{
	while (registry.ringDots.entities.size() > 0)
		registry.remove_all_components_of(registry.ringDots.entities.back());
	while (registry.radialSlots.entities.size() > 0)
		registry.remove_all_components_of(registry.radialSlots.entities.back());
}

// which ring icon the mouse (screen pixels) is over, or NO_ITEM_EQUIPPED
int WorldSystem::get_hud_slot(vec2 mouse)
{
	for (Entity e : registry.radialSlots.entities)
	{
		const RadialSlot &rs = registry.radialSlots.get(e);
		vec2 c = hud_center() + rs.offset;
		vec2 half = hud_cell_size() * 0.5f;
		if (abs(mouse.x - c.x) <= half.x && abs(mouse.y - c.y) <= half.y)
			return rs.index;
	}
	return NO_ITEM_EQUIPPED;
}

// put the item in this slot into the player's hands (same logic close_ring used)
void WorldSystem::equip_slot(int index)
{
	if (index < 0 || index >= (int)ring.slots.size())
		return;

	const int ring_pos = ring_position_of(index);
	if (ring_pos != NO_ITEM_EQUIPPED && ring_pos < (int)ring_select_sounds.size())
		play_sound(ring_select_sounds[ring_pos]);
	decoration_system.clearPlacementPreview();

	ring.held = index;
	InventorySlot &slot = ring.slots[ring.held];

	empty_hands();

	if (!is_holding_object && is_torch_item(slot.type) && slot.count > 0)
	{
		const std::pair<Entity, Entity> torch = decoration_system.createTorch(
			renderer, registry.motions.get(player).position,
			get_torch_element(slot.type), true);
		held_torch = torch.first;
		held_torch_light = torch.second;
	}
	else if (!is_holding_object && holding_usable(true))
	{
		ItemDef def = get_item_def(slot.type);
		Entity seed_bag = createSeed(renderer, registry.motions.get(player).position);
		registry.renderRequests.get(seed_bag).used_texture = def.texture;
		registry.colors.insert(seed_bag, def.tint);
		holdObject(seed_bag);
	}
	else if (!is_holding_object && is_potion_item(slot.type) &&
			 holding_usable(false) && !registry.potions.get(throwing_potion).is_flying)
	{
		const ItemDef def = get_item_def(slot.type);
		Potion &potion = registry.potions.get(throwing_potion);

		potion.target_element = get_potion_element(slot.type);
		potion.destroys_obstacles = slot.type == ItemType::POTION_5;
		potion.destroys_flowers = slot.type == ItemType::POTION_6;
		potion.is_visible = true;

		registry.renderRequests.get(throwing_potion).used_texture = def.texture;

		if (registry.colors.has(throwing_potion))
			registry.colors.get(throwing_potion) = def.tint;
		else
			registry.colors.insert(throwing_potion, def.tint);

		holdObject(throwing_potion);
	}

	printf("Holding %s (x%d)\n", get_item_def(slot.type).name, slot.count);
}

void WorldSystem::open_inventory()
{
	if (renderer->inventory_open || crafting_open || renderer->menu_open)
		return;
	Mix_PlayChannel(-1, inventory_open_sound, 0);
	renderer->inventory_open = true;
	renderer->menu_button_hovered = false;
	renderer->inventory_selected = -1;
	renderer->inventory_message = "";
	renderer->inventory_hovered_item = -1;
	renderer->inventory_hovered_button = -1;
	renderer->inventory_scroll = 0.f;
	inventory_scrollbar_dragging = false;
	refresh_inventory_view();
}

void WorldSystem::close_inventory()
{
	if (renderer->inventory_open)
		Mix_PlayChannel(-1, inventory_close_sound, 0);
	renderer->inventory_open = false;
	renderer->inventory_selected = -1;
	renderer->inventory_message = "";
	renderer->inventory_hovered_item = -1;
	renderer->inventory_hovered_button = -1;
	inventory_scrollbar_dragging = false;
}

int WorldSystem::ring_position_of(int item) const
{
	for (int p = 0; p < RING_ITEM_SLOTS; p++)
		if (ring.loadout[p] == item)
			return p;
	return NO_ITEM_EQUIPPED;
}

void WorldSystem::refresh_inventory_view()
{
	renderer->inventory_items.clear();
	for (int i = 0; i < (int)ring.slots.size(); i++)
	{
		const InventorySlot &slot = ring.slots[i];
		ItemDef def = get_item_def(slot.type);
		const ItemIconFrame icon = get_item_icon_frame(slot.type);
		renderer->inventory_items.push_back(
			{def.texture, def.tint, slot.count, ring_position_of(i),
			 is_torch_item(slot.type), def.name, true, icon.grid, icon.cell});
	}
	renderer->inventory_scroll = glm::clamp(renderer->inventory_scroll, 0.f, getInventoryMaxScroll((int)renderer->inventory_items.size()));
}

void WorldSystem::refresh_crafting_view()
{
	renderer->crafting_items.clear();
	crafting_recipe_ids.clear();
	if (tutorial.is_active())
		for (int k = 0; k < tutorial.recipes_shown; k++)
			crafting_recipe_ids.push_back(TutorialSystem::RECIPE_ORDER[k]);
	else
		for (int i = 0; i < NUM_RECIPES; i++)
			crafting_recipe_ids.push_back(i);

	for (int i : crafting_recipe_ids)
	{
		const Recipe &r = RECIPES[i];
		const InventorySlot &result = ring.slots[i + 4];

		CraftingItemView view;
		const ItemIconFrame icon = get_item_icon_frame(result.type);
		view.texture = r.potion_texture;
		view.tint = r.potion_tint;
		view.count = result.count;
		view.animated = is_torch_item(result.type);
		view.icon_grid = icon.grid;
		view.icon_cell = icon.cell;
		view.description = crafting_item_description(r.potion_texture);
		view.can_craft = can_craft_recipe(i);

		for (const Recipe::Ingredient &ingredient : r.ingredients)
		{
			const int have = ingredient.type == Recipe::Ingredient::Type::SEED
								 ? ring.slots[ingredient.index].count
								 : material_counts[ingredient.index];
			view.ingredients.push_back({ingredient.texture, ingredient.tint, ingredient.count, have});
		}
		renderer->crafting_items.push_back(view);
	}
	renderer->material_counts = material_counts;
	for (int i = 0; i < 4; ++i)
		renderer->crafting_seed_counts[i] = ring.slots[i].count;
}

void WorldSystem::add_selected_to_ring()
{
	const int item = renderer->inventory_selected;
	if (item >= (int)ring.slots.size() && item < (int)renderer->inventory_items.size())
	{
		renderer->inventory_message = "Materials can't go in the ring";
		return;
	}
	if (item < 0 || item >= (int)ring.slots.size())
		return;

	if (ring_position_of(item) != NO_ITEM_EQUIPPED)
	{
		renderer->inventory_message = "Already in the ring";
		return;
	}

	// first empty ring position
	for (int p = 0; p < RING_ITEM_SLOTS; p++)
	{
		if (ring.loadout[p] == NO_ITEM_EQUIPPED)
		{
			ring.loadout[p] = item; // sync_ring_hud sees the change and rebuilds the ring
			renderer->inventory_message = "Added to the ring on key " + std::to_string(p + 1);
			refresh_inventory_view();
			return;
		}
	}

	// ring is full: replace slot 8
	const int last = 7;
	const int replaced = ring.loadout[last];

	if (ring.held == replaced)
	{
		empty_hands();
		ring.held = NO_ITEM_EQUIPPED;
	}

	ring.loadout[last] = item;
	renderer->inventory_message = "Replaced " + std::string(get_item_def(ring.slots[item].type).name) + " on key " + std::to_string(last + 1);
	refresh_inventory_view();
}

void WorldSystem::remove_selected_from_ring()
{
	const int item = renderer->inventory_selected;
	if (item < 0 || item >= (int)ring.slots.size())
		return;

	const int p = ring_position_of(item);
	if (p == NO_ITEM_EQUIPPED)
	{
		renderer->inventory_message = "Not in the ring";
		return;
	}

	ring.loadout[p] = NO_ITEM_EQUIPPED;

	// don't keep holding something that's no longer in the ring
	if (ring.held == item)
	{
		empty_hands();
		ring.held = NO_ITEM_EQUIPPED;
	}

	renderer->inventory_message = "Removed from key " + std::to_string(p + 1);
	refresh_inventory_view();
}

// use one of the held item; seed planting / potion throwing will hook in here later
void WorldSystem::use_held_item()
{
	if (ring.held == NO_ITEM_EQUIPPED)
	{
		return;
	}
	InventorySlot &slot = ring.slots[ring.held];
	if (is_torch_item(slot.type))
		return;
	const char *name = get_item_def(slot.type).name;
	if (slot.count <= 0)
	{
		printf("No %s left\n", name);
		return;
	}
	slot.count--;

	// tutorial: avoid soft lock, always have at least 1
	//	slot.count = 1;

	printf("Used %s, %d left\n", name, slot.count);
}

// true if the ring's held item is the right kind (seed or potion) and has some left
bool WorldSystem::holding_usable(bool want_seed)
{
	if (ring.held == NO_ITEM_EQUIPPED)
	{
		return false;
	}
	InventorySlot &slot = ring.slots[ring.held];
	if (want_seed)
		return slot.type <= ItemType::SEED_4 && slot.count > 0;
	return is_potion_item(slot.type) && slot.count > 0;
}

Element WorldSystem::get_potion_element(ItemType type)
{
	switch (type)
	{
	case ItemType::POTION_1:
		return Element::WATER;
	case ItemType::POTION_2:
		return Element::FIRE;
	case ItemType::POTION_3:
		return Element::LIGHTNING;
	case ItemType::POTION_4:
		return Element::ICE;
	default:
		break;
	}
	return Element::NEUTRAL;
}

void WorldSystem::initialize_inventory()
{
	ring = RingState();
	held_torch.reset();
	held_torch_light.reset();
	material_counts.fill(0);
	renderer->material_counts = material_counts;

	if (world_mode != WorldMode::TUTORIAL)
	{
		return;
	}

	for (InventorySlot &slot : ring.slots)
		slot.count = 0;
}

bool WorldSystem::is_tutorial_active()
{
	return tutorial.is_active();
}

bool WorldSystem::is_mouse_over(Entity e)
{
	const Motion &m = registry.motions.get(e);

	if (registry.objects.has(e))
	{
		const Collider &c = registry.colliders.get(e);
		vec2 d = glm::abs(renderer->screenToWorld(mouse_pos) - (m.position + c.offset)); // the collision box
		vec2 o = c.size;
		return d.x <= o.x / 2.f && d.y <= o.y / 2.f;
	}

	if (registry.flowers.has(e))
		return is_in_garden && m.position == mouse_aiming_pos;

	vec2 distance = glm::abs(renderer->screenToWorld(mouse_pos) - m.position);
	vec2 half_size = glm::abs(m.scale) / 2.f;
	return distance.x <= half_size.x && distance.y <= half_size.y;
}

bool WorldSystem::find_click_target(Entity &out)
{
	// same order as the click handlers: creatures, rocks, seeds, flowers
	for (Entity e : registry.shooables.entities)
		if (is_mouse_over(e) && physics_system->isWithinInteractionRange(player, e))
		{
			out = e;
			return true;
		}
	for (Entity e : registry.rocks.entities)
		if (is_mouse_over(e) && physics_system->isWithinInteractionRange(player, e))
		{
			out = e;
			return true;
		}
	const vec2 mouse_world = renderer->screenToWorld(mouse_pos); // worked out once, not per seed
	for (Entity e : registry.seeds.entities)
	{
		// cheap check first: seeds are small, so any seed this far from the mouse can't be under it
		const vec2 d = glm::abs(registry.motions.get(e).position - mouse_world);
		if (d.x > 64.f || d.y > 64.f)
			continue;

		if (is_mouse_over(e) && physics_system->isWithinInteractionRange(player, e))
		{
			out = e;
			return true;
		}
	}
	// for (Entity e : registry.flowers.entities)
	//     if (is_mouse_over(e) && physics_system->isWithinInteractionRange(player, e)) { out = e; return true; }
	return false;
}

/* Menu UI Function */
void WorldSystem::setMenuOpen(bool open)
{
	close_inventory();
	if (open && ring.open)
		close_ring();

	renderer->menu_open = open;
	renderer->home_open = false;
	renderer->score_history_open = false;
	renderer->manual_open = false;
	renderer->manual_page = ManualPage::GettingStarted;

	menu_button_pressed = false;
	menu_item_pressed = -1;
	manual_item_pressed = -1;
	home_item_pressed = -1;
	score_history_back_pressed = false;
	renderer->menu_item_hovered = -1;

	renderer->menu_button_hovered = !open && getMenuButtonRect().contains(mouse_pos);
}

/* Save and Load */
GameSaveData WorldSystem::capture_game_state()
{
	GameSaveData data;

	// data.time_left_ms = time_left_ms;
	data.run_id = run_id;

	// Player
	data.player.position = registry.motions.get(player).position;
	data.player.facing = registry.players.get(player).facing;

	// Inventory
	// Selection remains meaningful even when its count reaches zero or a potion
	// is still flying. No extra inventory-backed held entity is saved.
	data.inventory.selected_slot = ring.held;

	for (const InventorySlot &slot : ring.slots)
	{
		data.inventory.slots.push_back(InventorySlotSaveData{slot.type, slot.count});
	}
	data.inventory.loadout.assign(ring.loadout.begin(), ring.loadout.end());

	// World rocks
	for (Entity entity : registry.rocks.entities)
	{
		RockSaveData rock;
		rock.position = registry.motions.get(entity).position;
		rock.small = registry.rocks.get(entity).small;

		data.world_objects.rocks.push_back(rock);
	}

	// Runtime flower Entity ID -> save-file flower ID
	std::unordered_map<unsigned int, int> flower_save_ids;
	int next_flower_id = 1;

	// Flowers
	for (Entity entity : registry.flowers.entities)
	{
		const Flower &flower = registry.flowers.get(entity);

		FlowerSaveData saved;
		saved.id = next_flower_id++;
		saved.position = registry.motions.get(entity).position;
		saved.mature_texture = flower.mature_texture;
		saved.stage = flower.stage;
		saved.growth_timer_ms = flower.growth_timer_ms;
		saved.seed_spawn_timer_ms = flower.seed_spawn_timer_ms;
		saved.growth_paused = flower.growth_paused;
		saved.next_seed_slot = flower.next_seed_slot;

		flower_save_ids.emplace(static_cast<unsigned int>(entity), saved.id);

		data.flowers.push_back(saved);
	}

	// Ordinary seed bags and harvested seeds
	for (Entity entity : registry.seeds.entities)
	{
		if (is_holding_object && entity == held_object)
			continue;

		Seed &seed = registry.seeds.get(entity);
		const glm::vec2 position = registry.motions.get(entity).position;
		const TEXTURE_ASSET_ID texture = registry.renderRequests.get(entity).used_texture;

		ItemType seed_type = ItemType::SEED_1;

		switch (texture)
		{
		case TEXTURE_ASSET_ID::SEED_BAG_BLUE:
			seed_type = ItemType::SEED_1;
			break;
		case TEXTURE_ASSET_ID::SEED_BAG_RED:
			seed_type = ItemType::SEED_2;
			break;
		case TEXTURE_ASSET_ID::SEED_BAG_YELLOW:
			seed_type = ItemType::SEED_3;
			break;
		case TEXTURE_ASSET_ID::SEED_BAG_WHITE:
			seed_type = ItemType::SEED_4;
			break;

		default:
			std::cerr << "[ERROR] Unsupported seed bag texture\n";
			continue;
		}

		if (seed.is_harvested)
		{
			HarvestedSeedSaveData saved;
			saved.position = position;
			if (!seed.collecting)
			{
				if (const auto endpoint = bezier_system.get_active_endpoint(entity))
					saved.landing_position = vec2(endpoint->x, endpoint->y);
			}
			saved.seed_type = seed_type;
			saved.amount = seed.amount;
			saved.pickup_delay_ms = std::max(0.f, seed.pickup_delay_ms);
			saved.collecting = seed.collecting;

			const auto source = flower_save_ids.find(static_cast<unsigned int>(seed.source_flower));

			if (source != flower_save_ids.end())
			{
				saved.source_flower_id = source->second;
			}
			// Otherwise keep 0: the source flower no longer exists

			data.harvested_seeds.push_back(saved);
		}
		else
		{
			SeedBagSaveData saved;
			saved.position = position;
			saved.seed_type = seed_type;
			saved.amount = seed.amount;
			saved.pickup_delay_ms = std::max(0.f, seed.pickup_delay_ms);
			saved.collecting = seed.collecting;

			data.world_objects.seed_bags.push_back(saved);
		}
	}
	// World mushrooms
	for (Entity entity : registry.mushrooms.entities)
	{
		data.world_objects.mushrooms.push_back(registry.motions.get(entity).position);
	}

	// World trees
	for (Entity entity : registry.trees.entities)
	{
		data.world_objects.trees.push_back(registry.motions.get(entity).position);
	}

	// World branches
	for (Entity entity : registry.branches.entities)
	{
		data.world_objects.branches.push_back(registry.motions.get(entity).position);
	}

	// Biome objects
	for (Entity entity : registry.biomeObjects.entities)
	{
		data.world_objects.biome_objects.push_back(registry.motions.get(entity).position);
	}

	for (Entity entity : registry.placedDecorations.entities)
	{
		const DecorationType type = registry.placedDecorations.get(entity).type;
		if (type == DecorationType::FENCE)
			data.world_objects.fences.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::WOOD_PATH)
			data.world_objects.wood_paths.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::BED)
			data.world_objects.beds.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::STONE_POT)
			data.world_objects.stone_pots.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::CHRISTMAS_TREE)
			data.world_objects.christmas_trees.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::WOOD_BENCH)
			data.world_objects.wood_benches.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::PICNIC_BASKET)
			data.world_objects.picnic_baskets.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::PICNIC_BLANKET)
			data.world_objects.picnic_blankets.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::STONE_BENCH)
			data.world_objects.stone_benches.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::PRAYER_STATUE)
			data.world_objects.prayer_statues.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::POND)
			data.world_objects.ponds.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::BIRDHOUSE)
			data.world_objects.birdhouses.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::FLOATING_CRYSTAL)
			data.world_objects.floating_crystals.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::FROG_STATUE)
			data.world_objects.frog_statues.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::ORB_MAN_STATUE)
			data.world_objects.orb_man_statues.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::FENCE_GATE)
			data.world_objects.fence_gates.push_back(
				{registry.motions.get(entity).position, registry.fenceGates.get(entity).open});
		else if (type == DecorationType::BANNER_CROW)
			data.world_objects.banner_crows.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::BANNER_CRYSTAL)
			data.world_objects.banner_crystals.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::BANNER_HEART)
			data.world_objects.banner_hearts.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::BANNER_MUSHROOM)
			data.world_objects.banner_mushrooms.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::BANNER_SPACE)
			data.world_objects.banner_spaces.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::BANNER_SQUID)
			data.world_objects.banner_squids.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::CRYSTAL_BALL)
			data.world_objects.crystal_balls.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::CRYSTAL_SHELF)
			data.world_objects.crystal_shelves.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::RUNE_STONE)
			data.world_objects.rune_stones.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::THRONE)
			data.world_objects.thrones.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::WELL)
			data.world_objects.wells.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::SILVER_FIRE_TROPHY)
			data.world_objects.silver_fire_trophies.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::SILVER_ICE_TROPHY)
			data.world_objects.silver_ice_trophies.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::SILVER_LIGHTNING_TROPHY)
			data.world_objects.silver_lightning_trophies.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::SILVER_WATER_TROPHY)
			data.world_objects.silver_water_trophies.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::GOLD_FIRE_TROPHY)
			data.world_objects.gold_fire_trophies.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::GOLD_ICE_TROPHY)
			data.world_objects.gold_ice_trophies.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::GOLD_LIGHTNING_TROPHY)
			data.world_objects.gold_lightning_trophies.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::GOLD_WATER_TROPHY)
			data.world_objects.gold_water_trophies.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::FINAL_TROPHY)
			data.world_objects.final_trophies.push_back(registry.motions.get(entity).position);
	}

	// Garden tile elements
	for (const GrassTile &tile : registry.grassTiles.components)
	{
		if (tile.element == Element::NEUTRAL)
			continue;

		data.grass_tiles.push_back({tile.row, tile.column, tile.element, tile.charge});
	}

	// Day and Night
	data.day_night = {
		days_passed,
		day_night_system->is_night,
		day_night_system->timer_ms};
	data.weather = ParticleSystem::weather_name(particle_system->get_weather());

	// AI
	// Plant eaters and drainers
	for (Entity entity : registry.plantEaters.entities)
	{
		const PlantEater &eater = registry.plantEaters.get(entity);
		const Motion &motion = registry.motions.get(entity);
		const Path &path = registry.paths.get(entity);

		PlantEaterSaveData saved;
		saved.position = motion.position;

		// State
		saved.state = eater.state;
		saved.timer_ms = eater.timer_ms;
		saved.spawn_offscreen = eater.spawn_offscreen;
		saved.drains = eater.drains;

		// Drives
		saved.hunger = eater.hunger;
		saved.fear = eater.fear;

		// Target
		saved.target_tile = eater.target_tile;
		const auto target = flower_save_ids.find(eater.plant_id);

		if (target != flower_save_ids.end())
		{
			saved.target_flower_id = target->second;
		}
		// Otherwise keep 0: no target or the target no longer exists

		// Awareness
		saved.last_known_player_tile = eater.last_known_player_tile;
		saved.confidence = eater.confidence;

		// Movement
		saved.path.tiles = path.tiles;
		saved.path.index = static_cast<int>(path.index);

		// Pending interaction
		saved.shooed = registry.shooables.has(entity) && registry.shooables.get(entity).shooed;

		data.ai.plant_eaters.push_back(saved);
	}

	// Obstacle creators
	for (Entity entity : registry.obstacleCreators.entities)
	{
		const ObstacleCreator &creator = registry.obstacleCreators.get(entity);
		const Motion &motion = registry.motions.get(entity);
		const Path &path = registry.paths.get(entity);

		ObstacleCreatorSaveData saved;
		saved.position = motion.position;

		// State
		saved.state = creator.state;
		saved.timer_ms = creator.timer_ms;
		saved.spawn_offscreen = creator.spawn_offscreen;

		// Movement
		saved.path.tiles = path.tiles;
		saved.path.index = static_cast<int>(path.index);

		// Pending interaction
		saved.fed = registry.feedables.has(entity) && registry.feedables.get(entity).fed;

		data.ai.obstacle_creators.push_back(saved);
	}

	// Biome creators
	for (Entity entity : registry.biomeCreators.entities)
	{
		const BiomeCreator &creator = registry.biomeCreators.get(entity);
		BiomeCreatorSaveData saved;
		saved.biome = creator.biome;
		saved.position = registry.motions.get(entity).position;
		saved.target = creator.target;
		saved.timer_ms = creator.timer_ms;
		saved.moving = creator.moving;
		data.biome_creators.push_back(saved);
	}

	// Biomes
	data.biomes.seed = (int)biome_map().seed;
	for (int b = 1; b < (int)Biome::COUNT; b++)
		if (biome_unlocked[b])
			data.biomes.unlocked.push_back(b);

	// Placed torches
	for (Entity entity : registry.torches.entities)
	{
		const RenderRequest &request = registry.renderRequests.get(entity);

		// Exclude glow entities, UI icons, and the equipped torch
		if (request.used_effect == EFFECT_ASSET_ID::TORCH ||
			request.layer != RENDER_LAYER::WORLD ||
			(held_torch.has_value() && entity == held_torch.value()))
		{
			continue;
		}

		TorchSaveData saved;
		saved.position = registry.motions.get(entity).position;
		saved.element = registry.torches.get(entity).element;

		data.torches.push_back(saved);
	}

	// Shared AI memory
	ai_system->capture_memory(data.ai);

	// Owned materials
	data.material_counts = material_counts;

	// Dropped materials
	for (Entity entity : registry.materials.entities)
	{
		const Material &material = registry.materials.get(entity);

		MaterialSaveData saved;
		saved.position = registry.motions.get(entity).position;
		saved.type = material.type;
		saved.amount = material.amount;
		saved.pickup_delay_ms = material.pickup_delay_ms;
		saved.collecting = material.collecting;

		data.materials.push_back(saved);
	}

	// Crows
	data.crow.next_weekly_crow_day = next_weekly_crow_day;

	// Save an active visit as unfinished pending work
	data.crow.pending_weekly_crow_day = active_weekly_crow_day.has_value() ? active_weekly_crow_day : pending_weekly_crow_day;
	data.crow.weekly_crow_retry_day = weekly_crow_retry_day;
	data.crow.last_completed_weekly_crow_day = last_completed_weekly_crow_day;
	data.crow.crow_intro_completed = crow_intro_completed;
	data.crow.issued_result = crow_evaluation_result;

	data.tutorial_progress.rain_tutorial = has_flag(ProgressFlag::RAIN_TUTORIAL);
	data.tutorial_progress.wind_tutorial = has_flag(ProgressFlag::WIND_TUTORIAL);
	data.tutorial_progress.heatwave_tutorial = has_flag(ProgressFlag::HEATWAVE_TUTORIAL);
	data.tutorial_progress.snow_tutorial = has_flag(ProgressFlag::SNOW_TUTORIAL);
	data.tutorial_progress.lightning_tutorial = has_flag(ProgressFlag::LIGHTNING_TUTORIAL);
	data.tutorial_progress.eater_tutorial = has_flag(ProgressFlag::EATER_TUTORIAL);
	data.tutorial_progress.drainer_tutorial = has_flag(ProgressFlag::DRAINER_TUTORIAL);
	data.tutorial_progress.creator_tutorial = has_flag(ProgressFlag::CREATOR_TUTORIAL);
	data.tutorial_progress.night_tutorial = has_flag(ProgressFlag::NIGHT_TUTORIAL);

	// Potion In-Flight
	if (registry.potions.has(throwing_potion) && registry.potions.get(throwing_potion).is_flying)
	{
		const Potion &potion = registry.potions.get(throwing_potion);

		PotionFlightSaveData saved;

		if (registry.grassTiles.has(potion.target_soil))
		{
			const GrassTile &target = registry.grassTiles.get(potion.target_soil);
			saved.target_tile = {target.column, target.row};
		}

		// An invalid target retains {-1, -1} so validation rejects the save

		saved.start_pos = potion.start_pos;
		saved.velocity = registry.motions.get(throwing_potion).velocity;
		saved.elapsed_seconds = potion.elapsed_seconds;

		saved.wind_offset = potion.wind_offset;
		saved.target_element = potion.target_element;

		saved.destroys_obstacles = potion.destroys_obstacles;
		saved.destroys_flowers = potion.destroys_flowers;
		saved.splatters = potion.splatters;

		data.potion_flight = saved;
	}

	return data;
}

bool WorldSystem::load_game(const std::filesystem::path &path, std::string &error)
{
	GameSaveData load_data;
	std::string load_error;

	bool load_success = SaveSystem::loadGame(load_data, path, load_error);
	if (!load_success)
	{
		error = load_error;
		return false;
	}

	std::string restore_error;
	bool restore_success = restore_game_state(WorldSetupMode::LOAD_GAME, load_data, restore_error);

	if (!restore_success)
	{
		error = restore_error;
		return false;
	}

	// Keep the game paused after loading
	setMenuOpen(true);

	SaveSystem::printSaveData(load_data);
	return true;
}

bool WorldSystem::restore_game_state(WorldSetupMode mode, const GameSaveData &data, std::string &error)
{
	error.clear();

	if (!SaveSystem::validateSaveData(data, error))
		return false;

	stop_cutscene();

	registry.list_all_components();
	printf("Restoring Saved Game\n");

	while (registry.motions.entities.size() > 0)
		registry.remove_all_components_of(registry.motions.entities.back());

	registry.list_all_components();

	// Load currently restores the main game
	tutorial.skip();
	world_mode = WorldMode::GAME;
	tutorial.cleanup();
	hidden_spawns.clear();

	// Reset transient gameplay state
	is_holding_object = false;
	held_object = Entity{0};
	renderer->fog_radius = 100000.f;
	renderer->fog_wall_locked = false;
	bezier_system.cancel_bezier_animations();

	crafting_open = false;
	renderer->crafting_open = false;
	// results_open = false;
	// session_over = false;
	score_system->reset();
	// renderer->results_lines.clear();

	is_aiming = false;
	is_in_garden = false;
	has_valid_throwing_target = false;
	throwing_target_soil = Entity{0};

	placement_preview.reset();
	panel.reset();
	decoration_system.clearPlacementPreview();

	tutorial.reset_checks();

	initialize_inventory();

	// Construct the new world and apply saved data
	setup_game_world(mode, data);

	// Rebuild navigation now, then restore shared AI memory
	ai_system->restore_memory(data.ai);
	biome_lock_closing.fill(-1.f);

	return true;
}

GameSaveData WorldSystem::make_initial_game_state()
{
	GameSaveData data;

	data.version = SaveSystem::CURRENT_SAVE_VERSION;
	// data.time_left_ms = SESSION_LENGTH_MS;
	data.run_id = SaveSystem::generateRunId();

	// Player
	data.player.position = (vec2(garden_columns / 2, garden_rows / 2 + 4) + 0.5f) * ground_tile_size;
	data.player.facing = 4;

	// Inventory
	const RingState defaults;
	data.inventory.selected_slot = NO_ITEM_EQUIPPED;

	for (const InventorySlot &slot : defaults.slots)
	{
		data.inventory.slots.push_back({slot.type, slot.count});
	}
	data.inventory.loadout.assign(defaults.loadout.begin(), defaults.loadout.end());

	// Day and Night
	data.day_night.timer_ms = DAY_START_TIME * DAY_NIGHT_SWITCH_MS;

	return data;
}

void WorldSystem::open_save_dialog(SaveDialogState state)
{
	const bool from_home = renderer->home_open ||
						   (renderer->save_dialog != SaveDialogState::None && save_dialog_from_home);
	// Keep the game paused behind the dialog
	setMenuOpen(true);
	renderer->home_open = from_home;
	save_dialog_from_home = from_home;

	renderer->save_dialog = state;
	renderer->save_dialog_hovered = -1;
	save_dialog_pressed = -1;
}

void WorldSystem::close_save_dialog()
{
	const bool return_home = save_dialog_from_home;
	save_dialog_from_home = false;
	renderer->save_dialog = SaveDialogState::None;
	renderer->save_dialog_hovered = -1;
	save_dialog_pressed = -1;

	// Return to the screen that opened the dialog.
	setMenuOpen(true);
	renderer->home_open = return_home;
}

void WorldSystem::save_game_from_menu(bool return_home_on_success)
{
	if (tutorial.is_active())
	{
		open_save_dialog(SaveDialogState::SaveUnavailableInTutorial);
		return;
	}

	const GameSaveData data = capture_game_state();
	std::string error;

	if (SaveSystem::saveGame(data, SAVE_PATH, error))
	{
		SaveSystem::printSaveData(data);
		std::cout << "[INFO] Data save successful\n";

		if (return_home_on_success)
		{
			close_save_dialog();
			renderer->home_open = true;
		}
		else
		{
			open_save_dialog(SaveDialogState::SaveSucceeded);
		}
	}
	else
	{
		std::cerr << "[ERROR] Data save error: "
				  << error << '\n';

		open_save_dialog(SaveDialogState::SaveFailed);
	}
}

void WorldSystem::handle_save_dialog_button(int index)
{
	const SaveDialogState state = renderer->save_dialog;

	if (state == SaveDialogState::None)
		return;

	if (state == SaveDialogState::ChooseTutorial)
	{
		if (index == 0)
			skip_tutorial();
		else if (index == 1)
			start_new_game();
		return;
	}

	// Cancel or OK
	if (index == 0)
	{
		close_save_dialog();
		if (state == SaveDialogState::ConfirmSaveAndReturnHome)
			renderer->home_open = true;
		return;
	}

	if (index != 1)
		return;

	switch (state)
	{
	case SaveDialogState::ConfirmSaveAndReturnHome:
		save_game_from_menu(true);
		break;

	case SaveDialogState::ConfirmReturnHomeWithoutSave:
		close_save_dialog();
		renderer->home_open = true;
		break;

	case SaveDialogState::ConfirmOverwrite:
		save_game_from_menu();
		break;

	case SaveDialogState::ConfirmLoad:
	{
		const bool from_home = save_dialog_from_home;
		if (tutorial.is_active() && !from_home)
		{
			open_save_dialog(SaveDialogState::LoadUnavailableInTutorial);
			return;
		}

		std::string error;

		if (load_game(SAVE_PATH, error))
		{
			std::cout << "[INFO] Data load successful\n";
			close_save_dialog();
			if (from_home)
				setMenuOpen(false);
		}
		else
		{
			std::cerr << "[ERROR] Data load error: "
					  << error << '\n';

			open_save_dialog(SaveDialogState::LoadFailed);
		}

		break;
	}

	default:
		// One-button dialogs only accept index 0
		break;
	}
}

void WorldSystem::update_occlusion_fade(float elapsed_ms)
{
	Motion &pm = registry.motions.get(player);
	vec2 p = pm.position;
	float player_key = p.y + pm.scale.y / 2.f;
	float k = std::min(1.f, elapsed_ms / 100.f);

	for (size_t i = 0; i < registry.occlusionFades.size(); i++)
	{
		OcclusionFade &f = registry.occlusionFades.components[i];
		Motion &m = registry.motions.get(registry.occlusionFades.entities[i]);
		vec2 draw_pos = m.position + m.sprite_offset; // where the sprite is drawn

		bool in_front = draw_pos.y + m.scale.y / 2.f > player_key; // drawn after the player
		bool inside = std::abs(p.x - draw_pos.x) < f.zone_half_width * m.scale.x && p.y > draw_pos.y + f.zone_top * m.scale.y && p.y < draw_pos.y + f.zone_bottom * m.scale.y;

		f.alpha += ((in_front && inside ? f.min_alpha : 1.f) - f.alpha) * k;
	}
}

// bool WorldSystem::is_crow_flight_complete()
// {
//     const auto status = cutscene.get_bezier_animation_status(crow_flight_id);

//     if (!status || *status == BezierAnimationStatus::CANCELLED) {
//         stop_cutscene();
//         return false;
//     }

//     return *status == BezierAnimationStatus::COMPLETED;
// }

void WorldSystem::cleanup_visit_crow()
{
	// crow_flight_id = 0;
	for (Entity seed : stolen_seeds)
		registry.remove_all_components_of(seed);
	stolen_seeds.clear();

	if (!active_visit_crow)
		return;

	registry.remove_all_components_of(*active_visit_crow);
	active_visit_crow.reset();
}

void WorldSystem::stop_cutscene()
{
	if (active_crow_intro)
	{
		active_crow_intro = false;
		crow_intro_mail_pending = !crow_intro_completed;
	}

	if (active_weekly_crow_day)
	{
		const int interrupted_day = *active_weekly_crow_day;

		pending_weekly_crow_day = interrupted_day;
		active_weekly_crow_day.reset();

		// Retry from the next game day
		weekly_crow_retry_day = days_passed + 1;

		printf(
			"Weekly Crow interrupted: scheduled DAY %d, retry from DAY %d\n",
			interrupted_day + 1,
			weekly_crow_retry_day + 1);
	}
	cutscene.stop();
	hide_panel();
	renderer->setCrowDialogueText("");
	cleanup_visit_letter();
	cleanup_visit_crow();
	Mix_HaltChannel(CUTSCENE_SFX_CHANNEL);
	tutorial.cleanup();
	stop_intro_music();
	biome_lock_closing.fill(-1.f);
	for (int b = 0; b < (int)Biome::COUNT; b++)
		if (biome_unlocked[b])
			biome_fog_fade[b] = 0.f;
}

void WorldSystem::play_crow_visit(const std::vector<std::string> &lines, bool deliver_letter, const std::vector<std::string> &before_letter)
{
	stop_cutscene();

	// Count flower when crow visits with letter
	if (deliver_letter)
	{
		score_system->count_flowers(is_holding_object, held_object);
		score_system->count_decorations(is_holding_object, held_object);
	}

	const vec2 player_pos = registry.motions.get(player).position;
	vec2 perch;
	float perch_h;
	if (!findCrowTreeSpot(player_pos, CROW_TREE_SEARCH_DIST, perch, perch_h) || deliver_letter)
	{
		perch = player_pos;
		if (is_holding_object)
		{
			perch += vec2(80.f, 0.f); // no tree nearby, land next to the player
			perch_h = 0.f;
		}
		else
		{
			perch_h = HELD_ITEM_HEIGHT;
		}
	}
	Entity crow = createCrowOffscreen(renderer, perch, {600.f, -300.f});
	active_visit_crow = crow;

	std::function<void()> release_letter;
	std::function<bool()> is_letter_landed;
	std::function<void()> open_letter;
	std::function<bool()> is_letter_closed;

	if (deliver_letter)
	{
		const vec2 landing_ground = perch + vec2(0.f, 80.f);

		release_letter = [this, crow, landing_ground]
		{
			if (!start_letter_delivery(crow, landing_ground))
			{
				stop_cutscene();
			}
		};

		is_letter_landed = [this]
		{
			return letter_landed;
		};

		open_letter = [this]
		{
			open_evaluation_letter();
		};

		is_letter_closed = [this]
		{
			return letter_closed;
		};
	}

	Cutscene s;
	s.lock_input(true)
		.sound(crow_caw_sound, 30).wait(700.f);
	if (deliver_letter)
		s.sound(rating_announcement_sound).wait(2500.f);

	Cutscene visit = crow_visit_script(crow, player_pos, perch, perch_h, lines,
									   release_letter, is_letter_landed, open_letter, is_letter_closed, before_letter, first_visit);
	s.steps.insert(s.steps.end(), visit.steps.begin(), visit.steps.end());

	s.call([this]
		   {
		first_visit = false;
		cleanup_visit_letter(); 
		active_visit_crow.reset();

		if (active_crow_intro) {
			crow_intro_completed = true;
			crow_intro_mail_pending = false;
			active_crow_intro = false;
		}

		complete_weekly_crow_visit(); });
	cutscene.play(s);
}

void WorldSystem::play_enemy_tip(ProgressFlag which, std::optional<vec2> look_at)
{
	stop_cutscene();
	set_flag(which);

	const vec2 player_pos = registry.motions.get(player).position;
	Entity crow = createCrowOffscreen(renderer, player_pos, {600.f, -300.f});
	active_visit_crow = crow;

	std::vector<std::string> lines = crow_lines(which);
	add_weather_tip(lines);
	if (first_visit)
	{
		const std::vector<std::string> intro = crow_first_visit_lines(robbed);
		lines.insert(lines.begin(), intro.begin(), intro.end());
	}
	Cutscene s;
	s.lock_input(true)
		.sound(crow_caw_sound, 30).wait(700.f);
	Cutscene tip = enemy_tip_script(crow, player_pos, look_at, lines, [this] {
		empty_hands();
		ring.held = NO_ITEM_EQUIPPED;
	});
	s.steps.insert(s.steps.end(), tip.steps.begin(), tip.steps.end());
	s.call([this] { first_visit = false; cleanup_visit_crow(); });
	cutscene.play(s);
}

static std::vector<std::string> weekly_grade_lines(const std::string &grade, int week)
{
	const bool good = grade == "S" || grade == "A";
	const bool meh = grade == "B" || grade == "C";
	const int v = week % 2; // two versions per tier, alternating weeks

	if (good)
		return v == 0 ? std::vector<std::string>{"...", "Who did you bribe.", "Enjoy it while it lasts. CAW!"}
					  : std::vector<std::string>{"Tch. FINE. It's... acceptable.", "Don't get used to it. I'm not. CAW!"};
	if (meh)
		return v == 0 ? std::vector<std::string>{"Average. Shocking. Truly.", "A potted plant could've done that. Wait, a potted plant DID do most of it. CAW!"}
					  : std::vector<std::string>{"Mid. Thoroughly, aggressively mid.", "Wake me up when you try. CAW!"};
	return v == 0 ? std::vector<std::string>{"HAHAHAHA. Oh, I'm keeping a copy of this one.", "Honestly? Impressive. It takes skill to be this bad.", "Same time next week! Can't WAIT. CAW!"}
				  : std::vector<std::string>{"Oof. OOF.", "Even the slimes are embarrassed for you.", "Later, champ. CAW!"};
}

bool WorldSystem::check_enemy_tips()
{
	const float TIP_RANGE = 5.f * ground_tile_size;
	const vec2 player_pos = registry.motions.get(player).position;

	for (Entity e : registry.plantEaters.entities)
	{
		const PlantEater &eater = registry.plantEaters.get(e);
		const ProgressFlag flag = eater.drains ? ProgressFlag::DRAINER_TUTORIAL : ProgressFlag::EATER_TUTORIAL;
		if (has_flag(flag) || eater.state == EaterState::SPAWNING || eater.state == EaterState::RETREATING)
			continue;

		const vec2 pos = registry.motions.get(e).position;
		if (eater.state == EaterState::EATING)//caught in the act, pan over
		{
			play_enemy_tip(flag, pos);
			return true;
		}
		if (glm::distance(pos, player_pos) < TIP_RANGE)
		{
			play_enemy_tip(flag, pos);
			return true;
		}
	}

	if (!has_flag(ProgressFlag::CREATOR_TUTORIAL))
	{
		for (Entity e : registry.obstacleCreators.entities)
		{
			if (registry.obstacleCreators.get(e).state == CreatorState::SPAWNING)
				continue;
			const vec2 creator_pos = registry.motions.get(e).position;
			if (glm::distance(creator_pos, player_pos) < TIP_RANGE)
			{
				play_enemy_tip(ProgressFlag::CREATOR_TUTORIAL, creator_pos);
				return true;
			}
		}
	}
	return false;
}

std::vector<std::string> WorldSystem::take_weather_tip()
{
	const std::pair<ProgressFlag, bool> weathers[] = {
		{ProgressFlag::RAIN_TUTORIAL, particle_system->is_raining()},
		{ProgressFlag::WIND_TUTORIAL, particle_system->is_windy()},
		{ProgressFlag::SNOW_TUTORIAL, particle_system->is_snowy()},
		{ProgressFlag::HEATWAVE_TUTORIAL, particle_system->is_heat()},
		{ProgressFlag::LIGHTNING_TUTORIAL, particle_system->is_lightning()}};

	bool first_weather = true; // no weather explained yet this game
	for (const auto &[flag, active] : weathers)
		if (has_flag(flag))
			first_weather = false;

	for (const auto &[flag, active] : weathers)
	{
		if (active && !has_flag(flag))
		{
			set_flag(flag);
			std::vector<std::string> lines = crow_lines(flag);
			if (first_weather)
				lines.insert(lines.end() - 1, {"Since you're DEFINITELY going to forget all of this...", WEATHER_ICON_LINE});
			return lines;
		}
	}
	return {};
}

void WorldSystem::add_weather_tip(std::vector<std::string> &lines)
{
	std::vector<std::string> weather = take_weather_tip();
	if (weather.empty())
		return;

	const char *turn_backs[] = {
		"...wait. One more thing. Ugh.",
		"Oh, and ALSO. Since I'm here anyway.",
		"Before I go, did you even LOOK at the sky today?"};
	lines.push_back(turn_backs[rand() % 3]);
	lines.insert(lines.end(), weather.begin(), weather.end());
}

void WorldSystem::spawn_starting_enemies()
{
	// two garden creators near the middle of the map (the old fixed spots ended up inside the Space biome
	// once the map grew). Biomes each have their own creator, so these must start on garden tiles
	const vec2 centre = (world_bounds.min + world_bounds.max) * 0.5f;
	const vec2 spots[] = {centre + vec2(-30.f, -6.f) * ground_tile_size, centre + vec2(30.f, 6.f) * ground_tile_size};
	for (vec2 spot : spots)
		if (biome_at(spot) == Biome::GARDEN)
			createObstacleCreator(renderer, spot);
}

void WorldSystem::start_tutorial()
{
	stop_cutscene();
	hide_tutorial_area(); 
	tutorial.start();
	tutorial.recipes_shown = 0;
	biome_fog_fade.fill(0.f);
	const vec2 player_spawn = tutorial.altar_pos + vec2(0.f, 4.f * ground_tile_size);
	registry.motions.get(player).position = player_spawn;

	/* Tutorial UI Setup */
	TutorialUI tuto_ui = createTutorialUI(renderer);
	for (Entity unused : {tuto_ui.panel, tuto_ui.next_btn, tuto_ui.back_btn, tuto_ui.skip_btn, tuto_ui.goal, tuto_ui.tick})
		registry.remove_all_components_of(unused);

	const vec2 perch = tutorial.altar_pos;
	const float perch_h = 10.f;
	Entity crow = createCrow(renderer, player_spawn);
	registry.heights.get(crow).h = CROW_HEAD_H; // sitting on player
	registry.renderRequests.get(crow).layer = RENDER_LAYER::WORLD;
	registry.sortFollows.emplace(crow, SortFollow{player, 0.1f});
	active_visit_crow = crow;

	start_intro_music();
	auto set_layers = [this](int n)
	{ set_intro_layers(n); };

	std::vector<Entity> toss_seeds;
	for (int i = 0; i < 4; i++)
	{
		Entity seed = createSeed(renderer, perch);
		registry.renderRequests.get(seed).used_texture = get_item_def(ring.slots[i].type).texture;
		registry.renderRequests.get(seed).layer = RENDER_LAYER::WORLD;
		registry.heights.get(seed).h = perch_h + 20.f;		 // at the crow's beak
		registry.fades.emplace(seed, Fade{0.f, 0.f, false}); // invisible, stays invisible
		registry.seeds.get(seed).pickup_delay_ms = 1e9f;	 // can't be collected until it lands
		toss_seeds.push_back(seed);
	}
	const vec2 drop = tutorial.altar_pos + vec2(0.f, tutorial.ALTAR_RADIUS + ground_tile_size);

	Cutscene s = tutorial_intro_script(crow, player_spawn, perch, perch_h, crow_caw_sound);
	s.allow_dialogue_skip = false;
	tutorial_main_script(s, crow, tutorial, toss_seeds, drop, set_layers);
	s.call([this]
		   { play_tutorial_finale(); });
	cutscene.play(s);
}

void WorldSystem::play_tutorial_finale()
{
	if (!active_visit_crow)
		return;
	const float REVEAL_MS = 3500.f;
	const float FOG_OPEN = 40.f * ground_tile_size;

	Cutscene s = tutorial_finale_script(*active_visit_crow, registry.motions.get(player).position, tutorial.altar_pos + vec2(900.f, -600.f), [this]
										{
			empty_hands();
			ring.held = NO_ITEM_EQUIPPED;
			for (InventorySlot &slot : ring.slots)
				if (slot.type <= ItemType::SEED_4 || is_potion_item(slot.type))
					slot.count = 0;//crow STEALS :0 
			const Entity crow = *active_visit_crow;
			for (TEXTURE_ASSET_ID bag : {TEXTURE_ASSET_ID::SEED_BAG_BLUE, TEXTURE_ASSET_ID::SEED_BAG_RED,
										 TEXTURE_ASSET_ID::SEED_BAG_YELLOW, TEXTURE_ASSET_ID::SEED_BAG_WHITE})
			{
				Entity seed = createSprite(renderer, vec2(0.f), {36.f, 42.f}, bag, registry.renderRequests.get(crow).layer);
				registry.heights.emplace(seed);
				registry.sortFollows.emplace(seed, SortFollow{crow, 0.1f});
				stolen_seeds.push_back(seed);
			} }, crow_steal_sound);
	s.call([this] { cleanup_visit_crow(); });
	// Keep dialogue skipping disabled through the final line, even after entering GAME mode
	s.allow_dialogue_skip = false;
	altar_burst_script(s, renderer, tutorial, shake_sound); // lights fly out, zoom out

	//energy clears the fog, the rumble settles
	s.call([this] {
		Mix_FadeOutChannel(CUTSCENE_SFX_CHANNEL, 2000);
		for (Entity strip : tutorial.rune_strips)
			if (!registry.fades.has(strip) || registry.fades.get(strip).speed >= 0.f)//skip the burst lights, they're already on their own quicker fade
				fade_out(strip, 2000.f);//strips power down 
	}).with()
		.tween(&renderer->fog_radius, FOG_OPEN, 2000.f).with()
		.tween(&renderer->camera_shake, 0.f, 2000.f);

	Cutscene tour = biome_tour_script(renderer, biome_fog_fade, biome_lock_closing, fog_in_sounds);
	s.steps.insert(s.steps.end(), tour.steps.begin(), tour.steps.end());

	// back on the player
	s.call([this] {
		set_intro_layers(0);
		tutorial.begin_world_reveal();
		reveal_tutorial_area(2500.f);  })
		.with()
		.tween(&renderer->element_tint, 0.f, REVEAL_MS)
		.call([this] { enter_game_from_tutorial(); })
		.wait(400.f)
		.say("The crow stole your seeds...")
		.lock_input(false);
	cutscene.play(s);
}

void WorldSystem::enter_game_from_tutorial()
{
	for (int b = 1; b < (int)Biome::COUNT; b++)
		if (!biome_unlocked[b])//in case of skip
			biome_fog_fade[b] = 1.f;
	renderer->camera_shake = 0.f;
	
	for (GrassTile &tile : registry.grassTiles.components)
	{
		tile.plantable = true;
		tile.element = Element::NEUTRAL;
		tile.charge = 0.f;
	}
	renderer->element_tint = 1.f;
	renderer->fog_radius = 100000.f;
	renderer->dream_ground = 0.f;
	cleanup_visit_crow();
	tutorial.skip();
	world_mode = WorldMode::GAME;
	stop_intro_music();
	set_flag(ProgressFlag::TUTORIAL_DONE);
	spawn_starting_enemies();
	renderer->fog_wall_locked = false;
	biome_lock_closing.fill(-1.f);

	first_visit = true;
	robbed = true;
}

void WorldSystem::show_panel(TEXTURE_ASSET_ID texture)
{
	hide_panel();
	const UIRect rect = getTutorialInstructionRect();
	panel = createSprite(renderer, rect.position + rect.size / 2.f, rect.size, texture, RENDER_LAYER::TUTORIAL_PANEL);
}

void WorldSystem::hide_panel()
{
	if (panel.has_value())
	{
		registry.remove_all_components_of(panel.value());
		panel.reset();
	}
}

bool WorldSystem::start_letter_delivery(Entity crow, vec2 landing_ground)
{
	cleanup_visit_letter();

	if (!registry.motions.has(crow) || !registry.heights.has(crow))
	{
		return false;
	}

	// Read the actual release position when this function runs
	const vec3 start = vec3(registry.motions.get(crow).position, registry.heights.get(crow).h);

	const float dir = landing_ground.x >= start.x ? 1.f : -1.f;

	const float height_scale = start.z / 220.f;
	const vec3 origin = vec3(landing_ground - vec2(10.f * dir, 0.f), 0.f);

	const vec3 right_turn = origin + vec3(100.f * dir, 0.f, 125.f * height_scale);
	const vec3 left_turn = origin + vec3(-50.f * dir, 0.f, 50.f * height_scale);
	const vec3 landing = vec3(landing_ground, 0.f);

	bezier::CubicBezierSegment first;
	first.p0 = start;
	first.p1 = start + vec3(20.f * dir, 0.f, -75.f * height_scale);
	first.p2 = right_turn - vec3(75.f * dir, 0.f, 20.f * height_scale);
	first.p3 = right_turn;

	bezier::CubicBezierSegment second;
	second.p0 = right_turn;
	second.p1 = right_turn + vec3(-20.f * dir, 0.f, -75.f * height_scale);
	second.p2 = left_turn - vec3(-75.f * dir, 0.f, 20.f * height_scale);
	second.p3 = left_turn;

	bezier::CubicBezierSegment third;
	third.p0 = left_turn;
	third.p1 = left_turn + vec3(20.f * dir, 0.f, -50.f * height_scale);
	third.p2 = landing;
	third.p3 = landing;

	Entity letter = createEvaluationLetter(renderer, vec2(start.x, start.y), start.z);

	active_visit_letter = letter;

	BezierAnimationSettings settings;
	settings.ease_in_out = true;
	settings.path.segments = {first, second, third};
	settings.segment_durations_ms = {700.f, 500.f, 400.f};

	letter_fall_id = bezier_system.add_bezier_animation(letter, settings);

	if (letter_fall_id == 0)
	{
		cleanup_visit_letter();
		return false;
	}

	play_sound(letter_fall_sound);

	return true;
}

void WorldSystem::update_letter_delivery_state()
{
	if (letter_fall_id == 0)
		return;

	const auto status = bezier_system.get_bezier_animation_status(letter_fall_id);

	if (!status || *status == BezierAnimationStatus::CANCELLED)
	{
		// Missing/cancelled animation is not a successful landing
		stop_cutscene();
		return;
	}

	if (*status == BezierAnimationStatus::COMPLETED)
	{
		// Preserve the result independently of runner record lifetime
		letter_landed = true;
		letter_fall_id = 0;
	}
}

void WorldSystem::cleanup_visit_letter()
{
	if (active_visit_letter)
	{
		registry.remove_all_components_of(*active_visit_letter);
		active_visit_letter.reset();
	}

	renderer->evaluation_letter_open = false;
	renderer->evaluation_letter_lines.clear();
	renderer->evaluation_letter_grade.clear();

	letter_close_pressed = false;
	letter_closed = false;

	letter_fall_id = 0;
	letter_landed = false;
}

void WorldSystem::open_evaluation_letter()
{
	if (!letter_landed || !active_visit_letter || !registry.motions.has(*active_visit_letter))
	{
		stop_cutscene();
		return;
	}

	letter_closed = false;
	letter_close_pressed = false;

	renderer->evaluation_letter_lines = {
		"Flower Count:",
		"Element Diversity:",
		"Decoration:",
		"Decoration Diversity:"};

	if (active_weekly_crow_day)
	{
		if (!crow_evaluation_result || crow_evaluation_result->scheduled_day != *active_weekly_crow_day)
		{
			std::cerr << "Missing or mismatched weekly evaluation\n";
			stop_cutscene();
			return;
		}

		const CrowEvaluationResult &result = *crow_evaluation_result;

		renderer->evaluation_letter_ratings = {
			result.flower_rating,
			result.element_variety_rating,
			result.decoration_rating,
			result.decoration_variety_rating};

		renderer->evaluation_letter_grade = result.grade;
	}
	else
	{
		// Keep the existing behavior for introduction/manual letters
		renderer->evaluation_letter_ratings = {
			score_system->flower_rating(),
			score_system->element_variety_rating(),
			score_system->decoration_rating(),
			score_system->decoration_variety_rating()};

		renderer->evaluation_letter_grade = score_system->evaluation_grade();
	}

	renderer->evaluation_letter_open = true;
}

void WorldSystem::close_evaluation_letter()
{
	if (!renderer->evaluation_letter_open)
		return;

	renderer->evaluation_letter_open = false;
	renderer->evaluation_letter_lines.clear();
	renderer->evaluation_letter_grade.clear();
	letter_close_pressed = false;

	// Remove the physical letter when the player closes the UI
	if (active_visit_letter)
	{
		registry.remove_all_components_of(*active_visit_letter);
		active_visit_letter.reset();
	}

	// Resume the waiting scene exactly once
	letter_closed = true;
}

void WorldSystem::draw_bezier_preview()
{
	if (!show_bezier_preview)
		return;

	// Current cutscene curve path
	auto segments = cutscene.get_bezier_preview_segments();

	// Independent animation curve
	const auto animation_segments = bezier_system.get_bezier_preview_segments();
	segments.insert(segments.end(), animation_segments.begin(), animation_segments.end());

	if (segments.empty())
		return;

	// Apply height to the screen
	const auto to_draw_position = [](const glm::vec3 &p) -> vec2
	{
		return {p.x, p.y - p.z};
	};

	// Draw line between two point
	const auto draw_line = [](vec2 a, vec2 b)
	{
		const vec2 delta = b - a;
		const float length = glm::length(delta);

		if (length <= 0.f)
			return;

		Entity line = createLine((a + b) * 0.5f, {length, 3.f});
		registry.motions.get(line).angle = std::atan2(delta.y, delta.x);
	};

	for (const auto &segment : segments)
	{
		// Approximate curve with 48 lines
		const auto samples = bezier::sample_segment_positions(segment, 48);

		for (size_t i = 1; i < samples.size(); ++i)
		{
			draw_line(
				to_draw_position(samples[i - 1]),
				to_draw_position(samples[i]));
		}

		// p0, p3: start point and end point with square
		createLine(to_draw_position(segment.p0), {12.f, 12.f});
		createLine(to_draw_position(segment.p3), {12.f, 12.f});

		// p1, p2: control point as cross
		const vec2 p1 = to_draw_position(segment.p1);
		const vec2 p2 = to_draw_position(segment.p2);

		createLine(p1, {18.f, 3.f});
		createLine(p1, {3.f, 18.f});

		createLine(p2, {18.f, 3.f});
		createLine(p2, {3.f, 18.f});
	}
}

// void WorldSystem::reset_weekly_crow_schedule()
// {
// 	pending_weekly_crow_day.reset();
// 	active_weekly_crow_day.reset();

// 	last_completed_weekly_crow_day.reset();
// 	active_crow_intro = false;

// 	crow_intro_completed = (days_passed != 0);
// 	crow_intro_mail_pending = !crow_intro_completed;

// 	weekly_crow_retry_day = 0;

// 	const int week_index = days_passed / WEEKLY_CROW_INTERVAL_DAYS;

//     next_weekly_crow_day = (week_index + 1) * WEEKLY_CROW_INTERVAL_DAYS - 1;

//     printf(
// 		"Weekly Crow schedule: current DAY %d, next visit DAY %d\n",
// 		days_passed + 1, next_weekly_crow_day + 1);
// }

void WorldSystem::queue_weekly_crow_visit_if_due()
{
	if (world_mode != WorldMode::GAME || next_weekly_crow_day < 0 ||
		pending_weekly_crow_day.has_value() || active_weekly_crow_day.has_value())
	{
		return;
	}

	if (days_passed >= next_weekly_crow_day)
	{
		pending_weekly_crow_day = next_weekly_crow_day;

		printf(
			"Weekly Crow queued: scheduled DAY %d, current DAY %d\n",
			*pending_weekly_crow_day + 1,
			days_passed + 1);
	}
}

void WorldSystem::dispatch_crow_visits(float elapsed_ms)
{
	// Wait until a visit can start safely
	if (world_mode != WorldMode::GAME ||
		renderer->menu_open || renderer->evaluation_letter_open || crafting_open ||
		cutscene.is_playing() || active_visit_crow.has_value() ||
		!registry.motions.has(player))
	{
		return;
	}
	const bool intro_due = crow_intro_mail_pending && days_passed >= 1; // morning of day 2

	const bool letter_coming = intro_due || (pending_weekly_crow_day && !active_weekly_crow_day && days_passed >= weekly_crow_retry_day);
	if (letter_coming)
	{
		// play announcement and starts timer
		if (letter_announce_ms < 0.f)
		{
			Mix_PlayChannel(-1, rating_announcement_sound, 0);
			letter_announce_ms = 2500.f;
			return;
		}

		letter_announce_ms = std::max(0.f, letter_announce_ms - elapsed_ms);
		// still waiting, crow dont visit yet
		if (letter_announce_ms > 0.f)
			return;

		// wait is over: reset for the next letter, crow visit
		letter_announce_ms = -1.f;
	}

	if (intro_due)
	{
		std::vector<std::string> lines = {"There was a note too. Something about your \"self-fulfilment\"... \"restoring the garden\"... \"a rewarding accomplishment\"... yadda yadda.",
			 "A REWARDING accomplishment. And they couldn't even send anything shiny up front. Cheap.",
			 "Not like you'd care. You've had that same blank stare since you woke up.",
			 "Oh, and they'll send one EVERY WEEK. Guess who the mailbird is. Ugh. CAW!"};
		add_weather_tip(lines);
		play_crow_visit(lines,
			true,
			{"CAW! Mail. For YOU. Delivered to MY tree.",
			 "What do you mean you don't have an address?? You live in a FIELD.",
			 "Here. Don't say I never do anything for you."});

		active_crow_intro = true;
		crow_intro_mail_pending = false;
		return;
	}

	// Weekly delivery has priority
	if (pending_weekly_crow_day && !active_weekly_crow_day && days_passed >= weekly_crow_retry_day)
	{
		const int due_day = *pending_weekly_crow_day;

		if (!prepare_weekly_crow_evaluation(due_day))
			return;

		// a different grumble each week (picked by week number, so it stays the same after a load)
		const std::vector<std::string> weekly_before[] = {
			{"CAW! Mail. AGAIN.", "Do I LOOK like a mailbird to you? Don't answer that."},
			{"Special delivery for Mr. Blank Stare.", "I read it on the way over. Obviously."},
			{"CAW! Your weekly report card.", "Frame it, eat it, I don't care. Just take it."}};
		const int week = due_day / WEEKLY_CROW_INTERVAL_DAYS;
		const int pick = week % 3;

		std::vector<std::string> lines = weekly_grade_lines(crow_evaluation_result->grade, week);
		add_weather_tip(lines);
		play_crow_visit(lines, true, weekly_before[pick]);

		active_weekly_crow_day = due_day;
		pending_weekly_crow_day.reset();

		weekly_crow_retry_day = 0;

		printf(
			"Weekly Crow started: scheduled DAY %d, current DAY %d\n",
			due_day + 1, days_passed + 1);

		return;
	}

	if (check_enemy_tips())
		return;
	
	if (!has_flag(ProgressFlag::NIGHT_TUTORIAL) && day_night_system->is_night)
	{
		set_flag(ProgressFlag::NIGHT_TUTORIAL);
		play_crow_visit(crow_lines(ProgressFlag::NIGHT_TUTORIAL));
		return;
	}

	std::vector<std::string> weather = take_weather_tip();
	if (!weather.empty())
		play_crow_visit(weather);
}

void WorldSystem::complete_weekly_crow_visit()
{
	// Introductory/manual/weather visits do not advance the schedule
	if (!active_weekly_crow_day)
		return;

	const int completed_day = *active_weekly_crow_day;

	if (!crow_evaluation_result || crow_evaluation_result->scheduled_day != completed_day)
	{
		std::cerr << "Missing or mismatched Crow evaluation result\n";
		stop_cutscene();
		return;
	}

	ScoreSaveData record;
	record.run_id = run_id;
	record.evaluation = *crow_evaluation_result;

	std::string error;
	if (!SaveSystem::saveScore(record, SCORE_PATH, error))
	{
		std::cerr << "Could not save Crow evaluation: " << error << '\n';

		// Preserve the result and requeue the unfinished visit
		stop_cutscene();
		return;
	}

	SaveSystem::printScoreData(record);

	last_completed_weekly_crow_day = completed_day;

	active_weekly_crow_day.reset();
	weekly_crow_retry_day = 0;

	// Advance from the scheduled day, not the actual completion day
	next_weekly_crow_day = completed_day + WEEKLY_CROW_INTERVAL_DAYS;

	// Skip missed dates instead of immediately replaying old visits
	while (next_weekly_crow_day <= days_passed)
	{
		next_weekly_crow_day += WEEKLY_CROW_INTERVAL_DAYS;
	}

	crow_evaluation_result.reset();

	printf(
		"Weekly Crow completed: scheduled DAY %d, next visit DAY %d\n",
		completed_day + 1, next_weekly_crow_day + 1);
}

bool WorldSystem::prepare_weekly_crow_evaluation(int scheduled_day)
{
	// A previously issued report must be reused unchanged
	if (crow_evaluation_result)
	{
		if (crow_evaluation_result->scheduled_day != scheduled_day)
		{
			std::cerr << "Crow evaluation period does not match pending visit\n";
			return false;
		}

		std::string error;
		if (!SaveSystem::validateEvaluation(*crow_evaluation_result, error))
		{
			std::cerr << "Invalid existing Crow evaluation: " << error << '\n';
			return false;
		}

		return true;
	}

	// Capture the farm only when issuing a report for the first time
	score_system->count_flowers(is_holding_object, held_object);
	score_system->count_decorations(is_holding_object, held_object);

	CrowEvaluationResult result;
	result.grading_version = 1;
	result.scheduled_day = scheduled_day;

	result.flower_count = score_system->sprouts + score_system->buds + score_system->matures;

	result.element_variety_count =
		(score_system->blue > 0) +
		(score_system->red > 0) +
		(score_system->yellow > 0) +
		(score_system->white > 0);

	result.decoration_count = score_system->decoration_count;
	result.decoration_variety_count = score_system->decoration_variety_count;

	result.flower_rating = score_system->flower_rating();
	result.element_variety_rating = score_system->element_variety_rating();
	result.decoration_rating = score_system->decoration_rating();
	result.decoration_variety_rating = score_system->decoration_variety_rating();

	result.total_score = score_system->total_score();
	result.grade = score_system->evaluation_grade();

	std::string error;
	if (!SaveSystem::validateEvaluation(result, error))
	{
		std::cerr << "Could not create Crow evaluation: " << error << '\n';
		return false;
	}

	crow_evaluation_result = result;
	return true;
}

// range ring
void WorldSystem::draw_range_ring(int range_tiles, vec2 origin)
{
	const int RANGE_DOTS = 64;
	const vec3 INVALID_COLOUR = {0.85f, 0.85f, 0.7f};
	const vec3 VALID_COLOUR = {1.f, 1.f, 1.f};

	// nothing to show or the range size not equal: remove the old ring
	if (range_tiles < 0 || range_tiles != drawn_ring_range)
	{
		while (registry.rangeDots.entities.size() > 0)
			registry.remove_all_components_of(registry.rangeDots.entities.back());
		drawn_ring_range = -1;
	}

	if (range_tiles < 0)
	{
		return;
	}

	// build the ring
	if (registry.rangeDots.entities.empty())
	{
		const float radius = range_ring_radius(range_tiles) + 0.5f * ground_tile_size;
		for (int i = 0; i < RANGE_DOTS; i++)
		{
			float a = i * 2.f * M_PI / RANGE_DOTS;
			Entity dot = Entity();
			Motion &m = registry.motions.emplace(dot);
			m.scale = {4.f, 4.f};
			registry.colors.insert(dot, INVALID_COLOUR);
			registry.renderRequests.insert(dot, {TEXTURE_ASSET_ID::TEXTURE_COUNT,
												 EFFECT_ASSET_ID::EGG,
												 GEOMETRY_BUFFER_ID::RAIN_DROP,
												 RENDER_LAYER::GROUND}); // underneath the player and anyother object
			registry.rangeDots.emplace(dot, RangeDot{radius * vec2(cos(a), sin(a))});
		}
		drawn_ring_range = range_tiles;
	}
	vec2 &target_pos = registry.motions.get(throwing_target_soil).position;
	renderer->grid_centre = target_pos;
	renderer->grid_radius = 3.f * ground_tile_size;

	// out of range: faint, smaller dots
	const bool out_of_range = glm::length(renderer->screenToWorld(mouse_pos) - origin) > range_ring_radius(range_tiles);

	for (Entity dot : registry.rangeDots.entities)
	{
		Motion &m = registry.motions.get(dot);
		m.position = origin + registry.rangeDots.get(dot).offset;
		m.scale = out_of_range ? vec2(4.f) : vec2(6.f);
		registry.colors.get(dot) = out_of_range ? INVALID_COLOUR : VALID_COLOUR;
	}
}

GrassTile *WorldSystem::tile_at(vec2 pos)
{
	const vec2 local = pos - world_bounds.min;
	if (local.x < 0.f || local.y < 0.f || local.x >= garden_columns * ground_tile_size || local.y >= garden_rows * ground_tile_size)
		return nullptr;
	const int column = (int)(local.x / ground_tile_size);
	const int row = (int)(local.y / ground_tile_size);
	auto it = grass_tile_lookup.find(row * garden_columns + column);
	if (it == grass_tile_lookup.end())
		return nullptr;
	return &registry.grassTiles.get(it->second);
}

void WorldSystem::play_crow_voice(float elapsed_ms, const std::string &line)
{
	const float CROW_SOUND_GAP_MS = 150.f;

	if (line != renderer->dialogue_text)
	{
		Mix_HaltChannel(CROW_CHANNEL);
		number_sounds_to_play = 0;

		if (!line.empty())
		{
			std::istringstream words(line);
			std::string word;
			while (words >> word)
				number_sounds_to_play++;
			number_sounds_to_play = std::max(1, number_sounds_to_play * 1 / 2);
			crow_sound_timer_ms = 0.f; // first sound right away
		}
	}

	if (number_sounds_to_play <= 0)
		return;

	crow_sound_timer_ms -= elapsed_ms;
	if (crow_sound_timer_ms > 0.f)
		return;

	// play end sound for last word
	if (number_sounds_to_play == 1)
		Mix_PlayChannel(CROW_CHANNEL, crow_end_sounds[rng() % crow_end_sounds.size()], 0);
	else
		Mix_PlayChannel(CROW_CHANNEL, crow_short_sounds[rng() % crow_short_sounds.size()], 0);
	number_sounds_to_play--;
	crow_sound_timer_ms = CROW_SOUND_GAP_MS;
}

void WorldSystem::start_intro_music()
{
	Mix_HaltChannel(INTRO_LEAD_IN_CHANNEL);
	for (int i = 0; i < (int)intro_layers.size(); i++)
		Mix_HaltChannel(INTRO_FIRST_CHANNEL + i);
	Mix_HaltChannel(CUTSCENE_SFX_CHANNEL);
	Mix_HaltMusic();

	for (float &vol : intro_layer_volumes)
		vol = 0.f;
	intro_layers_on = 0;
	intro_layers_started = false;
	intro_music_playing = true;

	Mix_Volume(INTRO_LEAD_IN_CHANNEL, MIX_MAX_VOLUME);
	if (intro_lead_in)
		Mix_PlayChannel(INTRO_LEAD_IN_CHANNEL, intro_lead_in, 0); // play once
	else
		start_intro_layers(); // no lead means skip to layers
}

void WorldSystem::start_intro_layers()
{
	intro_layers_on = max(intro_layers_on, 1);
	if (!intro_layer_volumes.empty())
		intro_layer_volumes[0] = MIX_MAX_VOLUME;

	for (int i = 0; i < (int)intro_layers.size(); i++)
	{
		Mix_Volume(INTRO_FIRST_CHANNEL + i, (int)intro_layer_volumes[i]);
		if (intro_layers[i])
			Mix_PlayChannel(INTRO_FIRST_CHANNEL + i, intro_layers[i], -1); // loop forever
	}
	intro_layers_started = true;
}

void WorldSystem::set_intro_layers(int count)
{
	intro_layers_on = count;
}

void WorldSystem::update_intro_music(float elapsed_ms)
{
	if (!intro_music_playing)
		return;

	const float duck = music_duck * (renderer->options[2] ? 0.f : 1.f);

	if (!intro_layers_started)
	{
		Mix_Volume(INTRO_LEAD_IN_CHANNEL, (int)(MIX_MAX_VOLUME * duck));
		if (!Mix_Playing(INTRO_LEAD_IN_CHANNEL))
			start_intro_layers();
		return;
	}

	const float FADE_SPEED = MIX_MAX_VOLUME / 2000.f;
	for (int i = 0; i < (int)intro_layers.size(); i++)
	{
		const float target = (i < intro_layers_on) ? MIX_MAX_VOLUME : 0.f;
		float &vol = intro_layer_volumes[i];
		if (vol < target)
			vol = std::min(vol + FADE_SPEED * elapsed_ms, target);
		else
			vol = std::max(vol - FADE_SPEED * elapsed_ms, target);
		Mix_Volume(INTRO_FIRST_CHANNEL + i, (int)(vol * duck));
	}
}

void WorldSystem::stop_intro_music()
{

	if (!intro_music_playing)
		return;
	Mix_HaltChannel(INTRO_LEAD_IN_CHANNEL);
	for (int i = 0; i < (int)intro_layers.size(); i++)
		Mix_HaltChannel(INTRO_FIRST_CHANNEL + i);
	intro_music_playing = false;
	intro_layers_started = false;

	Mix_HaltMusic();
	Mix_FadeInMusic(background_music, -1, 2000); // switches to normal one again (will likely change too)
}

void WorldSystem::update_music_duck(float elapsed_ms)
{
	const float DUCKED = 1.f / 3.f;
	const float DOWN_MS = 300.f;
	const float UP_MS = 1000.f;

	const bool talking = !renderer->dialogue_text.empty();
	if (talking || crafting_open)
		music_duck = std::max(music_duck - (1.f - DUCKED) * elapsed_ms / DOWN_MS, DUCKED);
	else
		music_duck = std::min(music_duck + (1.f - DUCKED) * elapsed_ms / UP_MS, 1.f);

	Mix_VolumeMusic((int)(MIX_MAX_VOLUME * music_duck * MUSIC_VOLUME * (renderer->options[2] ? 0.f : 1.f))); // normal song

	Mix_VolumeChunk(rain_sound, (int)(MIX_MAX_VOLUME * music_duck * RAIN_VOLUME));
	Mix_VolumeChunk(wind_sound, (int)(MIX_MAX_VOLUME * music_duck * WIND_VOLUME));
	if (heatwave_sound)
		Mix_VolumeChunk(heatwave_sound, (int)(MIX_MAX_VOLUME * music_duck * HEATWAVE_VOLUME));
	if (snow_sound)
		Mix_VolumeChunk(snow_sound, (int)(MIX_MAX_VOLUME * music_duck * SNOW_VOLUME));
}

void WorldSystem::play_item_pickup_sound()
{
	if (item_pickup_sounds.empty())
		return;
	Mix_PlayChannel(-1, item_pickup_sounds[rng() % item_pickup_sounds.size()], 0);
}

void WorldSystem::play_throw_sound()
{
	if (throw_sounds.empty())
		return;
	Mix_PlayChannel(-1, throw_sounds[rng() % throw_sounds.size()], 0);
}

void WorldSystem::play_build_sound()
{
	if (build_sounds.empty())
		return;
	Mix_PlayChannel(-1, build_sounds[rng() % build_sounds.size()], 0);
}

void WorldSystem::play_step_sound(bool low)
{
	Mix_Chunk *chunk = low ? step_low_sound : step_high_sound;
	if (chunk == nullptr)
		return;
	Mix_PlayChannel(-1, chunk, 0);
}

void WorldSystem::play_slime_eating_sound(float elapsed_ms)
{
	const float CHEW_GAP_MS = 1000.f;
	const float SLURP_GAP_MS = 1500.f;

	for (PlantEater &eater : registry.plantEaters.components)
	{
		if (eater.state != EaterState::EATING)
		{
			eater.eat_sound_timer_ms = 0.f;
			continue;
		}

		eater.eat_sound_timer_ms -= elapsed_ms;
		if (eater.eat_sound_timer_ms > 0.f)
			continue;

		if (eater.drains)
		{
			Mix_PlayChannel(-1, drainer_slurp_sounds[rng() % drainer_slurp_sounds.size()], 0);
			eater.eat_sound_timer_ms = SLURP_GAP_MS;
		}
		else
		{
			Mix_PlayChannel(-1, slime_chew_sounds[rng() % slime_chew_sounds.size()], 0);
			eater.eat_sound_timer_ms = CHEW_GAP_MS;
		}
	}
}

// pause the background music
void WorldSystem::update_pause_music()
{
	const bool paused = renderer->menu_open && !renderer->home_open;

	if (paused)
		Mix_PauseMusic();
	else
		Mix_ResumeMusic();
}

void WorldSystem::play_ui_click()
{
	Mix_PlayChannel(-1, ui_click_sound, 0);
}

// the tile a throw aimed at mouse_aiming_pos really lands on, and how far the wind moved it
Entity WorldSystem::wind_landing(vec2 &wind_offset)
{
	Entity landing_soil = throwing_target_soil;
	wind_offset = {0.f, 0.f};
	if (!particle_system->is_windy())
		return landing_soil;

	const vec2 blown_pos = mouse_aiming_pos + particle_system->get_wind_direction() * WIND_POTION_DRIFT_TILES * ground_tile_size;
	if (find_garden_tile_near(blown_pos, landing_soil))
		wind_offset = registry.motions.get(landing_soil).position - mouse_aiming_pos;
	return landing_soil;
}

// One creature per biome: wanders inside its biome and drops that biome's material
static ivec2 creator_tile_at(vec2 p) { return ivec2(glm::floor((p - world_bounds.min) / ground_tile_size)); }
static vec2 creator_tile_centre(ivec2 t) { return world_bounds.min + (vec2(t) + 0.5f) * ground_tile_size; }

// ---- Biome objects ----
const int BIOME_OBJECTS_AT_START = 20;		// per biome, on a new game (biomes are ~900 tiles)
const int MAX_BIOME_OBJECTS = 30;			// per biome; the creator stops making more at this many
const int BIOME_OBJECT_CHANCE_PERCENT = 40; // chance the creator makes one each time it stops walking

static ivec2 world_to_tile(vec2 world_pos)
{
	return ivec2(glm::floor((world_pos - world_bounds.min) / ground_tile_size));
}

// true if every tile the art covers is inside the biome: `side` tiles left/right and below, `up` tiles above
// (art stands on its tile and tall art rises above it). Tiles off the map count as outside, so nothing sits
// on the map edge or hangs over the edge of the biome looking like it's floating
static bool biome_footprint_inside(int biome, ivec2 tile, int side, int up)
{
	for (int dy = -up; dy <= side; dy++)
		for (int dx = -side; dx <= side; dx++)
			if (biome_at_tile(tile.y + dy, tile.x + dx) != (Biome)biome)
				return false;
	return true;
}

// a new biome object can go here: its whole footprint inside the biome, nothing on the tile, clear of the padlock and decorations
static bool biome_object_tile_free(int biome, ivec2 tile)
{
	// biome objects are up to ~2 tiles wide and ~2.5 tiles tall
	if (!biome_footprint_inside(biome, tile, 1, 2))
		return false;
	const ivec2 lock_tile = world_to_tile(biome_map().lock_pos[biome]);
	if (std::abs(lock_tile.x - tile.x) <= 1 && std::abs(lock_tile.y - tile.y) <= 1)
		return false;
	for (Entity m : registry.materials.entities)
		if (world_to_tile(registry.motions.get(m).position) == tile)
			return false;
	// biome objects are 1-3 tiles big, so keep free tiles between them (more around the big ones)
	for (Entity o : registry.objects.entities)
	{
		const ivec2 object_tile = world_to_tile(registry.motions.get(o).position);
		const bool big = std::abs(registry.motions.get(o).scale.x) > ground_tile_size * 1.8f;
		const int reach = registry.biomeObjects.has(o) ? (big ? 2 : 1) : 0;
		if (std::abs(object_tile.x - tile.x) <= reach && std::abs(object_tile.y - tile.y) <= reach)
			return false;
	}
	for (Entity c : registry.biomeCreators.entities)
		if (world_to_tile(registry.motions.get(c).position) == tile)
			return false;
	for (Entity d : registry.biomeDecors.entities)
	{
		const ivec2 decor_tile = world_to_tile(registry.motions.get(d).position);
		const int reach = registry.biomeDecors.get(d).big ? 1 : 0;
		if (std::abs(decor_tile.x - tile.x) <= reach && std::abs(decor_tile.y - tile.y) <= reach)
			return false;
	}
	return true;
}

static int count_biome_objects(int biome)
{
	int count = 0;
	for (const BiomeObject &o : registry.biomeObjects.components)
		if (o.biome == biome)
			count++;
	return count;
}

void WorldSystem::spawn_biome_objects()
{
	for (int b = 1; b < (int)Biome::COUNT; b++)
	{
		const std::vector<ivec2> &tiles = biome_map().tile_lists[b];
		const ivec2 creator_tile = world_to_tile(biome_center((Biome)b));
		for (int attempt = 0, placed = 0; attempt < BIOME_OBJECTS_AT_START * 30 && placed < BIOME_OBJECTS_AT_START && !tiles.empty(); attempt++)
		{
			const ivec2 tile = tiles[rand() % tiles.size()];
			// leave the creator room to stand and walk out
			if (std::abs(tile.x - creator_tile.x) <= 1 && std::abs(tile.y - creator_tile.y) <= 1)
				continue;
			if (!biome_object_tile_free(b, tile))
				continue;
			createBiomeObject(renderer, world_bounds.min + (vec2(tile) + 0.5f) * ground_tile_size, b);
			placed++;
		}
	}
}

// a biome creature can stand here: inside its biome, off the map edge, and no solid object on the tile
static bool creator_can_walk(int biome, ivec2 t)
{
	if (biome_at_tile(t.y, t.x) != (Biome)biome || t.x < 1 || t.y < 2 || t.x >= garden_columns - 1 || t.y >= garden_rows - 1)
		return false;

	const vec2 lo = world_bounds.min + vec2(t) * ground_tile_size + 4.f;
	const vec2 hi = lo + ground_tile_size - 8.f;
	for (Entity s : registry.solids.entities)
	{
		if (!registry.motions.has(s) || registry.biomeCreators.has(s))
			continue;
		const Motion &m = registry.motions.get(s);
		vec2 size = glm::abs(m.scale), offset = {0.f, 0.f};
		if (registry.colliders.has(s))
		{
			size = registry.colliders.get(s).size;
			offset = registry.colliders.get(s).offset;
		}
		const vec2 c = m.position + offset;
		if (c.x - size.x / 2.f < hi.x && c.x + size.x / 2.f > lo.x && c.y - size.y / 2.f < hi.y && c.y + size.y / 2.f > lo.y)
			return false;
	}
	return true;
}

// shortest 4-way tile path (breadth-first search), start not included; empty if the goal can't be reached
static std::vector<ivec2> find_creator_path(int biome, ivec2 start, ivec2 goal)
{
	if (start == goal || !creator_can_walk(biome, goal))
		return {};

	auto key = [](ivec2 t)
	{ return t.y * garden_columns + t.x; };
	std::unordered_map<int, int> came_from = {{key(start), -1}};
	std::vector<ivec2> open = {start};
	const ivec2 steps[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
	for (size_t i = 0; i < open.size(); i++)
	{
		const ivec2 t = open[i];
		if (t == goal)
		{
			std::vector<ivec2> path;
			for (int k = key(goal); k != key(start); k = came_from[k])
				path.push_back({k % garden_columns, k / garden_columns});
			std::reverse(path.begin(), path.end());
			return path;
		}
		for (ivec2 step : steps)
		{
			const ivec2 next = t + step;
			if (came_from.count(key(next)) || !creator_can_walk(biome, next))
				continue;
			came_from[key(next)] = key(t);
			open.push_back(next);
		}
	}
	return {};
}

void WorldSystem::update_biome_creators(float elapsed_ms)
{
	const bool active = world_mode == WorldMode::GAME && !cutscene.input_locked();
	if (!active)
	{
		for (Entity e : registry.biomeCreators.entities)
			registry.motions.get(e).velocity = {0.f, 0.f};
		return;
	}

	const float CREATOR_WALK_SPEED = 60.f;

	// make sure every biome has exactly ONE creature (new game, load, restart): add a missing one, remove extras
	for (int b = 1; b < (int)Biome::COUNT; b++)
	{
		std::vector<Entity> found;
		for (Entity e : registry.biomeCreators.entities)
			if (registry.biomeCreators.get(e).biome == b)
				found.push_back(e);
		if (found.empty())
			createBiomeCreator(renderer, biome_center((Biome)b), b, biome_creator_tint(b));
		for (size_t i = 1; i < found.size(); i++)
			registry.remove_all_components_of(found[i]);
	}

	for (Entity e : registry.biomeCreators.entities)
	{
		BiomeCreator &creator = registry.biomeCreators.get(e);
		Motion &motion = registry.motions.get(e);
		if (is_biome_locked((Biome)creator.biome))
		{
			motion.velocity = {0.f, 0.f};
			registry.animations.get(e).play = false;
			continue;
		}
		registry.animations.get(e).play = creator.moving;

		// walk so the creature's feet (not its middle) follow the tile centres
		const vec2 feet_offset = {0.f, std::abs(motion.scale.y) * 0.4f};

		if (creator.moving)
		{
			// rebuild after loading, or if something was put down on the next tile
			if (creator.path.empty() || !creator_can_walk(creator.biome, creator.path.front()))
				creator.path = find_creator_path(creator.biome, creator_tile_at(motion.position + feet_offset), creator_tile_at(creator.target + feet_offset));

			if (creator.path.empty())
			{
				creator.moving = false;
				motion.velocity = {0.f, 0.f};
				creator.timer_ms = 1500.f + rand() % 2500;
				continue;
			}

			const vec2 waypoint = creator_tile_centre(creator.path.front()) - feet_offset;
			const vec2 to_waypoint = waypoint - motion.position;
			const float distance = glm::length(to_waypoint);
			if (distance < 4.f)
			{
				motion.position = waypoint;
				motion.velocity = {0.f, 0.f};
				creator.path.erase(creator.path.begin());
				if (creator.path.empty())
				{
					creator.moving = false;
					creator.timer_ms = 1500.f + rand() % 2500;
				}
			}
			else
				motion.velocity = to_waypoint / distance * CREATOR_WALK_SPEED;
			continue;
		}

		motion.velocity = {0.f, 0.f};
		creator.timer_ms -= elapsed_ms;
		if (creator.timer_ms > 0.f)
			continue;

		// make a new breakable object on a free tile next to the creature (like the garden's object creator);
		// the player breaks them with a bomb potion to get the biome's material
		std::vector<ivec2> free_tiles;
		const int biome = creator.biome;
		if (rand() % 100 < BIOME_OBJECT_CHANCE_PERCENT && count_biome_objects(biome) < MAX_BIOME_OBJECTS)
		{
			const ivec2 here = world_to_tile(motion.position + feet_offset);
			for (int dy = -2; dy <= 2; dy++)
				for (int dx = -2; dx <= 2; dx++)
				{
					const ivec2 tile = here + ivec2(dx, dy);
					if ((dx != 0 || dy != 0) && biome_object_tile_free(biome, tile))
						free_tiles.push_back(tile);
				}
		}

		if (!free_tiles.empty())
		{
			creator.timer_ms = 1000.f;
			const ivec2 tile = free_tiles[rand() % free_tiles.size()];
			const vec2 object_pos = world_bounds.min + (vec2(tile) + 0.5f) * ground_tile_size;
			createBiomeObject(renderer, object_pos, biome); // may move component storage, so nothing uses `creator` or `motion` after this
		}
		else
		{
			const std::vector<ivec2> &tiles = biome_map().tile_lists[creator.biome];
			if (!tiles.empty())
			{
				const ivec2 tile = tiles[rand() % tiles.size()];
				std::vector<ivec2> path = find_creator_path(creator.biome, creator_tile_at(motion.position + feet_offset), tile);
				if (!path.empty())
				{
					creator.target = creator_tile_centre(tile) - feet_offset;
					creator.path = std::move(path);
					creator.moving = true;
				}
			}
		}
	}
}

WorldSystem::InventorySlot *WorldSystem::find_slot(ItemType type)
{
	for (InventorySlot &slot : ring.slots)
		if (slot.type == type)
			return &slot;
	return nullptr;
}

void WorldSystem::try_unlock_biome(Biome biome)
{
	const BiomeUnlockCost cost = get_biome_unlock_cost(biome);
	InventorySlot *seeds = find_slot(cost.seed);
	if (!seeds || seeds->count < cost.amount)
	{
		biome_lock_error_ms[(int)biome] = 2000.f;
		play_sound(lock_denied_sound);
		return;
	}

	seeds->count -= cost.amount;
	biome_unlocked[(int)biome] = true;
	biome_lock_closing[(int)biome] = 0.f; //drawn closed until the cutscene opens it
	Mix_PlayChannel(-1, menu_open_sound, 0);
	play_sound(fog_clear_sound);
	cutscene.play(biome_unlock_script(biome, biome_fog_fade[(int)biome], biome_lock_closing[(int)biome]));
}

struct BiomeDecorDef
{
	Biome biome;
	TEXTURE_ASSET_ID texture;
	vec2 art_px; // trimmed image size
	float scale;
};

// scenery only (can't be broken): one piece per biome, and it's the single biggest thing in its biome
static const BiomeDecorDef BIOME_DECOR[] = {
	{Biome::CRYSTAL, TEXTURE_ASSET_ID::DECOR_CRYSTAL_PINK, {53, 47}, 2.8f},
	{Biome::FAIRY, TEXTURE_ASSET_ID::DECOR_FAIRY_GAZEBO, {106, 112}, 1.6f},
	{Biome::UNDERWATER, TEXTURE_ASSET_ID::DECOR_UNDERWATER_STATUE, {81, 174}, 0.95f},
	{Biome::SPACE, TEXTURE_ASSET_ID::DECOR_SPACE_STAR_CYAN, {32, 29}, 4.2f}, // the cyan planet: biggest thing in space
};

// scatter decorations over each biome; same seed as the biome shapes, so a map always gets the same decorations
void WorldSystem::spawn_biome_decor()
{
	const int TILES_PER_DECOR = 225; // ~4 scenery pieces per biome; the rest is breakable objects
	std::mt19937 decor_rng(biome_map().seed + 12345u);
	auto random_int = [&](int n)
	{ return (int)(decor_rng() % (uint32_t)n); };
	auto tile_of = [](vec2 p)
	{ return ivec2(glm::floor((p - world_bounds.min) / ground_tile_size)); };

	for (int b = 1; b < (int)Biome::COUNT; b++)
	{
		std::vector<const BiomeDecorDef *> defs;
		for (const BiomeDecorDef &d : BIOME_DECOR)
			if (d.biome == (Biome)b)
				defs.push_back(&d);
		const std::vector<ivec2> &tiles = biome_map().tile_lists[b];
		if (defs.empty() || tiles.empty())
			continue;

		const ivec2 lock_tile = tile_of(biome_map().lock_pos[b]);
		const ivec2 creator_tile = tile_of(biome_center((Biome)b));
		struct Placed
		{
			ivec2 tile;
			bool big;
		};
		std::vector<Placed> placed;
		const int target = std::max((int)tiles.size() / TILES_PER_DECOR, (int)defs.size());

		auto chebyshev = [](ivec2 a, ivec2 c)
		{ return std::max(std::abs(a.x - c.x), std::abs(a.y - c.y)); };

		// tries random tiles for one decoration type; false if it can't fit anywhere
		auto try_place = [&](const BiomeDecorDef &def)
		{
			const vec2 size = def.art_px * def.scale;
			const bool big = size.x > 100.f || size.y > 120.f;
			for (int attempt = 0; attempt < 80; attempt++)
			{
				const ivec2 tile = tiles[random_int((int)tiles.size())];
				if (chebyshev(tile, lock_tile) <= 2 || chebyshev(tile, creator_tile) <= 1)
					continue;

				bool fits = true;
				// the whole piece has to be inside the biome (big ones like the gazebo cover more tiles)
				fits = big ? biome_footprint_inside(b, tile, 2, 3) : biome_footprint_inside(b, tile, 1, 2);
				for (const Placed &p : placed)
					if (chebyshev(tile, p.tile) < ((big || p.big) ? 3 : 2))
						fits = false;
				if (!fits)
					continue;

				const vec2 jitter = {(float)random_int(17) - 8.f, (float)random_int(9) + 8.f};
				const vec2 feet = world_bounds.min + (vec2(tile) + 0.5f) * ground_tile_size + jitter;

				// the whole sprite has to stay on the map, not hang off its edge
				const float margin = ground_tile_size * 0.5f;
				if (feet.x - size.x / 2.f < world_bounds.min.x + margin || feet.x + size.x / 2.f > world_bounds.max.x - margin ||
					feet.y - size.y < world_bounds.min.y + margin || feet.y + ground_tile_size * 0.5f > world_bounds.max.y - margin)
					continue;

				Entity e = createBiomeDecor(renderer, feet, def.texture, size, big);
				if (random_int(2))
					registry.motions.get(e).scale.x *= -1.f; // mirror half of them for variety
				placed.push_back({tile, big});
				return true;
			}
			return false;
		};

		// deal the types out in shuffled rounds so every type shows up before any repeats
		bool progress = true;
		while ((int)placed.size() < target && progress)
		{
			progress = false;
			std::shuffle(defs.begin(), defs.end(), decor_rng);
			for (size_t i = 0; i < defs.size() && (int)placed.size() < target; i++)
				if (try_place(*defs[i]))
					progress = true;
		}
	}
}

void WorldSystem::load_cursors()
{
	const int SCALE = 2;         
	const ivec2 HOTSPOT = {0, 0}; 

	int sheet_w, h;

	stbi_uc *data;
	if (debugging.in_debug_mode || (renderer && renderer->options[1]))
	{
		data = stbi_load(textures_path("ui/cursor.png").c_str(), &sheet_w, &h, NULL, 4);
		if (!data)
		{
			fprintf(stderr, "Could not load ui/cursor.png, keeping the normal cursor\n");
			return;
		}
	}
	else
	{
		data = stbi_load(textures_path("ui/mouse_2.png").c_str(), &sheet_w, &h, NULL, 4);
		if (!data)
		{
			fprintf(stderr, "Could not load ui/mouse_2.png, keeping the normal cursor\n");
			return;
		}
	}

	const int w = sheet_w / CURSOR_FRAMES; 
	std::vector<unsigned char> pixels(w * SCALE * h * SCALE * 4);
	for (int frame = 0; frame < CURSOR_FRAMES; frame++)
	{
		for (int y = 0; y < h * SCALE; y++)
			for (int x = 0; x < w * SCALE; x++)
			{
				const int src = ((y / SCALE) * sheet_w + frame * w + x / SCALE) * 4;
				const int dst = (y * w * SCALE + x) * 4;
				for (int c = 0; c < 4; c++) 
					pixels[dst + c] = data[src + c];
			}
		GLFWimage image = {w * SCALE, h * SCALE, pixels.data()};
		cursors[frame] = glfwCreateCursor(&image, HOTSPOT.x * SCALE, HOTSPOT.y * SCALE);
	}
	stbi_image_free(data);
	glfwSetCursor(window, cursors[0]);
}

void WorldSystem::set_fullscreen(bool on)
{
#ifdef _WIN32
	//WINDOWS
	HWND hwnd = glfwGetWin32Window(window);
	LONG_PTR style = GetWindowLongPtr(hwnd, GWL_STYLE);
	if (on)
	{
		glfwGetWindowPos(window, &windowed_x, &windowed_y); // remember where it was
		const GLFWvidmode *mode = glfwGetVideoMode(glfwGetPrimaryMonitor());
		SetWindowLongPtr(hwnd, GWL_STYLE, style & ~(WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX)); // drop the title bar
		SetWindowPos(hwnd, HWND_TOP, 0, 0, mode->width, mode->height + 1, SWP_FRAMECHANGED | SWP_SHOWWINDOW); // +1: stops the driver making it exclusive again
	}
	else
	{
		SetWindowLongPtr(hwnd, GWL_STYLE, style | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX); // title bar back
		glfwSetWindowMonitor(window, nullptr, windowed_x, windowed_y, window_width_px, window_height_px, GLFW_DONT_CARE);
	}
#else
	//MAC/LINUX
	const GLFWvidmode *mode = glfwGetVideoMode(glfwGetPrimaryMonitor());
	if (on)
	{
		glfwGetWindowPos(window, &windowed_x, &windowed_y);
		glfwSetWindowMonitor(window, glfwGetPrimaryMonitor(), 0, 0, mode->width, mode->height, GLFW_DONT_CARE);
	}
	else
		glfwSetWindowMonitor(window, nullptr, windowed_x, windowed_y, window_width_px, window_height_px, GLFW_DONT_CARE);
#endif
}

vec2 WorldSystem::to_game_coords(vec2 window_pos) const
{
	int w, h;
	glfwGetWindowSize(window, &w, &h);
	if (w == 0 || h == 0)
		return window_pos; 
	const UIRect fit = getGameFitRect(vec2(w, h));
	return (window_pos - fit.position) * vec2(window_width_px, window_height_px) / fit.size;
}

void WorldSystem::update_guide()
{
	using Guide = TutorialSystem::Guide;
	renderer->guide_visible = false;

	// while the crow talks about the weather icon, point at it
	if (cutscene.current_text() == WEATHER_ICON_LINE)
	{
		const UIRect icon = getWeatherIconRect();
		renderer->guide_visible = true;
		renderer->guide_centre = icon.position + icon.size * 0.5f;
		renderer->guide_radius = icon.size.x * 0.5f;
		return;
	}

	if (tutorial.guide == Guide::NONE || cutscene.input_locked())
		return;

	UIRect target;
	if (tutorial.guide == Guide::CRAFT)
	{
		if (!crafting_open)
		{
			if (tutorial.crafted)
			{
				tutorial.guide = Guide::NONE;
				return;
			}
			if ((tutorial.guide_item != 1 && tutorial.guide_item != 4) || !can_craft_recipe(tutorial.guide_item))
				return; // still collecting seeds: no arrow yet

			// enough seeds: point at the altar (same as USE pointing at a world spot)
			float s;
			vec2 screen = renderer->worldToScreen(tutorial.altar_pos, s);
			screen = glm::clamp(screen, vec2(60.f), vec2(window_width_px, window_height_px) - 60.f); // off screen: point from the edge
			const vec2 size = vec2(ground_tile_size * s);
			target = {screen - size * 0.5f, size};
		}
		else
		{
			const int cell = (int)(std::find(crafting_recipe_ids.begin(), crafting_recipe_ids.end(), tutorial.guide_item) - crafting_recipe_ids.begin());
			if (tutorial.crafted)
				target = getInventoryCloseRect();
			else if (renderer->crafting_selected != cell)
				target = getCraftingCellRect(cell, renderer->crafting_scroll);
			else
				target = getCraftingButtonRect();
		}
	}else if (tutorial.guide == Guide::USE)
	{
		if (crafting_open || renderer->inventory_open)
			return; // don't point through a menu

		const int ring_pos = tutorial.guide_item >= 0 ? ring_position_of(tutorial.guide_item) : NO_ITEM_EQUIPPED;
		if (tutorial.guide_item >= 0 && ring.held != tutorial.guide_item && ring_pos != NO_ITEM_EQUIPPED)
		{
			// not holding it yet: point at its ring slot (the key to press)
			const vec2 size = hud_cell_size();
			target = {hud_center() + hud_slot_offset(ring_pos) - size * 0.5f, size};
		}
		else
		{
			// holding it (or nothing needed): point at the spot in the world
			float s;
			vec2 screen = renderer->worldToScreen(tutorial.guide_world, s);
			screen = glm::clamp(screen, vec2(60.f), vec2(window_width_px, window_height_px) - 60.f); // off screen: point from the edge
			const vec2 size = vec2(ground_tile_size * s);
			target = {screen - size * 0.5f, size};
		}
	}else // EQUIP
	{
		const bool removed = tutorial.guide_remove < 0 || ring_position_of(tutorial.guide_remove) == NO_ITEM_EQUIPPED;
		const bool equipped = ring_position_of(tutorial.guide_item) != NO_ITEM_EQUIPPED;

		if (!renderer->inventory_open)
		{
			if (equipped)
			{
				tutorial.guide = Guide::NONE; 
				return;
			}
			const vec2 size = hud_cell_size(); 
			target = {hud_center() + hud_slot_offset(RING_INVENTORY_SLOT) - size * 0.5f, size};
		}
		else if (!removed)
			target = getInventoryCellRect(tutorial.guide_remove);
		else if (!equipped)
			target = getInventoryCellRect(tutorial.guide_item);
		else
			target = getInventoryCloseRect();
	}

	renderer->guide_visible = true;
	renderer->guide_centre = target.position + target.size * 0.5f;
	renderer->guide_radius = std::min(target.size.x, target.size.y) * 0.5f;
}

void WorldSystem::hide_tutorial_area()
{
	const vec2 centre = (vec2(garden_columns / 2, garden_rows / 2) + 0.5f) * ground_tile_size; //altar
	const float AREA_RADIUS = 12.f * ground_tile_size; // fog circle so trees dont poke
	RenderSystem *r = renderer;
	hidden_spawns.clear();

	auto inside = [&](Entity e)
	{ return glm::distance(registry.motions.get(e).position, centre) < AREA_RADIUS; };
	auto hide = [&](Entity e, std::function<Entity()> create)
	{
		hidden_spawns.push_back({registry.motions.get(e).position, create});
		registry.remove_all_components_of(e);
	};

	for (Entity e : std::vector<Entity>(registry.rocks.entities))
		if (inside(e))
		{
			const vec2 pos = registry.motions.get(e).position;
			const bool small = registry.rocks.get(e).small;
			hide(e, [r, pos, small] { return createRock(r, pos, small); });
		}
	for (Entity e : std::vector<Entity>(registry.mushrooms.entities))
		if (inside(e))
		{
			const vec2 pos = registry.motions.get(e).position;
			hide(e, [r, pos] { return createMushroom(r, pos); });
		}
	for (Entity e : std::vector<Entity>(registry.trees.entities))
		if (inside(e))
		{
			const vec2 pos = registry.motions.get(e).position;
			hide(e, [r, pos] { return createTree(r, pos); });
		}
	for (Entity e : std::vector<Entity>(registry.branches.entities))
		if (inside(e))
		{
			const vec2 pos = registry.motions.get(e).position;
			hide(e, [r, pos] { return createBranch(r, pos); });
		}
	for (Entity e : std::vector<Entity>(registry.seeds.entities))
		if (inside(e) && !registry.seeds.get(e).is_harvested)
		{
			const vec2 pos = registry.motions.get(e).position;
			const TEXTURE_ASSET_ID texture = registry.renderRequests.get(e).used_texture;
			hide(e, [r, pos, texture] {
				Entity seed = createSeed(r, pos);
				registry.renderRequests.get(seed).used_texture = texture;
				registry.renderRequests.get(seed).layer = RENDER_LAYER::WORLD;
				return seed;
			});
		}
}


void WorldSystem::reveal_tutorial_area(float fade_ms)
{
	const vec2 player_pos = registry.motions.get(player).position;
	for (const HiddenSpawn &h : hidden_spawns)
	{
		if (glm::distance(h.position, player_pos) < 1.5f * ground_tile_size)
			continue; 
		fade_in(h.create(), fade_ms);
	}
	hidden_spawns.clear();
}

void WorldSystem::update_weather_sound()
{
	Mix_Chunk *want = nullptr;
	if (particle_system->has_rain_particles())
		want = rain_sound;
	else if (particle_system->is_windy())
		want = wind_sound;
	else if (particle_system->is_heat())
		want = heatwave_sound;
	else if (particle_system->is_snowy())
		want = snow_sound;

	if (want == weather_sound_playing)
		return; // already playing the right one

	if (want != nullptr)
		Mix_FadeInChannel(WEATHER_CHANNEL, want, -1, WEATHER_SOUND_FADE_MS);
	else
		Mix_FadeOutChannel(WEATHER_CHANNEL, WEATHER_SOUND_FADE_MS);
	weather_sound_playing = want;
}