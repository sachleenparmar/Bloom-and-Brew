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
            case HeldObjectKind::None:      return "None";
            case HeldObjectKind::Rock:      return "Rock";
            case HeldObjectKind::Seed:      return "Seed";
            case HeldObjectKind::Potion:    return "Potion";
            case HeldObjectKind::Mushroom:  return "Mushroom";
            case HeldObjectKind::Branch:    return "Branch";
        }

        return "UNKNOWN_HELD_OBJECT_KIND";
    }

    const char* elementName(Element element)
    {
        switch (element)
        {
            case Element::NEUTRAL:   return "NEUTRAL";
            case Element::FIRE:      return "FIRE";
            case Element::ICE:       return "ICE";
            case Element::WATER:     return "WATER";
            case Element::LIGHTNING: return "LIGHTNING";
            case Element::REPELLANT: return "REPELLANT";
        }

        return "UNKNOWN_ELEMENT";
    }

    const char* eaterStateName(EaterState state)
    {
        switch (state)
        {
            case EaterState::SPAWNING:   return "SPAWNING";
            case EaterState::EVALUATING: return "EVALUATING";
            case EaterState::MOVING:     return "MOVING";
            case EaterState::EATING:     return "EATING";
            case EaterState::LEAVING:    return "LEAVING";
            case EaterState::FLEEING:    return "FLEEING";
            case EaterState::RETREATING: return "RETREATING";
        }

        return "UNKNOWN_EATER_STATE";
    }

    const char* creatorStateName(CreatorState state)
    {
        switch (state)
        {
            case CreatorState::SPAWNING: return "SPAWNING";
            case CreatorState::IDLE:     return "IDLE";
            case CreatorState::WANDERING:return "WANDERING";
            case CreatorState::DIGGING:  return "DIGGING";
            case CreatorState::SLEEPING: return "SLEEPING";
        }

        return "UNKNOWN_CREATOR_STATE";
    }

    void printSaveData(const GameSaveData &data)
    {
        std::cout << "======== CURRENT DATA ========" << '\n';

        // Player
        std::cout
            << "Player Position : "
            << data.player.position.x << ", "
            << data.player.position.y << '\n';

        // Inventory
        for (const auto& slot : data.inventory.slots){
            std::cout
                << "Item: " << itemTypeName(slot.type)
                << ", count: " << slot.count << '\n';
        }

        // Held Item
        std::cout
            << "Held kind: "
            << heldObjectKindName(data.held_object.kind)
            << '\n';

        std::cout << "======== World Objects ========\n";

        // Rock
        for (const auto& rock : data.world_objects.rocks){
            std::cout << "Rock: (" << rock.position.x << ", " << rock.position.y
                    << "), small=" << rock.small << '\n';
        }

        // Seed Bags
        for (const auto& bag : data.world_objects.seed_bags){
            std::cout << "Seed bag: " << itemTypeName(bag.seed_type)
                    << " x" << bag.amount
                    << " at (" << bag.position.x << ", " << bag.position.y << ")\n";
        }

        // Mushrooms
        for (const auto& position : data.world_objects.mushrooms){
            std::cout << "Mushroom: (" << position.x << ", " << position.y << ")\n";
        }

        // Trees
        for (const auto& position : data.world_objects.trees){
            std::cout << "Tree: (" << position.x << ", " << position.y << ")\n";
        }

        // Branches
        for (const auto& position : data.world_objects.branches){
            std::cout << "Branch: (" << position.x << ", " << position.y << ")\n";
        }

        // Garden tile elements
        std::cout << "======== Grass Tiles ========\n";
        std::cout << "Saved tiles: " << data.grass_tiles.size() << '\n';

        for (const GrassTileSaveData& tile : data.grass_tiles)
        {
            std::cout << "Tile: (row=" << tile.row << ", col=" << tile.col
                    << "), element = " << elementName(tile.element)
                    << ", charge = " << tile.charge
                    << '\n';
        }

        // Day and Night
        std::cout << "======== Current Time  ========\n";
        std::cout
            << "Day " << data.day_night.days_passed
            << ", " << (data.day_night.is_night ? "Night" : "Day")
            << ", Time: " << data.day_night.timer_ms
            << '\n';

        // Plant eaters and drainers
        std::cout << "======== Plant Eaters / Drainers ========\n";
        std::cout << "Count: " << data.ai.plant_eaters.size() << '\n';

        for (const PlantEaterSaveData& eater : data.ai.plant_eaters){
            std::cout
                << (eater.drains ? "Drainer" : "Eater")
                << ": position=(" << eater.position.x << ", " << eater.position.y << ")"
                << ", state=" << eaterStateName(eater.state)
                << ", timer_ms=" << eater.timer_ms
                << ", spawn_offscreen=" << eater.spawn_offscreen
                << '\n';

            std::cout
                << "  hunger=" << eater.hunger
                << ", fear=" << eater.fear
                << ", confidence=" << eater.confidence
                << ", shooed=" << eater.shooed
                << '\n';

            std::cout
                << "  target_flower_id=" << eater.target_flower_id
                << ", target_tile=("<< eater.target_tile.x << ", " << eater.target_tile.y << ")"
                << ", last_known_player_tile=("<< eater.last_known_player_tile.x << ", " << eater.last_known_player_tile.y << ")"
                << '\n';

            std::cout
                << "  path index=" << eater.path.index
                << ", tiles=" << eater.path.tiles.size() << ':';

            for (const glm::ivec2& tile : eater.path.tiles){
                std::cout << " (" << tile.x << ", " << tile.y << ")";
            }
            std::cout << '\n';
        }

        // Obstacle creators
        std::cout << "======== Obstacle Creators ========\n";
        std::cout << "Count: " << data.ai.obstacle_creators.size() << '\n';

        for (const ObstacleCreatorSaveData& creator : data.ai.obstacle_creators){
            std::cout
                << "Creator: position=("
                << creator.position.x << ", " << creator.position.y << ")"
                << ", state=" << creatorStateName(creator.state)
                << ", timer_ms=" << creator.timer_ms
                << ", spawn_offscreen=" << creator.spawn_offscreen
                << ", fed=" << creator.fed
                << '\n';

            std::cout
                << "  path index=" << creator.path.index
                << ", tiles=" << creator.path.tiles.size() << ':';

            for (const glm::ivec2& tile : creator.path.tiles){
                std::cout << " (" << tile.x << ", " << tile.y << ")";
            }
            std::cout << '\n';
        }

        // Shared AI memory
        std::cout << "======== AI Memory ========\n";
        std::cout << "Type preferences: " << data.ai.type_preferences.size() << " entries (non-zero values below)\n";

        for (std::size_t i = 0; i < data.ai.type_preferences.size(); ++i){
            if (data.ai.type_preferences[i] != 0.f){
                std::cout
                    << "  texture[" << i << "]="
                    << data.ai.type_preferences[i] << '\n';
            }
        }

        std::cout
            << "Zone shoo memory: " << data.ai.zone_shoo_memory.size()
            << " entries (non-zero values below)\n";

        for (std::size_t i = 0; i < data.ai.zone_shoo_memory.size(); ++i)
        {
            if (data.ai.zone_shoo_memory[i] != 0.f)
            {
                std::cout
                    << "  zone[" << i << "]="
                    << data.ai.zone_shoo_memory[i] << '\n';
            }
        }
    }

    nlohmann::json makePathJson(const PathSaveData& path)
    {
        nlohmann::json tiles = nlohmann::json::array();

        for (const glm::ivec2& tile : path.tiles){
            tiles.push_back({{"x", tile.x}, {"y", tile.y}});
        }

        return {
            {"tiles", tiles},
            {"index", path.index}
        };
    }

    nlohmann::json makeSaveJson(const GameSaveData &data)
    {
        nlohmann::json result;

        // Version Save
        result["version"] = data.version;

        // Player Save
        result["player"] = {
            {"position", {{"x", data.player.position.x}, {"y", data.player.position.y}}},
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
            {"kind", heldObjectKindName(data.held_object.kind)},
            {"small", data.held_object.small}
        };

        // World Objects Save
        result["world_objects"] = {
            {"rocks", nlohmann::json::array()},
            {"seed_bags", nlohmann::json::array()},
            {"mushrooms", nlohmann::json::array()},
            {"trees", nlohmann::json::array()},
            {"branches", nlohmann::json::array()}
        };

        auto& world = result["world_objects"];

        // Rocks
        for (const auto& rock : data.world_objects.rocks){
            world["rocks"].push_back({
                {"position", {{"x", rock.position.x},{"y", rock.position.y}}},
                {"small", rock.small}
            });
        }

        // Seed bags
        for (const auto& bag : data.world_objects.seed_bags){
            world["seed_bags"].push_back({
                {"position", {{"x", bag.position.x},{"y", bag.position.y}}},
                {"seed_type", itemTypeName(bag.seed_type)},
                {"amount", bag.amount}
            });
        }

        // Mushrooms
        for (const auto& position : data.world_objects.mushrooms){
            world["mushrooms"].push_back({
                {"position", {{"x", position.x},{"y", position.y}}}
            });
        }

        // Trees
        for (const auto& position : data.world_objects.trees){
            world["trees"].push_back({
                {"position", {{"x", position.x},{"y", position.y}}}
            });
        }

        // Branches
        for (const auto& position : data.world_objects.branches){
            world["branches"].push_back({
                {"position", {{"x", position.x},{"y", position.y}}}
            });
        }

        // Garden tile elements
        result["grass_tiles"] = nlohmann::json::array();

        for (const GrassTileSaveData& tile : data.grass_tiles)
        {
            result["grass_tiles"].push_back({
                {"row", tile.row},
                {"col", tile.col},
                {"element", elementName(tile.element)},
                {"charge", tile.charge}
            });
        }

        // Day and Night
        result["day_night"] = {
            {"days_passed", data.day_night.days_passed},
            {"is_night", data.day_night.is_night},
            {"timer_ms", data.day_night.timer_ms}
        };

        // AI
        result["ai"] = {
            {"plant_eaters", nlohmann::json::array()},
            {"obstacle_creators", nlohmann::json::array()},
            {"type_preferences", data.ai.type_preferences},
            {"zone_shoo_memory", data.ai.zone_shoo_memory}
        };

        auto& ai = result["ai"];

        // Plant eaters and drainers
        for (const PlantEaterSaveData& eater : data.ai.plant_eaters)
        {
            ai["plant_eaters"].push_back({
                {"position", {{"x", eater.position.x}, {"y", eater.position.y}}},

                {"state", eaterStateName(eater.state)},
                {"timer_ms", eater.timer_ms},
                {"spawn_offscreen", eater.spawn_offscreen},
                {"drains", eater.drains},

                {"hunger", eater.hunger},
                {"fear", eater.fear},

                {"target_flower_id", eater.target_flower_id},
                {"target_tile", {{"x", eater.target_tile.x}, {"y", eater.target_tile.y}}},

                {"last_known_player_tile", {{"x", eater.last_known_player_tile.x}, {"y", eater.last_known_player_tile.y}}},
                {"confidence", eater.confidence},

                {"path", makePathJson(eater.path)},
                {"shooed", eater.shooed}
            });
        }

        // Obstacle creators
        for (const ObstacleCreatorSaveData& creator : data.ai.obstacle_creators)
        {
            ai["obstacle_creators"].push_back({
                {"position", {{"x", creator.position.x}, {"y", creator.position.y}}},

                {"state", creatorStateName(creator.state)},
                {"timer_ms", creator.timer_ms},
                {"spawn_offscreen", creator.spawn_offscreen},

                {"path", makePathJson(creator.path)},
                {"fed", creator.fed}
            });
        }
        
        return result;
    }

    bool validatePosition(const glm::vec2& position, const char* field, std::string& error) {
        if (!std::isfinite(position.x) ||!std::isfinite(position.y)) {
            error = std::string("Invalid position: ") + field;
            return false;
        }

        return true;
    }

    bool validatePositions(const std::vector<glm::vec2>& positions, const char* field, std::string& error){
        for (const auto& position : positions) {
            if (!validatePosition(position, field, error)) return false;
        }

        return true;
    }

    bool validateGrassTiles(const std::vector<GrassTileSaveData> &tiles, std::string &error)
    {
        for (const GrassTileSaveData& tile : tiles){
            // Row & column Range Check
            if (tile.row < 0 || tile.row >= garden_rows ||
                tile.col < 0 || tile.col >= garden_columns){
                error = "Grass tile position out of range";
                return false;
            }

            // Element Validity Check
            if (std::string(elementName(tile.element)) == "UNKNOWN_ELEMENT"){
                error = "Invalid grass tile element";
                return false;
            }

            // Charge Float Check
            if (tile.charge < 0 || tile.charge > TILE_CHARGE_MAX){
                error = "Grass tile charge is out of range";
                return false;
            }
        }

        return true;
    }

    bool validatePath(const PathSaveData& path, int grid_width, int grid_height, std::string& error)
    {
        if (path.index < 0 || static_cast<std::size_t>(path.index) > path.tiles.size()) {
            error = "Invalid AI path index";
            return false;
        }

        for (const glm::ivec2& tile : path.tiles) {
            if (tile.x < 0 || tile.x >= grid_width || tile.y < 0 || tile.y >= grid_height) {
                error = "AI path tile is out of range";
                return false;
            }
        }

        return true;
    }

    bool validateUnitValue(float value, const char* field, std::string& error)
    {
        if (!std::isfinite(value) || value < 0.f || value > 1.f){
            error = std::string("Invalid AI value: ") + field;
            return false;
        }

        return true;
    }

    bool validateMemory(const std::vector<float>& values, std::size_t expected_size, const char* field, std::string& error)
    {
        // Empty memories are valid before the first AI update
        if (!values.empty() && values.size() != expected_size){
            error = std::string("Invalid AI memory size: ") + field;
            return false;
        }

        for (float value : values){
            if (!validateUnitValue(value, field, error))
                return false;
        }

        return true;
    }

    bool validateAI(const AISaveData& ai, std::string& error)
    {
        // Match AISystem::rebuild_nav().
        const int grid_width = static_cast<int>(std::floor((world_bounds.max.x - world_bounds.min.x) / ground_tile_size));
        const int grid_height = static_cast<int>(std::floor((world_bounds.max.y - world_bounds.min.y) / ground_tile_size));

        if (grid_width <= 0 || grid_height <= 0){
            error = "Invalid AI grid dimensions";
            return false;
        }

        // Plant eaters and drainers
        for (const PlantEaterSaveData& eater : ai.plant_eaters){
            if (!validatePosition(eater.position, "plant_eater.position", error))
                return false;

            if (std::string(eaterStateName(eater.state)) == "UNKNOWN_EATER_STATE"){
                error = "Invalid plant eater state";
                return false;
            }

            // Negative residual timers can occur after state transitions.
            if (!std::isfinite(eater.timer_ms)){
                error = "Invalid plant eater timer";
                return false;
            }

            if (!validateUnitValue(eater.hunger, "plant_eater.hunger", error))
                return false;

            if (!validateUnitValue(eater.fear, "plant_eater.fear", error))
                return false;

            if (!validateUnitValue(eater.confidence, "plant_eater.confidence", error))
                return false;

            if (!validatePosition(eater.last_known_player_tile, "plant_eater.last_known_player_tile", error))
                return false;
        

            if (eater.target_flower_id < 0){
                error = "Invalid target flower ID";
                return false;
            }

            const bool no_target_tile = eater.target_tile.x == -1 && eater.target_tile.y == -1;

            const bool valid_target_tile =
                eater.target_tile.x >= 0 && eater.target_tile.x < grid_width &&
                eater.target_tile.y >= 0 && eater.target_tile.y < grid_height;

            if (!no_target_tile && !valid_target_tile){
                error = "Invalid plant eater target tile";
                return false;
            }

            if (!validatePath(eater.path, grid_width, grid_height, error))
                return false;
        }

        // Obstacle creators
        for (const ObstacleCreatorSaveData& creator : ai.obstacle_creators){
            if (!validatePosition(creator.position, "obstacle_creator.position", error))
                return false;

            if (std::string(creatorStateName(creator.state)) == "UNKNOWN_CREATOR_STATE"){
                error = "Invalid obstacle creator state";
                return false;
            }

            if (!std::isfinite(creator.timer_ms)){
                error = "Invalid obstacle creator timer";
                return false;
            }

            if (!validatePath(creator.path, grid_width, grid_height, error))
                return false;
        }

        if (!validateMemory(ai.type_preferences, static_cast<std::size_t>(texture_count), "type_preferences", error))
            return false;

        const int zones_width = (grid_width + AI_ZONE_SIZE - 1) / AI_ZONE_SIZE;
        const int zones_height = (grid_height + AI_ZONE_SIZE - 1) / AI_ZONE_SIZE;
        const std::size_t zone_count = static_cast<std::size_t>(zones_width) * static_cast<std::size_t>(zones_height);

        if (!validateMemory(ai.zone_shoo_memory, zone_count, "zone_shoo_memory", error))
            return false;

        return true;
    }

    bool validateSaveData(const GameSaveData &data, std::string &error)
    {
        error.clear();

        // Save Version Check
        if (data.version != CURRENT_SAVE_VERSION){
            error = "Unsupported save version (Current Version = 1)";
            return false;
        }

        // Player Position Check
        if (!validatePosition(data.player.position, "player", error)) return false;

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

        // Rock Position Check
        for (const auto& rock : data.world_objects.rocks){
            if (!validatePosition(rock.position, "rocks", error))
                return false;
        }

        // Seed Bag
        for (const auto& bag : data.world_objects.seed_bags){
            // Seed Bag Position Check
            if (!validatePosition(bag.position, "seed_bags", error))
                return false;

            // Seed Type Check
            switch (bag.seed_type){
                case ItemType::SEED_1:
                case ItemType::SEED_2:
                case ItemType::SEED_3:
                case ItemType::SEED_4:
                    break;

                default:
                    error = "Invalid seed bag type";
                    return false;
            }

            // Seed Amount Check
            if (bag.amount <= 0){
                error = "Seed bag amount must be positive";
                return false;
            }
        }

        // Mushrooms, Trees, Branches Position Check
        if (!validatePositions(data.world_objects.mushrooms, "mushrooms", error)) return false;
        if (!validatePositions(data.world_objects.trees, "trees", error)) return false;
        if (!validatePositions(data.world_objects.branches, "branches", error)) return false;

        // Garden tiles
        if (!validateGrassTiles(data.grass_tiles, error)) return false;

        // Day and Night
        const DayNightSaveData& day_night = data.day_night;
        if (day_night.days_passed < 0){
            error = "Invalid day count";
            return false;
        }

        if (day_night.timer_ms < 0 || day_night.timer_ms > DAY_NIGHT_SWITCH_MS){
            error = "Invalid day and night timer";
            return false;
        }

        // AI
        if (!validateAI(data.ai, error))
            return false;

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

    bool readJsonInt(const nlohmann::json &value, int &out, const char *field, std::string &error)
    {
        // Integer value check
        if (!value.is_number_integer()){
            error = std::string("Expected integer: ") + field;
            return false;
        }

        // Value Range Check
        if (value.is_number_unsigned()){
            const auto number = value.get<nlohmann::json::number_unsigned_t>();

            if (number <= std::numeric_limits<int>::max()){
                out = static_cast<int>(number);
                return true;
            }
        } else {
            const auto number = value.get<nlohmann::json::number_integer_t>();

            if (number >= std::numeric_limits<int>::min() && number <= std::numeric_limits<int>::max()){
                out = static_cast<int>(number);
                return true;
            }
        }

        error = std::string("Integer out of range: ") + field;
        return false;
    }

    bool readJsonFloat(const nlohmann::json &value, float &out, const char *field, std::string &error)
    {
        // Number Check
        if (!value.is_number()){
            error = std::string("Expected number: ") + field;
            return false;
        }

        // Float Range Check
        const double number = value.get<double>();      // nlohmann::json store real numbers with double
        const double limit = std::numeric_limits<float>::max();

        if (!std::isfinite(number) || number < -limit || number > limit){
            error = std::string("Invalid number: ") + field;
            return false;
        }

        out = static_cast<float>(number);
        return true;
    }

    bool readJsonPosition(const nlohmann::json& value, glm::vec2& out, const char* field, std::string& error)
    {
        // Object Check
        if (!value.is_object()){
            error = std::string("Expected position object: ") + field;
            return false;
        }

        // X, Y Float Check
        const std::string x_field = std::string(field) + ".x";
        const std::string y_field = std::string(field) + ".y";

        return readJsonFloat(value.at("x"), out.x, x_field.c_str(), error)
            && readJsonFloat(value.at("y"), out.y, y_field.c_str(), error);
    }

    bool readJsonPositions(const nlohmann::json &values, std::vector<glm::vec2> &out, const char *field, std::string &error)
    {
        // Object Array Check
        if (!values.is_array()){
            error = std::string("Expected array: ") + field;
            return false;
        }

        // Position check for each objects
        const std::string position_field = std::string(field) + ".position";

        for (const auto& value : values){
            glm::vec2 position{0.f, 0.f};

            if (!readJsonPosition(value.at("position"), position, position_field.c_str(), error)){
                return false;
            }

            out.push_back(position);
        }

        return true;
    }

    bool loadGame(GameSaveData &out_data, const std::filesystem::path &path, std::string &error)
    {
        error.clear();

        try {
            std::ifstream file(path, std::ios::binary);

            if (!file.is_open()){
                error = "Could not open save file";
                return false;
            }

            file.exceptions(std::ios::badbit);

            const nlohmann::json root = nlohmann::json::parse(file);

            GameSaveData loaded;

            // Version Load
            if (!readJsonInt(root.at("version"), loaded.version, "version", error))
                return false;

            if (loaded.version != CURRENT_SAVE_VERSION) {
                error = "Unsupported save version";
                return false;
            }

            // Player Load
            const auto& player = root.at("player");
            const auto& position = player.at("position");

            if (!readJsonFloat(position.at("x"), loaded.player.position.x, "player.position.x", error))
                return false;

            if (!readJsonFloat(position.at("y"), loaded.player.position.y,"player.position.y", error))
                return false;

            if (!readJsonInt(player.at("facing"), loaded.player.facing,"player.facing", error))
                return false;

            // Inventory Load
            const auto& inventory = root.at("inventory");

            if (!readJsonInt(inventory.at("selected_slot"), loaded.inventory.selected_slot, "inventory.selected_slot", error))
                return false;

            const auto& slots = inventory.at("slots");

            // Current Slot
            constexpr std::array<ItemType, 14> expected_types = {
                ItemType::SEED_1,
                ItemType::SEED_2,
                ItemType::SEED_3,
                ItemType::SEED_4,
                ItemType::POTION_1,
                ItemType::POTION_2,
                ItemType::POTION_3,
                ItemType::POTION_4,
                ItemType::POTION_5,
                ItemType::POTION_6,
                ItemType::TORCH_FIRE,
                ItemType::TORCH_ICE,
                ItemType::TORCH_WATER,
                ItemType::TORCH_LIGHTNING
            };

            if (!slots.is_array() ||
                slots.size() != expected_types.size()){
                error = "Invalid inventory slot count";
                return false;
            }

            for (int i = 0; i < expected_types.size(); ++i){
                const auto& entry = slots.at(i);

                const std::string type_name = entry.at("type").get<std::string>();

                if (type_name != itemTypeName(expected_types[i])){
                    error = "Invalid inventory slot type or order";
                    return false;
                }

                InventorySlotSaveData slot;
                slot.type = expected_types[i];

                if (!readJsonInt(entry.at("count"), slot.count, "inventory.slots.count", error))
                    return false;

                loaded.inventory.slots.push_back(slot);
            }

            // Held object
            const std::string held_name = root.at("held_object").at("kind").get<std::string>();

            // Current heldable objects
            constexpr std::array<HeldObjectKind, 6> held_kinds = {
                HeldObjectKind::None,
                HeldObjectKind::Rock,
                HeldObjectKind::Seed,
                HeldObjectKind::Potion,
                HeldObjectKind::Mushroom,
                HeldObjectKind::Branch
            };

            bool found_kind = false;

            for (HeldObjectKind kind : held_kinds){
                if (held_name == heldObjectKindName(kind)) {
                    loaded.held_object.kind = kind;
                    found_kind = true;
                    break;
                }
            }

            loaded.held_object.small = root.at("held_object").value("small", false);

            if (!found_kind){
                error = "Invalid held object kind";
                return false;
            }

            // World Objects Load
            const auto& world = root.at("world_objects");

            if (!world.is_object()){
                error = "Expected object: world_objects";
                return false;
            }

            const auto& rocks = world.at("rocks");
            const auto& seed_bags = world.at("seed_bags");

            if (!rocks.is_array() || !seed_bags.is_array())
            {
                error = "Expected arrays: world_objects.rocks and seed_bags";
                return false;
            }

            // World Rocks Load
            for (const auto& entry : rocks) {
                RockSaveData rock;

                if (!readJsonPosition(entry.at("position"), rock.position, "world_objects.rocks.position", error))
                    return false;
                

                if (!entry.at("small").is_boolean()){
                    error = "Expected boolean: world_objects.rocks.small";
                    return false;
                }

                rock.small = entry.at("small").get<bool>();
                loaded.world_objects.rocks.push_back(rock);
            }

            // World Seed Bags Load
            constexpr std::array<ItemType, 4> seed_types = {
                ItemType::SEED_1,
                ItemType::SEED_2,
                ItemType::SEED_3,
                ItemType::SEED_4
            };

            for (const auto& entry : seed_bags){
                SeedBagSaveData bag;

                // Position Read
                if (!readJsonPosition(entry.at("position"), bag.position, "world_objects.seed_bags.position", error))
                    return false;

                const std::string type_name = entry.at("seed_type").get<std::string>();

                // Type Read
                bool found_type = false;

                for (ItemType type : seed_types){
                    if (type_name == itemTypeName(type)){
                        bag.seed_type = type;
                        found_type = true;
                        break;
                    }
                }

                if (!found_type){
                    error = "Unknown seed type: " + type_name;
                    return false;
                }

                // Amount Read
                if (!readJsonInt(entry.at("amount"), bag.amount, "world_objects.seed_bags.amount", error))
                    return false;

                loaded.world_objects.seed_bags.push_back(bag);
            }
            
            // Mushrooms, Trees, Branches Load
            if (!readJsonPositions(world.at("mushrooms"), loaded.world_objects.mushrooms, "world_objects.mushrooms", error))
                return false;

            if (!readJsonPositions(world.at("trees"), loaded.world_objects.trees, "world_objects.trees", error))
                return false;

            if (!readJsonPositions(world.at("branches"), loaded.world_objects.branches, "world_objects.branches", error))
                return false;

            // Grass Tiles Load
            const auto& grass_tiles = root.at("grass_tiles");

            if (!grass_tiles.is_array()){
                error = "Expected array: grass_tiles";
                return false;
            }

            constexpr std::array<Element, 6> elements = {
                Element::NEUTRAL,
                Element::FIRE,
                Element::ICE,
                Element::WATER,
                Element::LIGHTNING,
                Element::REPELLANT
            };

            for (const auto& entry : grass_tiles){
                GrassTileSaveData tile;

                // Row & Column Int Check
                if (!readJsonInt(entry.at("row"), tile.row, "grass_tiles.row", error)) return false;
                if (!readJsonInt(entry.at("col"), tile.col, "grass_tiles.col", error)) return false;

                // Element Check
                const std::string element_name = entry.at("element").get<std::string>();

                bool found_element = false;

                for (Element element : elements){
                    if (element_name == elementName(element)) {
                        tile.element = element;
                        found_element = true;
                        break;
                    }
                }

                if (!found_element){
                    error = "Unknown grass tile element: " + element_name;
                    return false;
                }

                if (!readJsonFloat(entry.at("charge"), tile.charge, "grass_tiles.charge", error)) return false;

                loaded.grass_tiles.push_back(tile);
            }

            // Day and Night Load
            const auto& day_night = root.at("day_night");

            if (!readJsonInt(day_night.at("days_passed"), loaded.day_night.days_passed, "day_night.days_passed", error))
                return false;
            
            if (!day_night.at("is_night").is_boolean()){
                error = "Expected boolean: day_night.is_night";
                return false;
            }
            loaded.day_night.is_night = day_night.at("is_night").get<bool>();

            if (!readJsonFloat(day_night.at("timer_ms"), loaded.day_night.timer_ms, "day_night.timer_ms", error))
                return false;

            // Loaded data Validity Check
            if (!validateSaveData(loaded, error))
                return false;

            out_data = std::move(loaded);
            return true;
        }
        catch (const std::exception& exception)
        {
            error = exception.what();
            return false;
        }
    }
}
