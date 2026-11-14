#pragma once

#include "components.hpp"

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
    std::vector<InventorySlotSaveData> slots;
    int selected_slot = -1;
};

// Held Object Data
enum class HeldObjectKind
{
    None,
    Rock,
    Seed,
    Potion,
    Mushroom,
    Branch
};

struct HeldObjectSaveData
{
    HeldObjectKind kind = HeldObjectKind::None;
    bool small = false; // Only for rock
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
};

struct WorldObjectsSaveData
{
    std::vector<RockSaveData> rocks;
    std::vector<SeedBagSaveData> seed_bags;

    std::vector<glm::vec2> mushrooms;
    std::vector<glm::vec2> trees;
    std::vector<glm::vec2> branches;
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
struct DayNightSaveData{
    int days_passed = 0;
    bool is_night = false;
    float timer_ms = 0.f; // time since the current day or night started
};

/* ===================== Full Save Data ===================== */
struct GameSaveData
{
    int version = 1;

    PlayerSaveData player;
    InventorySaveData inventory;
    HeldObjectSaveData held_object;

    WorldObjectsSaveData world_objects;
    std::vector<GrassTileSaveData> grass_tiles;
    DayNightSaveData day_night;
};