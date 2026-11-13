#include "save_system.hpp"
#include <iostream>
#include <fstream>

namespace SaveSystem {
    const char* itemTypeName(ItemType type)
    {
        switch (type){
            case ItemType::SEED_1:   		return "SEED_1";
            case ItemType::SEED_2:   		return "SEED_2";
            case ItemType::SEED_3:   		return "SEED_3";
            case ItemType::SEED_4:   		return "SEED_4";
            
            case ItemType::POTION_1: 		return "POTION_1";
            case ItemType::POTION_2: 		return "POTION_2";
            case ItemType::POTION_3: 		return "POTION_3";
            case ItemType::POTION_4: 		return "POTION_4";
            case ItemType::POTION_5: 		return "POTION_5";
            case ItemType::POTION_6: 		return "POTION_6";

            case ItemType::TORCH_FIRE:      return "TORCH_FIRE";
            case ItemType::TORCH_ICE:       return "TORCH_ICE";
            case ItemType::TORCH_WATER:     return "TORCH_WATER";
            case ItemType::TORCH_LIGHTNING: return "TORCH_LIGHTNING";
        }

        return "UNKNOWN_TYPE";
    }

    const char* heldObjectKindName(HeldObjectKind kind)
    {
        switch (kind){
            case HeldObjectKind::None:   return "None";
            case HeldObjectKind::Rock:   return "Rock";
            case HeldObjectKind::Flower: return "Flower";
            case HeldObjectKind::Seed:   return "Seed";
            case HeldObjectKind::Potion: return "Potion";
        }

        return "UNKNOWN_HELD_OBJECT_KIND";
    }

    void printSaveData(const GameSaveData &data)
    {
        std::cout << "======== Save Data ========" << '\n';
        std::cout
            << "Player Position : "
            << data.player.position.x << ", "
            << data.player.position.y << '\n';

        for (const auto& slot : data.inventory.slots){
            std::cout
                << "Item: " << itemTypeName(slot.type)
                << ", count: " << slot.count << '\n';
        }

        std::cout
            << "Held kind: "
            << heldObjectKindName(data.held_object.kind)
            << '\n';
    }

    nlohmann::json makeSaveJson(const GameSaveData &data)
    {
        nlohmann::json result;

        // Version Save
        result["version"] = data.version;

        // Player Save
        result["player"] = {
            {"position", {
                {"x", data.player.position.x},
                {"y", data.player.position.y}
            }},
            {"facing", data.player.facing}
        };

        // Inventory Save
        nlohmann::json slots = nlohmann::json::array();
        for (const auto& slot : data.inventory.slots){
            slots.push_back({
                {"type", itemTypeName(slot.type)},
                {"count", slot.count}
            });
        }

        result["inventory"] = {
            {"selected_slot", data.inventory.selected_slot},
            {"slots", slots}
        };

        // Held Object Save
        result["held_object"] = {
            {"kind", heldObjectKindName(data.held_object.kind)}
        };
        
        return result;
    }

    bool validateSaveData(const GameSaveData &data, std::string &error)
    {
        error.clear();

        // Save Version Check
        if (data.version != 1){
            error = "Unsupported save version (Current Version = 1)";
            return false;
        }

        // Player Position Check
        if (!std::isfinite(data.player.position.x) || !std::isfinite(data.player.position.y)){
            error = "Invalid player position";
            return false;
        }

        // Player Facing Check
        if (data.player.facing < 0 || data.player.facing > 7){
            error = "Invalid player facing";
            return false;
        }

        // Inventory Slot Range Check
        const int selected = data.inventory.selected_slot;

        if (selected < -1 ||
            (selected >= 0 &&
            static_cast<std::size_t>(selected) >= data.inventory.slots.size())) {
            error = "Invalid selected slot";
            return false;
        }

        // Inventroy Type and Count Check
        for (const auto& slot : data.inventory.slots){
            if (std::string(itemTypeName(slot.type)) == "UNKNOWN_TYPE"){
                error = "Invalid ItemType";
                return false;
            }

            if (slot.count < 0){
                error = "Invalid item count";
                return false;
            }
        }

        // Held Object Kind Check
        if (std::string(heldObjectKindName(data.held_object.kind)) == "UNKNOWN_HELD_OBJECT_KIND"){
            error = "Invalid held object kind";
            return false;
        }

        return true;
    }

    bool saveGame(const GameSaveData &data, const std::filesystem::path &path, std::string &error)
    {
        error.clear();

        // Use temp path while saving
        std::filesystem::path temp_path = path;
        temp_path += ".tmp";

        try {
            if (!validateSaveData(data, error)) return false;

            // Convert data into json format
            const std::string contents = makeSaveJson(data).dump(4);

            // Create parent_path if not exists
            if (!path.parent_path().empty()){
                std::filesystem::create_directories(path.parent_path());
            }
            
            std::ofstream file;

            // Handle exceptions in catch
            file.exceptions(std::ios::failbit | std::ios::badbit);

            // Write saving content into file
            file.open(temp_path, std::ios::binary | std::ios::trunc);
            file << contents << '\n';
            file.close();

            // Move saved data into real path from temporary path
            std::filesystem::rename(temp_path, path);
            return true;
        } catch (const std::exception& exception) {
            error = exception.what();

            std::error_code ignored;
            std::filesystem::remove(temp_path, ignored);

            return false;
        }
    }
}
