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
    Flower,
    Seed,
    Potion
};

struct HeldObjectSaveData
{
    HeldObjectKind kind = HeldObjectKind::None;

    // When implementing object save data, store the save item id
};

/* Full Save Data */
struct GameSaveData
{
    int version = 1;

    PlayerSaveData player;
    InventorySaveData inventory;
    HeldObjectSaveData held_object;
};