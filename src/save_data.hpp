#pragma once

#include "components.hpp"
#include <array>
#include <string>
#include <optional>

struct CrowEvaluationResult
{
    int grading_version = 1;

    // Original scheduled day, using internal days_passed
    int scheduled_day = 6;

    // Metrics captured when the report was first issued
    int flower_count = 0;
    int element_variety_count = 0;
    int decoration_count = 0;
    int decoration_variety_count = 0;

    // Four ratings: integers from 0 to 10
    int flower_rating = 0;
    int element_variety_rating = 0;
    int decoration_rating = 0;
    int decoration_variety_rating = 0;

    // Sum of ratings * 2.5
    float total_score = 0.f;

    // Preserve the issued grade across future balance changes
    std::string grade = "F";
};

struct ScoreSaveData
{
    int version = 2;
    int id = 0;
    // int total_score = 0;

    // Identifies the game that produced this evaluation.
    std::string run_id;

    // Exactly one of these must be present
    std::optional<CrowEvaluationResult> evaluation;
    std::optional<int> legacy_total_score;
};

// Player Data
struct PlayerSaveData
{
    glm::vec2 position = {0.f, 0.f};
    int facing = 4;
};

// Inventory Data
struct InventorySlotSaveData
{
    ItemType type;
    int count = 0;
};

struct InventorySaveData
{
    static constexpr int LOADOUT_SIZE = 8;
    std::vector<InventorySlotSaveData> slots;
    int selected_slot = -1;   // Sole held/selected item identity; count remains in slots.
    std::vector<int> loadout; // empty in older saves
};

/* ===================== World Object Data ===================== */
// Rock placed in the world
struct RockSaveData
{
    glm::vec2 position = {0.f, 0.f};
    bool small = false;
};

// Seed bags placed in the world
struct SeedBagSaveData
{
    glm::vec2 position = {0.f, 0.f};
    ItemType seed_type = ItemType::SEED_1;
    int amount = 1;
    float pickup_delay_ms = 500.f; // Legacy saves used createSeed's default delay.
    bool collecting = false;
};

struct FenceGateSaveData
{
    glm::vec2 position = {0.f, 0.f};
    bool open = false;
};

struct WorldObjectsSaveData
{
    std::vector<RockSaveData> rocks;
    std::vector<SeedBagSaveData> seed_bags;

    std::vector<glm::vec2> mushrooms;
    std::vector<glm::vec2> trees;
    std::vector<glm::vec2> branches;
    std::vector<glm::vec2> biome_objects; // which biome comes from the position (biome map is rebuilt from the seed)
    std::vector<glm::vec2> fences;
    std::vector<glm::vec2> wood_paths;
    std::vector<glm::vec2> beds;
    std::vector<glm::vec2> stone_pots;
    std::vector<glm::vec2> christmas_trees;
    std::vector<glm::vec2> wood_benches;
    std::vector<glm::vec2> picnic_baskets;
    std::vector<glm::vec2> picnic_blankets;
    std::vector<glm::vec2> stone_benches;
    std::vector<glm::vec2> prayer_statues;
    std::vector<glm::vec2> ponds;
    std::vector<glm::vec2> birdhouses;
    std::vector<glm::vec2> floating_crystals;
    std::vector<glm::vec2> frog_statues;
    std::vector<glm::vec2> orb_man_statues;
    std::vector<FenceGateSaveData> fence_gates;
    std::vector<glm::vec2> banner_crows;
    std::vector<glm::vec2> banner_crystals;
    std::vector<glm::vec2> banner_hearts;
    std::vector<glm::vec2> banner_mushrooms;
    std::vector<glm::vec2> banner_spaces;
    std::vector<glm::vec2> banner_squids;
    std::vector<glm::vec2> crystal_balls;
    std::vector<glm::vec2> crystal_shelves;
    std::vector<glm::vec2> rune_stones;
    std::vector<glm::vec2> thrones;
    std::vector<glm::vec2> wells;
    std::vector<glm::vec2> silver_fire_trophies;
    std::vector<glm::vec2> silver_ice_trophies;
    std::vector<glm::vec2> silver_lightning_trophies;
    std::vector<glm::vec2> silver_water_trophies;
    std::vector<glm::vec2> gold_fire_trophies;
    std::vector<glm::vec2> gold_ice_trophies;
    std::vector<glm::vec2> gold_lightning_trophies;
    std::vector<glm::vec2> gold_water_trophies;
    std::vector<glm::vec2> final_trophies;
};

// Grass Element
struct GrassTileSaveData
{
    int row = 0;
    int col = 0;
    Element element = Element::NEUTRAL;
    float charge = 0.f;
};

// Day and Night Cycle
struct DayNightSaveData
{
    int days_passed = 0;
    bool is_night = false;
    float timer_ms = 0.f; // time since the current day or night started
};

/* ===================== AI Save Data ===================== */

struct PathSaveData
{
    std::vector<glm::ivec2> tiles;
    int index = 0; // Next waypoint index; tiles.size() means finished
};

struct PlantEaterSaveData
{
    glm::vec2 position = {0.f, 0.f};

    // State
    EaterState state = EaterState::SPAWNING;
    float timer_ms = 0.f;
    bool spawn_offscreen = false;
    bool drains = false;

    // Drives
    float hunger = 0.5f;
    float fear = 0.f;

    // Target: save-file ID, not a runtime Entity ID
    int target_flower_id = 0; // 0 = no target
    glm::ivec2 target_tile = {-1, -1};

    // Awareness
    glm::vec2 last_known_player_tile = {-1.f, -1.f};
    float confidence = 0.f;

    // Movement
    PathSaveData path;

    // Pending interaction
    bool shooed = false;
};

struct ObstacleCreatorSaveData
{
    glm::vec2 position = {0.f, 0.f};

    // State
    CreatorState state = CreatorState::SPAWNING;
    float timer_ms = 0.f;
    bool spawn_offscreen = false;

    // Movement
    PathSaveData path;

    // Pending interaction
    bool fed = false;
};

struct AISaveData
{
    std::vector<PlantEaterSaveData> plant_eaters;
    std::vector<ObstacleCreatorSaveData> obstacle_creators;

    // Shared learned behavior
    std::vector<float> type_preferences;
    std::vector<float> zone_shoo_memory;
};

/* ===================== Flower Save Data ===================== */

struct FlowerSaveData
{
    // Save-file ID, not a runtime Entity ID.
    int id = 0; // Capture assigns unique IDs starting from 1.

    glm::vec2 position = {0.f, 0.f};
    TEXTURE_ASSET_ID mature_texture = TEXTURE_ASSET_ID::FLOWER_BLUE;
    GrowthStage stage = GrowthStage::SPROUT;

    float growth_timer_ms = 0.f;
    float seed_spawn_timer_ms = 0.f;
    bool growth_paused = false;
    int next_seed_slot = 0;
};

struct HarvestedSeedSaveData
{
    glm::vec2 position = {0.f, 0.f};
    // An unfinished visual arc is restored grounded at its logical destination.
    std::optional<glm::vec2> landing_position;
    ItemType seed_type = ItemType::SEED_1;
    int amount = 1;

    float pickup_delay_ms = 0.f;
    bool collecting = false;

    // Save-file flower ID; 0 means the source flower no longer exists.
    int source_flower_id = 0;
};

/* ===================== Torches Save Data ===================== */

struct TorchSaveData
{
    glm::vec2 position = {0.f, 0.f};
    Element element = Element::FIRE;
};

/* ===================== Materials Save Data ===================== */
struct MaterialSaveData
{
    glm::vec2 position = {0.f, 0.f};
    MaterialType type = MaterialType::STONE;
    int amount = 1;

    float pickup_delay_ms = 0.f;
    bool collecting = false;
};

/* ===================== Biome Creator Save Data ===================== */
struct BiomeCreatorSaveData
{
    int biome = 1; // Biome value from biome_system.hpp (1-4, never GARDEN)
    glm::vec2 position = {0.f, 0.f};
    glm::vec2 target = {0.f, 0.f};
    float timer_ms = 0.f;
    bool moving = false;
};

/* ===================== Biome Save Data ===================== */
// The seed rebuilds the biome shapes, padlock spots and decorations exactly, so only it is saved
struct BiomeSaveData
{
    int seed = 0;              // 0 = older save or new game, a fresh map is generated
    std::vector<int> unlocked; // Biome values (1-4) the player has opened
};

/* ===================== Crow Save Data ===================== */
struct CrowSaveData
{
    // All dates use internal days_passed: DAY 7 == 6.
    int next_weekly_crow_day = 6;

    std::optional<int> pending_weekly_crow_day; // Original scheduled day of an unfinished evaluation
    int weekly_crow_retry_day = 0;              // 0 means no retry delay
    std::optional<int> last_completed_weekly_crow_day;
    bool crow_intro_completed = false;

    std::optional<CrowEvaluationResult> issued_result;
};

/* ===================== Tutorial Progress Save Data ===================== */
struct TutorialProgressSaveData
{
    bool rain_tutorial = false;
    bool wind_tutorial = false;
    bool snow_tutorial = false;
    bool heatwave_tutorial = false;
    bool lightning_tutorial = false;
    bool eater_tutorial = false;
    bool drainer_tutorial = false;
    bool creator_tutorial = false;
    bool night_tutorial = false;
};

/* ===================== In-flight Potion Save Data ===================== */
struct PotionFlightSaveData
{
    glm::ivec2 target_tile = {-1, -1}; // x = column, y = row
    glm::vec2 start_pos = {0.f, 0.f};
    glm::vec2 velocity = {0.f, 0.f};
    float elapsed_seconds = 0.f;

    glm::vec2 wind_offset = {0.f, 0.f};

    Element target_element = Element::NEUTRAL;

    bool destroys_obstacles = false;
    bool destroys_flowers = false;
    bool splatters = false;
};

/* ===================== Full Save Data ===================== */
struct GameSaveData
{
    int version = 2;

    // Stable identity of this game across saves and loads.
    std::string run_id;

    // Game Timer
    // float time_left_ms = 0.f;

    PlayerSaveData player;
    InventorySaveData inventory;

    WorldObjectsSaveData world_objects;
    std::vector<GrassTileSaveData> grass_tiles;
    DayNightSaveData day_night;
    std::string weather = "SUNNY"; // Default for saves made before weather was persisted.

    AISaveData ai;

    std::vector<FlowerSaveData> flowers;
    std::vector<HarvestedSeedSaveData> harvested_seeds;

    std::vector<TorchSaveData> torches;

    // Order matches MaterialType
    std::array<int, MATERIAL_TYPE_COUNT> material_counts{};
    std::vector<MaterialSaveData> materials;

    std::vector<BiomeCreatorSaveData> biome_creators; // empty in older saves
    BiomeSaveData biomes;                             // missing in older saves

    CrowSaveData crow;
    TutorialProgressSaveData tutorial_progress;
    std::optional<PotionFlightSaveData> potion_flight; // absent once landed or before a throw
};
