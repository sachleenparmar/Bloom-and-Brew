#include "save_system.hpp"
#include "potion_system.hpp"
#include "particle_system.hpp"
#include "world_init.hpp"
#include <iostream>
#include <fstream>
#include <utility>
#include <unordered_set>
#include <cmath>
#include <limits>
#include <algorithm>
#include <random>
#include <sstream>
#include <iomanip>
#include <set>

namespace SaveSystem
{
    std::string generateRunId()
    {
        std::random_device random;
        std::uniform_int_distribution<unsigned int> byte(0, 255);

        std::ostringstream result;
        result << std::hex << std::setfill('0');

        for (int i = 0; i < 16; ++i)
            result << std::setw(2) << byte(random);

        return result.str();
    }

    void printScoreData(const ScoreSaveData &data)
    {
        std::cout << "[Score] id=" << data.id;

        if (data.evaluation)
        {
            const auto &evaluation = *data.evaluation;

            std::cout
                << " run=" << data.run_id
                << " scheduled_day=" << evaluation.scheduled_day
                << " points=" << evaluation.total_score
                << " grade=" << evaluation.grade;
        }
        else if (data.legacy_total_score)
        {
            std::cout << " legacy_points=" << *data.legacy_total_score;
        }

        std::cout << '\n';
    }

    bool validateScoreData(const ScoreSaveData &data, std::string &error)
    {
        error.clear();
        if (data.version != CURRENT_SCORE_VERSION)
        {
            error = "Unsupported score version";
            return false;
        }
        if (data.id <= 0)
        {
            error = "Score ID must be a positive integer";
            return false;
        }

        if (data.evaluation.has_value() == data.legacy_total_score.has_value())
        {
            error = "Score record must contain exactly one score format";
            return false;
        }

        if (data.evaluation)
        {
            if (data.run_id.empty())
            {
                error = "Crow score record requires run_id";
                return false;
            }

            if (!validateEvaluation(*data.evaluation, error))
                return false;
        }
        else if (!data.run_id.empty())
        {
            error = "Legacy score record must not contain run_id";
            return false;
        }

        return true;
    }

    bool readScoreHistory(std::vector<ScoreSaveData> &out_data, const std::filesystem::path &path, std::string &error)
    {
        std::vector<ScoreSaveData> loaded;

        // Path Check
        if (!std::filesystem::exists(path))
        {
            out_data = std::move(loaded);
            return true;
        }

        // Open File
        std::ifstream file(path, std::ios::binary);
        file.exceptions(std::ios::badbit);
        if (!file.is_open())
        {
            error = "Could not open score history";
            return false;
        }

        // Score Json Validity Check
        const nlohmann::json json = nlohmann::json::parse(file);
        if (!json.is_object() || !json.contains("version") ||
            !json.contains("scores") || !json.at("scores").is_array())
        {
            error = "Malformed score history";
            return false;
        }

        // Version Check
        int version;
        if (!readJsonInt(json.at("version"), version, "scores.version", error))
            return false;
        if (version != 1 && version != CURRENT_SCORE_VERSION)
        {
            error = "Unsupported score version";
            return false;
        }

        std::unordered_set<int> ids;
        std::set<std::pair<std::string, int>> evaluation_keys;
        for (const auto &json_score : json.at("scores"))
        {
            // Score Validity Check
            if (!json_score.is_object())
            {
                error = "Expected object: score record";
                return false;
            }

            ScoreSaveData score;
            score.version = CURRENT_SCORE_VERSION;

            // Read Data
            if (!readJsonInt(json_score.at("id"), score.id, "score.id", error))
                return false;

            if (version == 1)
            {
                int legacy_score = 0;

                if (!readJsonInt(json_score.at("total_score"), legacy_score, "score.total_score", error))
                    return false;

                score.legacy_total_score = legacy_score;
            }
            else
            {
                const auto &run_id = json_score.at("run_id");

                if (!run_id.is_string())
                {
                    error = "Expected string: score.run_id";
                    return false;
                }

                score.run_id = run_id.get<std::string>();

                const auto &evaluation = json_score.at("evaluation");
                if (!evaluation.is_null())
                {
                    CrowEvaluationResult parsed;

                    if (!readEvaluationJson(evaluation, parsed, error))
                        return false;

                    score.evaluation = std::move(parsed);
                }

                if (!readJsonOptionalInt(
                        json_score.at("legacy_total_score"), score.legacy_total_score,
                        "score.legacy_total_score", error))
                    return false;
            }

            if (!validateScoreData(score, error))
                return false;

            // Duplicate ID Check
            if (!ids.insert(score.id).second)
            {
                error = "Duplicate score ID";
                return false;
            }

            // Duplicate evaluation period check
            if (score.evaluation)
            {
                const auto key = std::make_pair(score.run_id, score.evaluation->scheduled_day);

                if (!evaluation_keys.insert(key).second)
                {
                    error = "Duplicate Crow evaluation for the same game and period";
                    return false;
                }
            }

            loaded.push_back(score);
        }
        out_data = std::move(loaded);
        return true;
    }

    bool saveScore(ScoreSaveData &data, const std::string &path_string, std::string &error)
    {
        error.clear();
        const std::filesystem::path path(path_string);

        // Use temp path while saving
        std::filesystem::path temp_path = path;
        temp_path += ".tmp";
        bool owns_temp = false;

        try
        {
            std::vector<ScoreSaveData> scores;
            if (!readScoreHistory(scores, path, error))
                return false;

            ScoreSaveData saved = data;

            // Validate the request before checking for an existing evaluation
            // ID 0 means "allocate an ID", so use a temporary ID for validation only
            ScoreSaveData validation_data = saved;

            if (validation_data.id == 0)
                validation_data.id = 1;

            if (!validateScoreData(validation_data, error))
                return false;

            if (saved.evaluation)
            {
                for (const ScoreSaveData &existing : scores)
                {
                    if (!existing.evaluation)
                        continue;

                    const bool same_period =
                        existing.run_id == saved.run_id &&
                        existing.evaluation->scheduled_day == saved.evaluation->scheduled_day;

                    if (!same_period)
                        continue;

                    if (saved.id != 0 && saved.id != existing.id)
                    {
                        error = "Score ID does not match the existing Crow evaluation";
                        return false;
                    }

                    if (makeEvaluationJson(*existing.evaluation) != makeEvaluationJson(*saved.evaluation))
                    {
                        error = "Conflicting Crow evaluation for the same game and period";
                        return false;
                    }

                    // Already persisted: return the existing record without writing.
                    data = existing;
                    return true;
                }
            }

            int maximum_id = 0;
            for (const ScoreSaveData &score : scores)
            {
                maximum_id = std::max(maximum_id, score.id);
                if (saved.id == score.id)
                {
                    error = "Score ID already exists";
                    return false;
                }
            }

            if (saved.id == 0)
            {
                if (maximum_id == std::numeric_limits<int>::max())
                {
                    error = "Score ID limit reached";
                    return false;
                }
                saved.id = maximum_id + 1;
            }

            if (!validateScoreData(saved, error))
                return false;
            scores.push_back(saved);

            // Convert the complete history into json format
            nlohmann::json records = nlohmann::json::array();

            // for (const ScoreSaveData& score : scores){
            //     records.push_back({{"id", score.id}, {"total_score", score.total_score}});
            // }
            for (const ScoreSaveData &score : scores)
            {
                records.push_back({{"id", score.id},
                                   {"run_id", score.run_id},
                                   {"evaluation",
                                    score.evaluation
                                        ? makeEvaluationJson(*score.evaluation)
                                        : nlohmann::json(nullptr)},
                                   {"legacy_total_score",
                                    score.legacy_total_score
                                        ? nlohmann::json(*score.legacy_total_score)
                                        : nlohmann::json(nullptr)}});
            }

            const std::string contents = nlohmann::json{{"version", CURRENT_SCORE_VERSION}, {"scores", records}}.dump(4);

            if (!path.parent_path().empty())
                std::filesystem::create_directories(path.parent_path());

            if (std::filesystem::exists(temp_path))
            {
                error = "Score history temporary file already exists";
                return false;
            }

            // Write into file
            std::ofstream file;
            file.exceptions(std::ios::failbit | std::ios::badbit);
            owns_temp = true;
            file.open(temp_path, std::ios::binary | std::ios::trunc);
            file << contents << '\n';
            file.close();

            // Publish only after the complete history has been written
            std::filesystem::rename(temp_path, path);
            owns_temp = false;
            data = saved;

            return true;
        }
        catch (const std::exception &exception)
        {
            error = exception.what();
            if (owns_temp)
            {
                std::error_code ignored;
                std::filesystem::remove(temp_path, ignored);
            }
            return false;
        }
    }

    bool loadScore(std::vector<ScoreSaveData> &out_data, const std::string &path, std::string &error)
    {
        error.clear();
        try
        {
            return readScoreHistory(out_data, path, error);
        }
        catch (const std::exception &exception)
        {
            error = exception.what();
            return false;
        }
    }

    nlohmann::json makeEvaluationJson(const CrowEvaluationResult &data)
    {
        return {
            {"grading_version", data.grading_version},
            {"scheduled_day", data.scheduled_day},
            {"flower_count", data.flower_count},
            {"element_variety_count", data.element_variety_count},
            {"decoration_count", data.decoration_count},
            {"decoration_variety_count", data.decoration_variety_count},
            {"flower_rating", data.flower_rating},
            {"element_variety_rating", data.element_variety_rating},
            {"decoration_rating", data.decoration_rating},
            {"decoration_variety_rating", data.decoration_variety_rating},
            {"total_score", data.total_score},
            {"grade", data.grade}};
    }

    bool readEvaluationJson(const nlohmann::json &value, CrowEvaluationResult &out, std::string &error)
    {
        error.clear();

        if (!value.is_object())
        {
            error = "Expected object: evaluation";
            return false;
        }

        try
        {
            CrowEvaluationResult loaded;

            // Grading rule and scheduled period
            if (!readJsonInt(value.at("grading_version"), loaded.grading_version, "evaluation.grading_version", error))
                return false;

            if (!readJsonInt(value.at("scheduled_day"), loaded.scheduled_day, "evaluation.scheduled_day", error))
                return false;

            // Captured metrics
            if (!readJsonInt(value.at("flower_count"), loaded.flower_count, "evaluation.flower_count", error))
                return false;

            if (!readJsonInt(value.at("element_variety_count"), loaded.element_variety_count, "evaluation.element_variety_count", error))
                return false;

            if (!readJsonInt(value.at("decoration_count"), loaded.decoration_count, "evaluation.decoration_count", error))
                return false;

            if (!readJsonInt(value.at("decoration_variety_count"), loaded.decoration_variety_count, "evaluation.decoration_variety_count", error))
                return false;

            // Issued ratings
            if (!readJsonInt(value.at("flower_rating"), loaded.flower_rating, "evaluation.flower_rating", error))
                return false;

            if (!readJsonInt(value.at("element_variety_rating"), loaded.element_variety_rating, "evaluation.element_variety_rating", error))
                return false;

            if (!readJsonInt(value.at("decoration_rating"), loaded.decoration_rating, "evaluation.decoration_rating", error))
                return false;

            if (!readJsonInt(value.at("decoration_variety_rating"), loaded.decoration_variety_rating, "evaluation.decoration_variety_rating", error))
                return false;

            // Issued total and grade
            if (!readJsonFloat(value.at("total_score"), loaded.total_score, "evaluation.total_score", error))
                return false;

            const auto &grade = value.at("grade");

            if (!grade.is_string())
            {
                error = "Expected string: evaluation.grade";
                return false;
            }

            loaded.grade = grade.get<std::string>();

            if (!validateEvaluation(loaded, error))
                return false;

            out = std::move(loaded);
            return true;
        }
        catch (const std::exception &exception)
        {
            error = std::string("Invalid evaluation JSON: ") + exception.what();
            return false;
        }
    }

    bool validateEvaluation(const CrowEvaluationResult &data, std::string &error)
    {
        error.clear();

        if (data.grading_version <= 0)
        {
            error = "Invalid evaluation.grading_version";
            return false;
        }

        // Internal scheduled days: 6, 13, 20, ...
        if (data.scheduled_day < 6 || data.scheduled_day % 7 != 6)
        {
            error = "Invalid evaluation.scheduled_day";
            return false;
        }

        // Captured metrics
        if (data.flower_count < 0)
        {
            error = "Invalid evaluation.flower_count";
            return false;
        }

        if (data.element_variety_count < 0 || data.element_variety_count > 4 ||
            data.element_variety_count > data.flower_count)
        {
            error = "Invalid evaluation.element_variety_count";
            return false;
        }

        if (data.decoration_count < 0)
        {
            error = "Invalid evaluation.decoration_count";
            return false;
        }

        if (data.decoration_variety_count < 0 ||
            data.decoration_variety_count > data.decoration_count)
        {
            error = "Invalid evaluation.decoration_variety_count";
            return false;
        }

        // Ratings
        const int ratings[] = {
            data.flower_rating,
            data.element_variety_rating,
            data.decoration_rating,
            data.decoration_variety_rating};

        for (int rating : ratings)
        {
            if (rating < 0 || rating > 10)
            {
                error = "Evaluation ratings must be between 0 and 10";
                return false;
            }
        }

        if (!std::isfinite(data.total_score) || data.total_score < 0.f || data.total_score > 100.f)
        {
            error = "Invalid evaluation.total_score";
            return false;
        }

        const int rating_sum =
            data.flower_rating +
            data.element_variety_rating +
            data.decoration_rating +
            data.decoration_variety_rating;

        const float expected_score =
            static_cast<float>(rating_sum) * 2.5f;

        if (data.total_score != expected_score)
        {
            error = "Evaluation total_score does not match ratings";
            return false;
        }

        if (data.grade != "S" &&
            data.grade != "A" &&
            data.grade != "B" &&
            data.grade != "C" &&
            data.grade != "D" &&
            data.grade != "E" &&
            data.grade != "F")
        {
            error = "Invalid evaluation.grade";
            return false;
        }

        return true;
    }

    const char *itemTypeName(ItemType type)
    {
        switch (type)
        {
        case ItemType::SEED_1:
            return "SEED_1";
        case ItemType::SEED_2:
            return "SEED_2";
        case ItemType::SEED_3:
            return "SEED_3";
        case ItemType::SEED_4:
            return "SEED_4";

        case ItemType::POTION_1:
            return "POTION_1";
        case ItemType::POTION_2:
            return "POTION_2";
        case ItemType::POTION_3:
            return "POTION_3";
        case ItemType::POTION_4:
            return "POTION_4";
        case ItemType::POTION_5:
            return "POTION_5";
        case ItemType::POTION_6:
            return "POTION_6";

        case ItemType::TORCH_FIRE:
            return "TORCH_FIRE";
        case ItemType::TORCH_ICE:
            return "TORCH_ICE";
        case ItemType::TORCH_WATER:
            return "TORCH_WATER";
        case ItemType::TORCH_LIGHTNING:
            return "TORCH_LIGHTNING";
        case ItemType::FENCE:
            return "FENCE";
        case ItemType::WOOD_PATH:
            return "WOOD_PATH";
        case ItemType::BED:
            return "BED";
        case ItemType::STONE_POT:
            return "STONE_POT";
        case ItemType::CHRISTMAS_TREE:
            return "CHRISTMAS_TREE";
        case ItemType::WOOD_BENCH:
            return "WOOD_BENCH";
        case ItemType::PICNIC_BASKET:
            return "PICNIC_BASKET";
        case ItemType::PICNIC_BLANKET:
            return "PICNIC_BLANKET";
        case ItemType::STONE_BENCH:
            return "STONE_BENCH";
        case ItemType::PRAYER_STATUE:
            return "PRAYER_STATUE";
        case ItemType::POND:
            return "POND";
        case ItemType::BIRDHOUSE:
            return "BIRDHOUSE";
        case ItemType::FLOATING_CRYSTAL:
            return "FLOATING_CRYSTAL";
        case ItemType::FROG_STATUE:
            return "FROG_STATUE";
        case ItemType::ORB_MAN_STATUE:
            return "ORB_MAN_STATUE";
        case ItemType::FENCE_GATE:
            return "FENCE_GATE";
        case ItemType::BANNER_CROW:
            return "BANNER_CROW";
        case ItemType::BANNER_CRYSTAL:
            return "BANNER_CRYSTAL";
        case ItemType::BANNER_HEART:
            return "BANNER_HEART";
        case ItemType::BANNER_MUSHROOM:
            return "BANNER_MUSHROOM";
        case ItemType::BANNER_SPACE:
            return "BANNER_SPACE";
        case ItemType::BANNER_SQUID:
            return "BANNER_SQUID";
        case ItemType::CRYSTAL_BALL:
            return "CRYSTAL_BALL";
        case ItemType::CRYSTAL_SHELF:
            return "CRYSTAL_SHELF";
        case ItemType::RUNE_STONE:
            return "RUNE_STONE";
        case ItemType::THRONE:
            return "THRONE";
        case ItemType::WELL:
            return "WELL";
        case ItemType::SILVER_FIRE_TROPHY:
            return "SILVER_FIRE_TROPHY";
        case ItemType::SILVER_ICE_TROPHY:
            return "SILVER_ICE_TROPHY";
        case ItemType::SILVER_LIGHTNING_TROPHY:
            return "SILVER_LIGHTNING_TROPHY";
        case ItemType::SILVER_WATER_TROPHY:
            return "SILVER_WATER_TROPHY";
        case ItemType::GOLD_FIRE_TROPHY:
            return "GOLD_FIRE_TROPHY";
        case ItemType::GOLD_ICE_TROPHY:
            return "GOLD_ICE_TROPHY";
        case ItemType::GOLD_LIGHTNING_TROPHY:
            return "GOLD_LIGHTNING_TROPHY";
        case ItemType::GOLD_WATER_TROPHY:
            return "GOLD_WATER_TROPHY";
        case ItemType::FINAL_TROPHY:
            return "FINAL_TROPHY";
        }

        return "UNKNOWN_TYPE";
    }

    const char *elementName(Element element)
    {
        switch (element)
        {
        case Element::NEUTRAL:
            return "NEUTRAL";
        case Element::FIRE:
            return "FIRE";
        case Element::ICE:
            return "ICE";
        case Element::WATER:
            return "WATER";
        case Element::LIGHTNING:
            return "LIGHTNING";
        }

        return "UNKNOWN_ELEMENT";
    }

    const char *eaterStateName(EaterState state)
    {
        switch (state)
        {
        case EaterState::SPAWNING:
            return "SPAWNING";
        case EaterState::EVALUATING:
            return "EVALUATING";
        case EaterState::MOVING:
            return "MOVING";
        case EaterState::EATING:
            return "EATING";
        case EaterState::LEAVING:
            return "LEAVING";
        case EaterState::FLEEING:
            return "FLEEING";
        case EaterState::RETREATING:
            return "RETREATING";
        }

        return "UNKNOWN_EATER_STATE";
    }

    const char *creatorStateName(CreatorState state)
    {
        switch (state)
        {
        case CreatorState::SPAWNING:
            return "SPAWNING";
        case CreatorState::IDLE:
            return "IDLE";
        case CreatorState::WANDERING:
            return "WANDERING";
        case CreatorState::DIGGING:
            return "DIGGING";
        case CreatorState::SLEEPING:
            return "SLEEPING";
        }

        return "UNKNOWN_CREATOR_STATE";
    }

    const char *flowerTextureName(TEXTURE_ASSET_ID texture)
    {
        switch (texture)
        {
        case TEXTURE_ASSET_ID::FLOWER_BLUE:
            return "FLOWER_BLUE";
        case TEXTURE_ASSET_ID::FLOWER_RED:
            return "FLOWER_RED";
        case TEXTURE_ASSET_ID::FLOWER_YELLOW:
            return "FLOWER_YELLOW";
        case TEXTURE_ASSET_ID::FLOWER_WHITE:
            return "FLOWER_WHITE";
        }

        return "UNKNOWN_FLOWER_TEXTURE";
    }

    const char *growthStageName(GrowthStage stage)
    {
        switch (stage)
        {
        case GrowthStage::SPROUT:
            return "SPROUT";
        case GrowthStage::BUD:
            return "BUD";
        case GrowthStage::MATURE:
            return "MATURE";
        }

        return "UNKNOWN_GROWTH_STAGE";
    }

    const char *materialTypeName(MaterialType type)
    {
        switch (type)
        {
        case MaterialType::STONE:
            return "STONE";
        case MaterialType::MUSHROOM:
            return "MUSHROOM";
        case MaterialType::WOOD:
            return "WOOD";
        case MaterialType::STAR_FRAGMENT:
            return "STAR_FRAGMENT";
        case MaterialType::CRYSTAL:
            return "CRYSTAL";
        case MaterialType::CORAL:
            return "CORAL";
        case MaterialType::FAIRY_DUST:
            return "FAIRY_DUST";
        case MaterialType::NONE:
            return "NONE";
        }

        return "UNKNOWN_MATERIAL_TYPE";
    }

    void printSaveData(const GameSaveData &data)
    {
        std::cout << "======== CURRENT DATA ========" << '\n';

        std::cout << "Run ID: " << data.run_id << '\n';

        // Player
        std::cout
            << "Player Position : "
            << data.player.position.x << ", "
            << data.player.position.y << '\n';

        // Inventory
        for (const auto &slot : data.inventory.slots)
        {
            std::cout
                << "Item: " << itemTypeName(slot.type)
                << ", count: " << slot.count << '\n';
        }

        // Held Object = Selected inventory slot
        const int selected = data.inventory.selected_slot;
        std::cout << "Selected slot: " << selected;
        if (selected >= 0 && static_cast<std::size_t>(selected) < data.inventory.slots.size())
        {
            const auto &slot = data.inventory.slots[selected];
            std::cout << ", item: " << itemTypeName(slot.type) << ", count: " << slot.count;
        }
        std::cout << '\n';

        std::cout << "======== World Objects ========\n";

        // Rock
        for (const auto &rock : data.world_objects.rocks)
        {
            std::cout << "Rock: (" << rock.position.x << ", " << rock.position.y
                      << "), small=" << rock.small << '\n';
        }

        // Seed Bags
        for (const auto &bag : data.world_objects.seed_bags)
        {
            std::cout << "Seed bag: " << itemTypeName(bag.seed_type)
                      << " x" << bag.amount
                      << " at (" << bag.position.x << ", " << bag.position.y << ')'
                      << ", pickup_delay_ms=" << bag.pickup_delay_ms
                      << ", collecting=" << bag.collecting << '\n';
        }

        // Mushrooms
        for (const auto &position : data.world_objects.mushrooms)
        {
            std::cout << "Mushroom: (" << position.x << ", " << position.y << ")\n";
        }

        // Trees
        for (const auto &position : data.world_objects.trees)
        {
            std::cout << "Tree: (" << position.x << ", " << position.y << ")\n";
        }

        // Branches
        for (const auto &position : data.world_objects.branches)
        {
            std::cout << "Branch: (" << position.x << ", " << position.y << ")\n";
        }

        // Biome objects
        for (const auto &position : data.world_objects.biome_objects)
        {
            std::cout << "Biome object: (" << position.x << ", " << position.y << ")\n";
        }

        // Garden tile elements
        std::cout << "======== Grass Tiles ========\n";
        std::cout << "Saved tiles: " << data.grass_tiles.size() << '\n';

        for (const GrassTileSaveData &tile : data.grass_tiles)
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

        for (const PlantEaterSaveData &eater : data.ai.plant_eaters)
        {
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
                << ", target_tile=(" << eater.target_tile.x << ", " << eater.target_tile.y << ")"
                << ", last_known_player_tile=(" << eater.last_known_player_tile.x << ", " << eater.last_known_player_tile.y << ")"
                << '\n';

            std::cout
                << "  path index=" << eater.path.index
                << ", tiles=" << eater.path.tiles.size() << ':';

            for (const glm::ivec2 &tile : eater.path.tiles)
            {
                std::cout << " (" << tile.x << ", " << tile.y << ")";
            }
            std::cout << '\n';
        }

        // Obstacle creators
        std::cout << "======== Obstacle Creators ========\n";
        std::cout << "Count: " << data.ai.obstacle_creators.size() << '\n';

        for (const ObstacleCreatorSaveData &creator : data.ai.obstacle_creators)
        {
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

            for (const glm::ivec2 &tile : creator.path.tiles)
            {
                std::cout << " (" << tile.x << ", " << tile.y << ")";
            }
            std::cout << '\n';
        }

        // Shared AI memory
        std::cout << "======== AI Memory ========\n";
        std::cout << "Type preferences: " << data.ai.type_preferences.size() << " entries (non-zero values below)\n";

        for (std::size_t i = 0; i < data.ai.type_preferences.size(); ++i)
        {
            if (data.ai.type_preferences[i] != 0.f)
            {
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

        // Flowers
        std::cout << "======== Flowers ========\n";
        std::cout << "Count: " << data.flowers.size() << '\n';

        for (const FlowerSaveData &flower : data.flowers)
        {
            std::cout
                << "Flower: id=" << flower.id
                << ", position=(" << flower.position.x << ", " << flower.position.y << ')'
                << ", type=" << flowerTextureName(flower.mature_texture)
                << ", stage=" << growthStageName(flower.stage)
                << '\n';

            std::cout
                << "  growth_timer_ms=" << flower.growth_timer_ms
                << ", seed_spawn_timer_ms=" << flower.seed_spawn_timer_ms
                << ", growth_paused=" << flower.growth_paused
                << ", next_seed_slot=" << flower.next_seed_slot
                << '\n';
        }

        // Harvested seeds
        std::cout << "======== Harvested Seeds ========\n";
        std::cout << "Count: " << data.harvested_seeds.size() << '\n';

        for (const HarvestedSeedSaveData &seed : data.harvested_seeds)
        {
            std::cout
                << "Harvested seed: type=" << itemTypeName(seed.seed_type)
                << ", amount=" << seed.amount
                << ", position=(" << seed.position.x << ", " << seed.position.y << ')'
                << '\n';

            std::cout
                << "  pickup_delay_ms=" << seed.pickup_delay_ms
                << ", collecting=" << seed.collecting
                << ", source_flower_id=" << seed.source_flower_id
                << '\n';

            if (seed.landing_position)
                std::cout << "  landing_position=(" << seed.landing_position->x
                          << ", " << seed.landing_position->y << ")\n";
            else
                std::cout << "  landing_position=none\n";
        }

        // Placed torches
        std::cout << "======== Placed Torches ========\n";
        std::cout << "Count: " << data.torches.size() << '\n';

        for (const TorchSaveData &torch : data.torches)
        {
            std::cout
                << "Torch: position=(" << torch.position.x << ", " << torch.position.y << ')'
                << ", element=" << elementName(torch.element)
                << '\n';
        }

        // Owned materials
        std::cout << "======== Material Counts ========\n";

        std::cout
            << "STONE=" << data.material_counts[static_cast<std::size_t>(MaterialType::STONE)]
            << ", MUSHROOM=" << data.material_counts[static_cast<std::size_t>(MaterialType::MUSHROOM)]
            << ", WOOD=" << data.material_counts[static_cast<std::size_t>(MaterialType::WOOD)]
            << '\n';

        // Dropped materials
        std::cout << "======== Dropped Materials ========\n";
        std::cout << "Count: " << data.materials.size() << '\n';

        for (const MaterialSaveData &material : data.materials)
        {
            std::cout
                << "Material: type=" << materialTypeName(material.type)
                << ", amount=" << material.amount
                << ", position=(" << material.position.x << ", " << material.position.y << ')'
                << ", pickup_delay_ms=" << material.pickup_delay_ms
                << ", collecting=" << material.collecting
                << '\n';
        }

        // Crow
        const CrowSaveData &crow = data.crow;

        const auto optional_day_text = [](const std::optional<int> &day)
        {
            return day.has_value() ? std::to_string(*day) : std::string("none");
        };

        std::cout << "======== Crow ========\n";
        std::cout << "Dates use internal days_passed (DAY 7 = 6)\n";
        std::cout
            << "Next weekly day: " << crow.next_weekly_crow_day << '\n'
            << "Pending weekly day: " << optional_day_text(crow.pending_weekly_crow_day) << '\n'
            << "Retry day: " << crow.weekly_crow_retry_day << '\n'
            << "Last completed weekly day: " << optional_day_text(crow.last_completed_weekly_crow_day) << '\n'
            << "Intro completed: " << (crow.crow_intro_completed ? "true" : "false") << '\n';

        if (crow.issued_result)
        {
            std::cout << "Issued evaluation:\n"
                      << makeEvaluationJson(*crow.issued_result).dump(2) << '\n';
        }
        else
        {
            std::cout << "Issued evaluation: none\n";
        }

        std::cout << "======== Tutorial Progress ========\n";
        std::cout
            << "Rain tutorial: " << (data.tutorial_progress.rain_tutorial ? "true" : "false") << '\n'
            << "Wind tutorial: " << (data.tutorial_progress.wind_tutorial ? "true" : "false") << '\n'
            << "snow tutorial: " << (data.tutorial_progress.snow_tutorial ? "true" : "false") << '\n'
            << "heatwave tutorial: " << (data.tutorial_progress.heatwave_tutorial ? "true" : "false") << '\n'
            << "lightning tutorial: " << (data.tutorial_progress.lightning_tutorial ? "true" : "false") << '\n'
            << "Eater tutorial: " << (data.tutorial_progress.eater_tutorial ? "true" : "false") << '\n'
            << "Drainer tutorial: " << (data.tutorial_progress.drainer_tutorial ? "true" : "false") << '\n'
            << "Creator tutorial: " << (data.tutorial_progress.creator_tutorial ? "true" : "false") << '\n';

        std::cout << "======== In-flight Potion ========\n";
        if (data.potion_flight)
        {
            const auto &potion = *data.potion_flight;
            std::cout << "Target tile: (" << potion.target_tile.x << ", " << potion.target_tile.y << ")\n"
                      << "Start: (" << potion.start_pos.x << ", " << potion.start_pos.y << ")\n"
                      << "Velocity: (" << potion.velocity.x << ", " << potion.velocity.y << ")\n"
                      << "Elapsed seconds: " << potion.elapsed_seconds << '\n'
                      << "Wind offset: (" << potion.wind_offset.x << ", " << potion.wind_offset.y << ")\n"
                      << "Element: " << elementName(potion.target_element) << '\n'
                      << "Destroys obstacles: " << potion.destroys_obstacles << '\n'
                      << "Destroys flowers: " << potion.destroys_flowers << '\n'
                      << "Splatters: " << potion.splatters << '\n';
        }
        else
        {
            std::cout << "None\n";
        }

        // const int seconds = static_cast<int>(std::ceil(static_cast<double>(data.time_left_ms) / 1000.0));

        // const std::string timer_text =
        //     std::to_string(seconds / 60) + ":" +
        //     (seconds % 60 < 10 ? "0" : "") +
        //     std::to_string(seconds % 60);

        // std::cout << "Remaining session time: " << timer_text << '\n';
    }

    nlohmann::json makePathJson(const PathSaveData &path)
    {
        nlohmann::json tiles = nlohmann::json::array();

        for (const glm::ivec2 &tile : path.tiles)
        {
            tiles.push_back({{"x", tile.x}, {"y", tile.y}});
        }

        return {
            {"tiles", tiles},
            {"index", path.index}};
    }

    nlohmann::json makeSaveJson(const GameSaveData &data)
    {
        nlohmann::json result;

        // Version Save
        result["version"] = data.version;

        // Game Identity Save
        result["run_id"] = data.run_id;

        // Game Timer Save
        // result["time_left_ms"] = data.time_left_ms;

        // Player Save
        result["player"] = {
            {"position", {{"x", data.player.position.x}, {"y", data.player.position.y}}},
            {"facing", data.player.facing}};

        // Inventory Save
        nlohmann::json slots = nlohmann::json::array();
        for (const auto &slot : data.inventory.slots)
        {
            slots.push_back({{"type", itemTypeName(slot.type)},
                             {"count", slot.count}});
        }

        result["inventory"] = {
            {"selected_slot", data.inventory.selected_slot},
            {"slots", slots},
            {"loadout", data.inventory.loadout}};

        // World Objects Save
        result["world_objects"] = {
            {"rocks", nlohmann::json::array()},
            {"seed_bags", nlohmann::json::array()},
            {"mushrooms", nlohmann::json::array()},
            {"trees", nlohmann::json::array()},
            {"branches", nlohmann::json::array()},
            {"biome_objects", nlohmann::json::array()},
            {"fences", nlohmann::json::array()},
            {"fence_gates", nlohmann::json::array()},
            {"wood_paths", nlohmann::json::array()},
            {"beds", nlohmann::json::array()},
            {"stone_pots", nlohmann::json::array()},
            {"christmas_trees", nlohmann::json::array()},
            {"wood_benches", nlohmann::json::array()},
            {"picnic_baskets", nlohmann::json::array()},
            {"picnic_blankets", nlohmann::json::array()},
            {"stone_benches", nlohmann::json::array()},
            {"prayer_statues", nlohmann::json::array()},
            {"ponds", nlohmann::json::array()},
            {"birdhouses", nlohmann::json::array()},
            {"floating_crystals", nlohmann::json::array()},
            {"frog_statues", nlohmann::json::array()},
            {"orb_man_statues", nlohmann::json::array()},
            {"banner_crows", nlohmann::json::array()},
            {"banner_crystals", nlohmann::json::array()},
            {"banner_hearts", nlohmann::json::array()},
            {"banner_mushrooms", nlohmann::json::array()},
            {"banner_spaces", nlohmann::json::array()},
            {"banner_squids", nlohmann::json::array()},
            {"crystal_balls", nlohmann::json::array()},
            {"crystal_shelves", nlohmann::json::array()},
            {"rune_stones", nlohmann::json::array()},
            {"thrones", nlohmann::json::array()},
            {"wells", nlohmann::json::array()},
            {"silver_fire_trophies", nlohmann::json::array()},
            {"silver_ice_trophies", nlohmann::json::array()},
            {"silver_lightning_trophies", nlohmann::json::array()},
            {"silver_water_trophies", nlohmann::json::array()},
            {"gold_fire_trophies", nlohmann::json::array()},
            {"gold_ice_trophies", nlohmann::json::array()},
            {"gold_lightning_trophies", nlohmann::json::array()},
            {"gold_water_trophies", nlohmann::json::array()},
            {"final_trophies", nlohmann::json::array()}};

        auto &world = result["world_objects"];

        // Rocks
        for (const auto &rock : data.world_objects.rocks)
        {
            world["rocks"].push_back({{"position", {{"x", rock.position.x}, {"y", rock.position.y}}},
                                      {"small", rock.small}});
        }

        // Seed bags
        for (const auto &bag : data.world_objects.seed_bags)
        {
            world["seed_bags"].push_back({{"position", {{"x", bag.position.x}, {"y", bag.position.y}}},
                                          {"seed_type", itemTypeName(bag.seed_type)},
                                          {"amount", bag.amount},
                                          {"pickup_delay_ms", bag.pickup_delay_ms},
                                          {"collecting", bag.collecting}});
        }

        // Mushrooms
        for (const auto &position : data.world_objects.mushrooms)
        {
            world["mushrooms"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        // Trees
        for (const auto &position : data.world_objects.trees)
        {
            world["trees"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        // Branches
        for (const auto &position : data.world_objects.branches)
        {
            world["branches"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        // Biome objects
        for (const auto &position : data.world_objects.biome_objects)
        {
            world["biome_objects"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        // Paths
        for (const auto &position : data.world_objects.wood_paths)
        {
            world["wood_paths"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        // Fences
        for (const auto &position : data.world_objects.fences)
        {
            world["fences"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        for (const FenceGateSaveData &gate : data.world_objects.fence_gates)
        {
            world["fence_gates"].push_back(
                {{"position", {{"x", gate.position.x}, {"y", gate.position.y}}},
                 {"open", gate.open}});
        }

        // Beds
        for (const auto &position : data.world_objects.beds)
        {
            world["beds"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        // pots
        for (const auto &position : data.world_objects.stone_pots)
        {
            world["stone_pots"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        // christmas trees
        for (const auto& position : data.world_objects.christmas_trees){
            world["christmas_trees"].push_back({
                {"position", {{"x", position.x},{"y", position.y}}}
            });
        }

        // wood benches
        for (const auto& position : data.world_objects.wood_benches){
            world["wood_benches"].push_back({
                {"position", {{"x", position.x},{"y", position.y}}}
            });
        }

        // picnic baskets
        for (const auto& position : data.world_objects.picnic_baskets){
            world["picnic_baskets"].push_back({
                {"position", {{"x", position.x},{"y", position.y}}}
            });
        }

        // picnic blankets
        for (const auto& position : data.world_objects.picnic_blankets){
            world["picnic_blankets"].push_back({
                {"position", {{"x", position.x},{"y", position.y}}}
            });
        }

        // stone benches
        for (const auto &position : data.world_objects.stone_benches)
        {
            world["stone_benches"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        // prayer statues
        for (const auto &position : data.world_objects.prayer_statues)
        {
            world["prayer_statues"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        // ponds
        for (const auto &position : data.world_objects.ponds)
        {
            world["ponds"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        // birdhouses
        for (const auto &position : data.world_objects.birdhouses)
        {
            world["birdhouses"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        // floating crystals
        for (const auto &position : data.world_objects.floating_crystals)
        {
            world["floating_crystals"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        // frog statues
        for (const auto &position : data.world_objects.frog_statues)
        {
            world["frog_statues"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        // orb man statues
        for (const auto &position : data.world_objects.orb_man_statues)
        {
            world["orb_man_statues"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        // banners
        for (const auto &position : data.world_objects.banner_crows)
        {
            world["banner_crows"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        for (const auto &position : data.world_objects.banner_crystals)
        {
            world["banner_crystals"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        for (const auto &position : data.world_objects.banner_hearts)
        {
            world["banner_hearts"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        for (const auto &position : data.world_objects.banner_mushrooms)
        {
            world["banner_mushrooms"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        for (const auto &position : data.world_objects.banner_spaces)
        {
            world["banner_spaces"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        for (const auto &position : data.world_objects.banner_squids)
        {
            world["banner_squids"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        // crystal balls
        for (const auto &position : data.world_objects.crystal_balls)
        {
            world["crystal_balls"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        // crystal shelves
        for (const auto &position : data.world_objects.crystal_shelves)
        {
            world["crystal_shelves"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        // rune stones
        for (const auto &position : data.world_objects.rune_stones)
        {
            world["rune_stones"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        // thrones
        for (const auto &position : data.world_objects.thrones)
        {
            world["thrones"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        // trophies
        for (const auto &position : data.world_objects.silver_fire_trophies)
        {
            world["silver_fire_trophies"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        for (const auto &position : data.world_objects.silver_ice_trophies)
        {
            world["silver_ice_trophies"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        for (const auto &position : data.world_objects.silver_lightning_trophies)
        {
            world["silver_lightning_trophies"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        for (const auto &position : data.world_objects.silver_water_trophies)
        {
            world["silver_water_trophies"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        for (const auto &position : data.world_objects.gold_fire_trophies)
        {
            world["gold_fire_trophies"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        for (const auto &position : data.world_objects.gold_ice_trophies)
        {
            world["gold_ice_trophies"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        for (const auto &position : data.world_objects.gold_lightning_trophies)
        {
            world["gold_lightning_trophies"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        for (const auto &position : data.world_objects.gold_water_trophies)
        {
            world["gold_water_trophies"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        for (const auto &position : data.world_objects.final_trophies)
        {
            world["final_trophies"].push_back({{"position", {{"x", position.x}, {"y", position.y}}}});
        }

        // Garden tile elements
        result["grass_tiles"] = nlohmann::json::array();

        for (const GrassTileSaveData &tile : data.grass_tiles)
        {
            result["grass_tiles"].push_back({{"row", tile.row},
                                             {"col", tile.col},
                                             {"element", elementName(tile.element)},
                                             {"charge", tile.charge}});
        }

        // Day and Night
        result["day_night"] = {
            {"days_passed", data.day_night.days_passed},
            {"is_night", data.day_night.is_night},
            {"timer_ms", data.day_night.timer_ms}};
        result["weather"] = data.weather;

        // AI
        result["ai"] = {
            {"plant_eaters", nlohmann::json::array()},
            {"obstacle_creators", nlohmann::json::array()},
            {"type_preferences", data.ai.type_preferences},
            {"zone_shoo_memory", data.ai.zone_shoo_memory}};

        auto &ai = result["ai"];

        // Plant eaters and drainers
        for (const PlantEaterSaveData &eater : data.ai.plant_eaters)
        {
            ai["plant_eaters"].push_back({{"position", {{"x", eater.position.x}, {"y", eater.position.y}}},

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
                                          {"shooed", eater.shooed}});
        }

        // Obstacle creators
        for (const ObstacleCreatorSaveData &creator : data.ai.obstacle_creators)
        {
            ai["obstacle_creators"].push_back({{"position", {{"x", creator.position.x}, {"y", creator.position.y}}},

                                               {"state", creatorStateName(creator.state)},
                                               {"timer_ms", creator.timer_ms},
                                               {"spawn_offscreen", creator.spawn_offscreen},

                                               {"path", makePathJson(creator.path)},
                                               {"fed", creator.fed}});
        }

        // Flowers
        result["flowers"] = nlohmann::json::array();

        for (const FlowerSaveData &flower : data.flowers)
        {
            result["flowers"].push_back({{"id", flower.id},
                                         {"position", {{"x", flower.position.x}, {"y", flower.position.y}}},
                                         {"mature_texture", flowerTextureName(flower.mature_texture)},
                                         {"stage", growthStageName(flower.stage)},
                                         {"growth_timer_ms", flower.growth_timer_ms},
                                         {"seed_spawn_timer_ms", flower.seed_spawn_timer_ms},
                                         {"growth_paused", flower.growth_paused},
                                         {"next_seed_slot", flower.next_seed_slot}});
        }

        // Harvested seeds
        result["harvested_seeds"] = nlohmann::json::array();

        for (const HarvestedSeedSaveData &seed : data.harvested_seeds)
        {
            result["harvested_seeds"].push_back({{"position", {{"x", seed.position.x}, {"y", seed.position.y}}},
                                                 {"seed_type", itemTypeName(seed.seed_type)},
                                                 {"amount", seed.amount},
                                                 {"pickup_delay_ms", seed.pickup_delay_ms},
                                                 {"collecting", seed.collecting},
                                                 {"landing_position", seed.landing_position
                                                                          ? nlohmann::json{{"x", seed.landing_position->x}, {"y", seed.landing_position->y}}
                                                                          : nlohmann::json(nullptr)},
                                                 {"source_flower_id", seed.source_flower_id}});
        }

        // Placed torches
        result["torches"] = nlohmann::json::array();

        for (const TorchSaveData &torch : data.torches)
        {
            result["torches"].push_back({{"position", {{"x", torch.position.x}, {"y", torch.position.y}}},
                                         {"element", elementName(torch.element)}});
        }

        // Owned materials: [STONE, MUSHROOM, WOOD]
        result["material_counts"] = data.material_counts;

        // Dropped materials
        result["materials"] = nlohmann::json::array();

        for (const MaterialSaveData &material : data.materials)
        {
            result["materials"].push_back({{"position", {{"x", material.position.x}, {"y", material.position.y}}},
                                           {"type", materialTypeName(material.type)},
                                           {"amount", material.amount},
                                           {"pickup_delay_ms", material.pickup_delay_ms},
                                           {"collecting", material.collecting}});
        }

        // Biome creators
        result["biome_creators"] = nlohmann::json::array();

        for (const BiomeCreatorSaveData &creator : data.biome_creators)
        {
            result["biome_creators"].push_back({{"biome", creator.biome},
                                                {"position", {{"x", creator.position.x}, {"y", creator.position.y}}},
                                                {"target", {{"x", creator.target.x}, {"y", creator.target.y}}},
                                                {"timer_ms", creator.timer_ms},
                                                {"moving", creator.moving}});
        }

        // Biomes
        result["biomes"] = {{"seed", data.biomes.seed},
                            {"unlocked", data.biomes.unlocked}};

        // Crow Save
        const CrowSaveData &crow = data.crow;

        result["crow"] = {
            {"next_weekly_crow_day", crow.next_weekly_crow_day},
            {"pending_weekly_crow_day",
             crow.pending_weekly_crow_day.has_value()
                 ? nlohmann::json(*crow.pending_weekly_crow_day)
                 : nlohmann::json(nullptr)},
            {"weekly_crow_retry_day", crow.weekly_crow_retry_day},
            {"last_completed_weekly_crow_day",
             crow.last_completed_weekly_crow_day.has_value()
                 ? nlohmann::json(*crow.last_completed_weekly_crow_day)
                 : nlohmann::json(nullptr)},
            {"crow_intro_completed", crow.crow_intro_completed},
            {"issued_result",
             crow.issued_result
                 ? makeEvaluationJson(*crow.issued_result)
                 : nlohmann::json(nullptr)}};

        // Potion In-Flight
        result["potion_flight"] = nullptr;
        if (data.potion_flight)
        {
            const auto &potion = *data.potion_flight;
            result["potion_flight"] = {
                {"target_tile", {{"x", potion.target_tile.x}, {"y", potion.target_tile.y}}},
                {"start_pos", {{"x", potion.start_pos.x}, {"y", potion.start_pos.y}}},
                {"velocity", {{"x", potion.velocity.x}, {"y", potion.velocity.y}}},
                {"elapsed_seconds", potion.elapsed_seconds},
                {"wind_offset", {{"x", potion.wind_offset.x}, {"y", potion.wind_offset.y}}},
                {"target_element", elementName(potion.target_element)},
                {"destroys_obstacles", potion.destroys_obstacles},
                {"destroys_flowers", potion.destroys_flowers},
                {"splatters", potion.splatters}};
        }

        // Tutorial Progress
        result["tutorial_progress"] = {
            {"rain_tutorial", data.tutorial_progress.rain_tutorial},
            {"wind_tutorial", data.tutorial_progress.wind_tutorial},
            {"snow_tutorial", data.tutorial_progress.snow_tutorial},
            {"heatwave_tutorial", data.tutorial_progress.heatwave_tutorial},
            {"lightning_tutorial", data.tutorial_progress.lightning_tutorial},
             {"eater_tutorial", data.tutorial_progress.eater_tutorial},
            {"drainer_tutorial", data.tutorial_progress.drainer_tutorial},
            {"creator_tutorial", data.tutorial_progress.creator_tutorial},
            {"night_tutorial", data.tutorial_progress.night_tutorial}};
        return result;
    }

    bool validatePosition(const glm::vec2 &position, const char *field, std::string &error)
    {
        if (!std::isfinite(position.x) || !std::isfinite(position.y))
        {
            error = std::string("Invalid position: ") + field;
            return false;
        }

        return true;
    }

    bool validatePositions(const std::vector<glm::vec2> &positions, const char *field, std::string &error)
    {
        for (const auto &position : positions)
        {
            if (!validatePosition(position, field, error))
                return false;
        }

        return true;
    }

    bool validateGrassTiles(const std::vector<GrassTileSaveData> &tiles, std::string &error)
    {
        for (const GrassTileSaveData &tile : tiles)
        {
            // Row & column Range Check
            if (tile.row < 0 || tile.row >= garden_rows ||
                tile.col < 0 || tile.col >= garden_columns)
            {
                error = "Grass tile position out of range";
                return false;
            }

            // Element Validity Check
            if (std::string(elementName(tile.element)) == "UNKNOWN_ELEMENT")
            {
                error = "Invalid grass tile element";
                return false;
            }

            // Charge Float Check
            if (tile.charge < 0 || tile.charge > TILE_CHARGE_MAX || !std::isfinite(tile.charge))
            {
                error = "Grass tile charge is out of range";
                return false;
            }
        }

        return true;
    }

    bool validatePath(const PathSaveData &path, int grid_width, int grid_height, std::string &error)
    {
        if (path.index < 0 || static_cast<std::size_t>(path.index) > path.tiles.size())
        {
            error = "Invalid AI path index";
            return false;
        }

        for (const glm::ivec2 &tile : path.tiles)
        {
            if (tile.x < 0 || tile.x >= grid_width || tile.y < 0 || tile.y >= grid_height)
            {
                error = "AI path tile is out of range";
                return false;
            }
        }

        return true;
    }

    bool validateUnitValue(float value, const char *field, std::string &error)
    {
        if (!std::isfinite(value) || value < 0.f || value > 1.f)
        {
            error = std::string("Invalid AI value: ") + field;
            return false;
        }

        return true;
    }

    bool validateMemory(const std::vector<float> &values, std::size_t expected_size, const char *field, std::string &error)
    {
        // Empty memories are valid before the first AI update
        if (!values.empty() && values.size() != expected_size)
        {
            error = std::string("Invalid AI memory size: ") + field;
            return false;
        }

        for (float value : values)
        {
            if (!validateUnitValue(value, field, error))
                return false;
        }

        return true;
    }

    bool validateAI(const AISaveData &ai, std::string &error)
    {
        // Match AISystem::rebuild_nav().
        const int grid_width = static_cast<int>(std::floor((world_bounds.max.x - world_bounds.min.x) / ground_tile_size));
        const int grid_height = static_cast<int>(std::floor((world_bounds.max.y - world_bounds.min.y) / ground_tile_size));

        if (grid_width <= 0 || grid_height <= 0)
        {
            error = "Invalid AI grid dimensions";
            return false;
        }

        // Plant eaters and drainers
        for (const PlantEaterSaveData &eater : ai.plant_eaters)
        {
            if (!validatePosition(eater.position, "plant_eater.position", error))
                return false;

            if (std::string(eaterStateName(eater.state)) == "UNKNOWN_EATER_STATE")
            {
                error = "Invalid plant eater state";
                return false;
            }

            // Negative residual timers can occur after state transitions.
            if (!std::isfinite(eater.timer_ms))
            {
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

            if (eater.target_flower_id < 0)
            {
                error = "Invalid target flower ID";
                return false;
            }

            const bool no_target_tile = eater.target_tile.x == -1 && eater.target_tile.y == -1;

            const bool valid_target_tile =
                eater.target_tile.x >= 0 && eater.target_tile.x < grid_width &&
                eater.target_tile.y >= 0 && eater.target_tile.y < grid_height;

            if (!no_target_tile && !valid_target_tile)
            {
                error = "Invalid plant eater target tile";
                return false;
            }

            if (!validatePath(eater.path, grid_width, grid_height, error))
                return false;
        }

        // Obstacle creators
        for (const ObstacleCreatorSaveData &creator : ai.obstacle_creators)
        {
            if (!validatePosition(creator.position, "obstacle_creator.position", error))
                return false;

            if (std::string(creatorStateName(creator.state)) == "UNKNOWN_CREATOR_STATE")
            {
                error = "Invalid obstacle creator state";
                return false;
            }

            if (!std::isfinite(creator.timer_ms))
            {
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

    bool validateFlowers(const GameSaveData &data, std::string &error)
    {
        std::unordered_set<int> flower_ids;

        // Flowers
        for (const FlowerSaveData &flower : data.flowers)
        {
            if (flower.id <= 0)
            {
                error = "Flower ID must be positive";
                return false;
            }

            if (!flower_ids.insert(flower.id).second)
            {
                error = "Duplicate flower ID: " + std::to_string(flower.id);
                return false;
            }

            if (!validatePosition(flower.position, "flower.position", error))
                return false;

            if (std::string(flowerTextureName(flower.mature_texture)) == "UNKNOWN_FLOWER_TEXTURE")
            {
                error = "Invalid flower texture";
                return false;
            }

            if (std::string(growthStageName(flower.stage)) == "UNKNOWN_GROWTH_STAGE")
            {
                error = "Invalid flower growth stage";
                return false;
            }

            if (!std::isfinite(flower.growth_timer_ms) || !std::isfinite(flower.seed_spawn_timer_ms))
            {
                error = "Invalid flower timer";
                return false;
            }

            if (flower.next_seed_slot < 0 || flower.next_seed_slot >= MAX_UNCOLLECTED_SEEDS)
            {
                error = "Invalid flower next seed slot";
                return false;
            }
        }

        // Harvested seeds
        for (const HarvestedSeedSaveData &seed : data.harvested_seeds)
        {
            if (!validatePosition(seed.position, "harvested_seed.position", error))
            {
                return false;
            }
            if (seed.landing_position)
            {
                if (!validatePosition(*seed.landing_position, "harvested_seed.landing_position", error))
                    return false;
                if (seed.collecting)
                {
                    error = "Collecting seed cannot have an unfinished landing position";
                    return false;
                }
            }

            switch (seed.seed_type)
            {
            case ItemType::SEED_1:
            case ItemType::SEED_2:
            case ItemType::SEED_3:
            case ItemType::SEED_4:
                break;

            default:
                error = "Invalid harvested seed type";
                return false;
            }

            if (seed.amount <= 0)
            {
                error = "Harvested seed amount must be positive";
                return false;
            }

            if (!std::isfinite(seed.pickup_delay_ms))
            {
                error = "Invalid harvested seed pickup delay";
                return false;
            }

            if (seed.source_flower_id < 0)
            {
                error = "Invalid source flower ID";
                return false;
            }

            // 0 is valid when the source flower no longer exists.
            if (seed.source_flower_id != 0 && (flower_ids.find(seed.source_flower_id) == flower_ids.end()))
            {
                error = "Unknown source flower ID: " + std::to_string(seed.source_flower_id);
                return false;
            }
        }

        // AI targets and exclusive flower claims
        std::unordered_set<int> claimed_flower_ids;

        for (const PlantEaterSaveData &eater : data.ai.plant_eaters)
        {
            if (eater.target_flower_id < 0)
            {
                error = "Invalid target flower ID";
                return false;
            }

            // A target may have disappeared before the next AI update
            if (eater.target_flower_id == 0)
                continue;

            if (flower_ids.find(eater.target_flower_id) == flower_ids.end())
            {
                error = "Unknown target flower ID: " + std::to_string(eater.target_flower_id);
                return false;
            }

            if (eater.state != EaterState::MOVING && eater.state != EaterState::EATING)
            {
                error = "AI state cannot have a flower target";
                return false;
            }

            if (!claimed_flower_ids.insert(eater.target_flower_id).second)
            {
                error = "Multiple AI claim flower ID: " + std::to_string(eater.target_flower_id);
                return false;
            }
        }

        return true;
    }

    bool validateTorches(const std::vector<TorchSaveData> &torches, std::string &error)
    {
        for (const TorchSaveData &torch : torches)
        {
            if (!validatePosition(torch.position, "torch.position", error))
                return false;

            switch (torch.element)
            {
            case Element::FIRE:
            case Element::ICE:
            case Element::WATER:
            case Element::LIGHTNING:
                break;

            default:
                error = "Invalid torch element";
                return false;
            }
        }

        return true;
    }

    bool validateMaterials(const GameSaveData &data, std::string &error)
    {
        for (int count : data.material_counts)
        {
            if (count < 0)
            {
                error = "Material count cannot be negative";
                return false;
            }
        }

        for (const MaterialSaveData &material : data.materials)
        {
            if (!validatePosition(material.position, "material.position", error))
                return false;

            if (std::string(materialTypeName(material.type)) == "UNKNOWN_MATERIAL_TYPE")
            {
                error = "Invalid material type";
                return false;
            }

            if (material.amount <= 0)
            {
                error = "Dropped material amount must be positive";
                return false;
            }

            if (!std::isfinite(material.pickup_delay_ms))
            {
                error = "Invalid material pickup delay";
                return false;
            }
        }

        // Biome creators: one per biome at most, biome 1-4
        std::unordered_set<int> creator_biomes;
        for (const BiomeCreatorSaveData &creator : data.biome_creators)
        {
            if (creator.biome < 1 || creator.biome > 4 || !creator_biomes.insert(creator.biome).second)
            {
                error = "Invalid biome creator biome";
                return false;
            }

            if (!validatePosition(creator.position, "biome_creator.position", error) ||
                !validatePosition(creator.target, "biome_creator.target", error))
                return false;

            if (!std::isfinite(creator.timer_ms))
            {
                error = "Invalid biome creator timer";
                return false;
            }
        }

        // Biomes: non-negative seed, each unlocked biome 1-4 listed once
        if (data.biomes.seed < 0)
        {
            error = "Invalid biome seed";
            return false;
        }
        std::unordered_set<int> unlocked_biomes;
        for (int biome : data.biomes.unlocked)
        {
            if (biome < 1 || biome > 4 || !unlocked_biomes.insert(biome).second)
            {
                error = "Invalid unlocked biome";
                return false;
            }
        }

        return true;
    }

    bool validateCrow(const GameSaveData &data, std::string &error)
    {
        const CrowSaveData &crow = data.crow;
        const int current_day = data.day_night.days_passed;

        const auto is_weekly_day = [](int day)
        { return day >= 6 && day % 7 == 6; };

        if (!is_weekly_day(crow.next_weekly_crow_day))
        {
            error = "Invalid crow.next_weekly_crow_day";
            return false;
        }

        if (crow.weekly_crow_retry_day < 0)
        {
            error = "Invalid crow.weekly_crow_retry_day";
            return false;
        }

        if (crow.pending_weekly_crow_day.has_value())
        {
            const int pending_day = *crow.pending_weekly_crow_day;

            if (!is_weekly_day(pending_day) || pending_day != crow.next_weekly_crow_day || pending_day > current_day)
            {
                error = "Invalid crow.pending_weekly_crow_day";
                return false;
            }

            if (crow.weekly_crow_retry_day != 0)
            {
                const long long latest_retry_day = static_cast<long long>(current_day) + 1;

                if (crow.weekly_crow_retry_day <= pending_day ||
                    static_cast<long long>(crow.weekly_crow_retry_day) > latest_retry_day)
                {
                    error = "Invalid crow retry timing";
                    return false;
                }
            }
        }
        else if (crow.weekly_crow_retry_day != 0)
        {
            error = "Crow retry day requires a pending evaluation";
            return false;
        }

        if (crow.last_completed_weekly_crow_day.has_value())
        {
            const int completed_day = *crow.last_completed_weekly_crow_day;

            if (!is_weekly_day(completed_day) || completed_day > current_day || completed_day >= crow.next_weekly_crow_day)
            {
                error = "Invalid crow.last_completed_weekly_crow_day";
                return false;
            }
        }

        if (crow.issued_result)
        {
            if (!validateEvaluation(*crow.issued_result, error))
                return false;

            if (!crow.pending_weekly_crow_day)
            {
                error = "Issued evaluation requires a pending weekly visit";
                return false;
            }

            if (crow.issued_result->scheduled_day != *crow.pending_weekly_crow_day)
            {
                error = "Issued evaluation does not match pending weekly day";
                return false;
            }
        }

        return true;
    }

    bool validatePotionFlight(const GameSaveData &data, std::string &error)
    {
        if (!data.potion_flight)
            return true;
        const auto &potion = *data.potion_flight;

        if (!validatePosition(potion.start_pos, "potion_flight.start_pos", error) ||
            !validatePosition(potion.velocity, "potion_flight.velocity", error) ||
            !validatePosition(potion.wind_offset, "potion_flight.wind_offset", error))
            return false;

        if (!std::isfinite(potion.elapsed_seconds) || potion.elapsed_seconds < 0.f ||
            potion.elapsed_seconds >= PotionSystem::FLIGHT_DURATION_SECONDS)
        {
            error = "Invalid potion flight elapsed time";
            return false;
        }

        // A finite input can still overflow while evaluating the trajectory
        for (int axis = 0; axis < 2; ++axis)
        {
            const double bound = std::abs(static_cast<double>(potion.start_pos[axis])) +
                                 std::abs(static_cast<double>(potion.velocity[axis])) * PotionSystem::FLIGHT_DURATION_SECONDS +
                                 std::abs(static_cast<double>(potion.wind_offset[axis]));
            if (bound > std::numeric_limits<float>::max())
            {
                error = "Potion flight trajectory exceeds finite position range";
                return false;
            }
        }

        // setup_game_world creates the whole garden before resolving this tile
        if (potion.target_tile.x < 0 || potion.target_tile.x >= garden_columns ||
            potion.target_tile.y < 0 || potion.target_tile.y >= garden_rows)
        {
            error = "Potion flight target tile is out of range";
            return false;
        }

        if (std::string(elementName(potion.target_element)) == "UNKNOWN_ELEMENT" ||
            (potion.destroys_obstacles && potion.destroys_flowers) ||
            ((potion.destroys_obstacles || potion.destroys_flowers)
                 ? potion.target_element != Element::NEUTRAL
                 : potion.target_element == Element::NEUTRAL))
        {
            error = "Invalid potion flight effect combination";
            return false;
        }
        return true;
    }

    bool validateSaveData(const GameSaveData &data, std::string &error)
    {
        error.clear();

        // Save Version Check
        if (data.version != CURRENT_SAVE_VERSION)
        {
            error = "Unsupported save version (Current Version = 2)";
            return false;
        }

        // Game ID Check
        if (data.run_id.empty())
        {
            error = "Game save requires run_id";
            return false;
        }

        // Remaining session time
        // if (!std::isfinite(data.time_left_ms) || data.time_left_ms < 0.f){
        //     error = "Invalid remaining session time";
        //     return false;
        // }

        // Ensure the displayed seconds fit in an int
        // const double remaining_seconds = std::ceil(static_cast<double>(data.time_left_ms) / 1000.0);

        // if (remaining_seconds > std::numeric_limits<int>::max()){
        //     error = "Remaining session time is too large";
        //     return false;
        // }

        // Player Position Check
        if (!validatePosition(data.player.position, "player", error))
            return false;

        // Player Facing Check
        if (data.player.facing < 0 || data.player.facing > 7)
        {
            error = "Invalid player facing";
            return false;
        }

        // Inventory Slot Range Check
        const int selected = data.inventory.selected_slot;

        if (selected < -1 ||
            (selected >= 0 &&
             static_cast<std::size_t>(selected) >= data.inventory.slots.size()))
        {
            error = "Invalid selected slot";
            return false;
        }

        // Inventroy Type and Count Check
        for (const auto &slot : data.inventory.slots)
        {
            if (std::string(itemTypeName(slot.type)) == "UNKNOWN_TYPE")
            {
                error = "Invalid ItemType";
                return false;
            }

            if (slot.count < 0)
            {
                error = "Invalid item count";
                return false;
            }
        }

        if (!data.inventory.loadout.empty() && data.inventory.loadout.size() != InventorySaveData::LOADOUT_SIZE)
        {
            error = "Invalid ring loadout length";
            return false;
        }

        // Ring Loadout Check
        std::unordered_set<int> loadout_items;
        for (int item : data.inventory.loadout)
        {
            if (item == -1)
                continue;
            if (item < 0 ||
                static_cast<std::size_t>(item) >= data.inventory.slots.size() ||
                !loadout_items.insert(item).second)
            {
                error = "Invalid ring loadout";
                return false;
            }
        }

        // Empty Hand
        if (selected >= 0 &&
            (data.inventory.loadout.empty() ? selected >= InventorySaveData::LOADOUT_SIZE : loadout_items.count(selected) == 0))
        {
            error = "Selected item is not in the ring loadout";
            return false;
        }

        // Rock Position Check
        for (const auto &rock : data.world_objects.rocks)
        {
            if (!validatePosition(rock.position, "rocks", error))
                return false;
        }

        // Seed Bag
        for (const auto &bag : data.world_objects.seed_bags)
        {
            // Seed Bag Position Check
            if (!validatePosition(bag.position, "seed_bags", error))
                return false;

            // Seed Type Check
            switch (bag.seed_type)
            {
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
            if (bag.amount <= 0)
            {
                error = "Seed bag amount must be positive";
                return false;
            }

            if (!std::isfinite(bag.pickup_delay_ms) || bag.pickup_delay_ms < 0.f)
            {
                error = "Invalid seed bag pickup delay";
                return false;
            }
        }

        // Mushrooms, Trees, Branches Position Check
        if (!validatePositions(data.world_objects.mushrooms, "mushrooms", error))
            return false;
        if (!validatePositions(data.world_objects.trees, "trees", error))
            return false;
        if (!validatePositions(data.world_objects.branches, "branches", error))
            return false;
        if (!validatePositions(data.world_objects.biome_objects, "biome_objects", error))
            return false;

        // Decorations Position Check
        if (!validatePositions(data.world_objects.wood_paths, "wood_paths", error))
            return false;
        if (!validatePositions(data.world_objects.fences, "fences", error))
            return false;
        for (const FenceGateSaveData &gate : data.world_objects.fence_gates)
        {
            if (!validatePosition(gate.position, "fence_gates", error))
                return false;
        }
        if (!validatePositions(data.world_objects.beds, "beds", error))
            return false;
        if (!validatePositions(data.world_objects.stone_pots, "stone_pots", error))
            return false;
        if (!validatePositions(data.world_objects.christmas_trees, "christmas_trees", error))
            return false;
        if (!validatePositions(data.world_objects.wood_benches, "wood_benches", error))
            return false;
        if (!validatePositions(data.world_objects.picnic_baskets, "picnic_baskets", error))
            return false;
        if (!validatePositions(data.world_objects.picnic_blankets, "picnic_blankets", error))
            return false;
        if (!validatePositions(data.world_objects.stone_benches, "stone_benches", error))
            return false;
        if (!validatePositions(data.world_objects.prayer_statues, "prayer_statues", error))
            return false;
        if (!validatePositions(data.world_objects.ponds, "ponds", error))
            return false;
        if (!validatePositions(data.world_objects.birdhouses, "birdhouses", error))
            return false;
        if (!validatePositions(data.world_objects.floating_crystals, "floating_crystals", error))
            return false;
        if (!validatePositions(data.world_objects.frog_statues, "frog_statues", error))
            return false;
        if (!validatePositions(data.world_objects.orb_man_statues, "orb_man_statues", error))
            return false;
        if (!validatePositions(data.world_objects.banner_crows, "banner_crows", error))
            return false;
        if (!validatePositions(data.world_objects.banner_crystals, "banner_crystals", error))
            return false;
        if (!validatePositions(data.world_objects.banner_hearts, "banner_hearts", error))
            return false;
        if (!validatePositions(data.world_objects.banner_mushrooms, "banner_mushrooms", error))
            return false;
        if (!validatePositions(data.world_objects.banner_spaces, "banner_spaces", error))
            return false;
        if (!validatePositions(data.world_objects.banner_squids, "banner_squids", error))
            return false;
        if (!validatePositions(data.world_objects.crystal_balls, "crystal_balls", error))
            return false;
        if (!validatePositions(data.world_objects.crystal_shelves, "crystal_shelves", error))
            return false;
        if (!validatePositions(data.world_objects.rune_stones, "rune_stones", error))
            return false;
        if (!validatePositions(data.world_objects.thrones, "thrones", error))
            return false;
        if (!validatePositions(data.world_objects.silver_fire_trophies, "silver_fire_trophies", error))
            return false;
        if (!validatePositions(data.world_objects.silver_ice_trophies, "silver_ice_trophies", error))
            return false;
        if (!validatePositions(data.world_objects.silver_lightning_trophies, "silver_lightning_trophies", error))
            return false;
        if (!validatePositions(data.world_objects.silver_water_trophies, "silver_water_trophies", error))
            return false;
        if (!validatePositions(data.world_objects.gold_fire_trophies, "gold_fire_trophies", error))
            return false;
        if (!validatePositions(data.world_objects.gold_ice_trophies, "gold_ice_trophies", error))
            return false;
        if (!validatePositions(data.world_objects.gold_lightning_trophies, "gold_lightning_trophies", error))
            return false;
        if (!validatePositions(data.world_objects.gold_water_trophies, "gold_water_trophies", error))
            return false;
        if (!validatePositions(data.world_objects.final_trophies, "final_trophies", error))
            return false;

        // Garden tiles
        if (!validateGrassTiles(data.grass_tiles, error))
            return false;

        // Day and Night
        const DayNightSaveData &day_night = data.day_night;
        if (day_night.days_passed < 0)
        {
            error = "Invalid day count";
            return false;
        }

        if (day_night.timer_ms < 0 || day_night.timer_ms > DAY_NIGHT_SWITCH_MS || !std::isfinite(day_night.timer_ms))
        {
            error = "Invalid day and night timer";
            return false;
        }

        WeatherType parsed_weather;
        if (!ParticleSystem::weather_from_name(data.weather, parsed_weather))
        {
            error = "Invalid weather";
            return false;
        }

        // Crow
        if (!validateCrow(data, error))
            return false;

        // Potion In-Flight
        if (!validatePotionFlight(data, error))
            return false;

        // AI
        if (!validateAI(data.ai, error))
            return false;

        // Flowers, harvested seeds, and cross-references
        if (!validateFlowers(data, error))
            return false;

        // Placed torches
        if (!validateTorches(data.torches, error))
            return false;

        // Materials
        if (!validateMaterials(data, error))
            return false;

        return true;
    }

    bool saveGame(const GameSaveData &data, const std::filesystem::path &path, std::string &error)
    {
        error.clear();

        // Use temp path while saving
        std::filesystem::path temp_path = path;
        temp_path += ".tmp";

        try
        {
            if (!validateSaveData(data, error))
                return false;

            // Convert data into json format
            const std::string contents = makeSaveJson(data).dump(4);

            // Create parent_path if not exists
            if (!path.parent_path().empty())
            {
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
        }
        catch (const std::exception &exception)
        {
            error = exception.what();

            std::error_code ignored;
            std::filesystem::remove(temp_path, ignored);

            return false;
        }
    }

    bool readJsonInt(const nlohmann::json &value, int &out, const char *field, std::string &error)
    {
        // Integer value check
        if (!value.is_number_integer())
        {
            error = std::string("Expected integer: ") + field;
            return false;
        }

        // Value Range Check
        if (value.is_number_unsigned())
        {
            const auto number = value.get<nlohmann::json::number_unsigned_t>();

            if (number <= std::numeric_limits<int>::max())
            {
                out = static_cast<int>(number);
                return true;
            }
        }
        else
        {
            const auto number = value.get<nlohmann::json::number_integer_t>();

            if (number >= std::numeric_limits<int>::min() && number <= std::numeric_limits<int>::max())
            {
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
        if (!value.is_number())
        {
            error = std::string("Expected number: ") + field;
            return false;
        }

        // Float Range Check
        const double number = value.get<double>(); // nlohmann::json store real numbers with double
        const double limit = std::numeric_limits<float>::max();

        if (!std::isfinite(number) || number < -limit || number > limit)
        {
            error = std::string("Invalid number: ") + field;
            return false;
        }

        out = static_cast<float>(number);
        return true;
    }

    bool readJsonPosition(const nlohmann::json &value, glm::vec2 &out, const char *field, std::string &error)
    {
        // Object Check
        if (!value.is_object())
        {
            error = std::string("Expected position object: ") + field;
            return false;
        }

        // X, Y Float Check
        const std::string x_field = std::string(field) + ".x";
        const std::string y_field = std::string(field) + ".y";

        return readJsonFloat(value.at("x"), out.x, x_field.c_str(), error) && readJsonFloat(value.at("y"), out.y, y_field.c_str(), error);
    }

    bool readJsonPositions(const nlohmann::json &values, std::vector<glm::vec2> &out, const char *field, std::string &error)
    {
        // Object Array Check
        if (!values.is_array())
        {
            error = std::string("Expected array: ") + field;
            return false;
        }

        // Position check for each objects
        const std::string position_field = std::string(field) + ".position";

        for (const auto &value : values)
        {
            glm::vec2 position{0.f, 0.f};

            if (!readJsonPosition(value.at("position"), position, position_field.c_str(), error))
            {
                return false;
            }

            out.push_back(position);
        }

        return true;
    }

    bool readJsonBool(const nlohmann::json &value, bool &out, const char *field, std::string &error)
    {
        if (!value.is_boolean())
        {
            error = std::string("Expected boolean: ") + field;
            return false;
        }

        out = value.get<bool>();
        return true;
    }

    bool readJsonTile(const nlohmann::json &value, glm::ivec2 &out, const char *field, std::string &error)
    {
        if (!value.is_object())
        {
            error = std::string("Expected tile object: ") + field;
            return false;
        }

        if (!value.contains("x") || !value.contains("y"))
        {
            error = std::string("Missing tile coordinates: ") + field;
            return false;
        }

        glm::ivec2 tile{0, 0};
        const std::string x_field = std::string(field) + ".x";
        const std::string y_field = std::string(field) + ".y";

        if (!readJsonInt(value.at("x"), tile.x, x_field.c_str(), error))
            return false;

        if (!readJsonInt(value.at("y"), tile.y, y_field.c_str(), error))
            return false;

        out = tile;
        return true;
    }

    bool readJsonPath(const nlohmann::json &value, PathSaveData &out, const char *field, std::string &error)
    {
        if (!value.is_object())
        {
            error = std::string("Expected path object: ") + field;
            return false;
        }

        if (!value.contains("tiles") || !value.contains("index"))
        {
            error = std::string("Missing path fields: ") + field;
            return false;
        }

        const auto &tiles = value.at("tiles");
        if (!tiles.is_array())
        {
            error = std::string("Expected array: ") + field + ".tiles";
            return false;
        }

        PathSaveData path;
        const std::string index_field = std::string(field) + ".index";

        if (!readJsonInt(value.at("index"), path.index, index_field.c_str(), error))
        {
            return false;
        }

        for (std::size_t i = 0; i < tiles.size(); ++i)
        {
            glm::ivec2 tile{0, 0};
            const std::string tile_field = std::string(field) + ".tiles[" + std::to_string(i) + "]";

            if (!readJsonTile(tiles.at(i), tile, tile_field.c_str(), error))
                return false;

            path.tiles.push_back(tile);
        }

        out = std::move(path);
        return true;
    }

    bool readJsonFloatArray(const nlohmann::json &value, std::vector<float> &out, const char *field, std::string &error)
    {
        if (!value.is_array())
        {
            error = std::string("Expected array: ") + field;
            return false;
        }

        std::vector<float> values;

        for (std::size_t i = 0; i < value.size(); ++i)
        {
            float number = 0.f;
            const std::string item_field = std::string(field) + "[" + std::to_string(i) + "]";

            if (!readJsonFloat(value.at(i), number, item_field.c_str(), error))
                return false;

            values.push_back(number);
        }

        out = std::move(values);
        return true;
    }

    bool readJsonOptionalInt(const nlohmann::json &value, std::optional<int> &out, const char *field, std::string &error)
    {
        if (value.is_null())
        {
            out.reset();
            return true;
        }

        int parsed = 0;
        if (!readJsonInt(value, parsed, field, error))
            return false;

        out = parsed;
        return true;
    }

    bool readSavedRunId(const std::filesystem::path& path, std::string& out_run_id, std::string& error)
    {
        error.clear();
        out_run_id.clear();
        try {
            std::ifstream file(path, std::ios::binary);

            if (!file.is_open()) {
                error = "Could not open saved game";
                return false;
            }

            file.exceptions(std::ios::badbit);

            const nlohmann::json root = nlohmann::json::parse(file);

            if (!root.is_object()) {
                error = "Expected saved game object";
                return false;
            }

            int version = 0;

            if (!readJsonInt(root.at("version"), version, "version", error))
                return false;

            if (version != 1 && version != CURRENT_SAVE_VERSION) {
                error = "Unsupported save version";
                return false;
            }

            if (!root.contains("run_id")) return true;

            const auto& value = root.at("run_id");

            if (!value.is_string() || value.get_ref<const std::string&>().empty()) {
                error = "Saved run_id must be a non-empty string";
                return false;
            }

            out_run_id = value.get<std::string>();
            
            return true;
        } catch (const std::exception& exception) {
            error = exception.what();
            return false;
        }
    }

    bool loadGame(GameSaveData &out_data, const std::filesystem::path &path, std::string &error)
    {
        error.clear();

        try
        {
            std::ifstream file(path, std::ios::binary);

            if (!file.is_open())
            {
                error = "Could not open save file";
                return false;
            }

            file.exceptions(std::ios::badbit);

            const nlohmann::json root = nlohmann::json::parse(file);

            GameSaveData loaded;

            // Version Load
            int file_version = 0;

            if (!readJsonInt(root.at("version"), file_version, "version", error))
                return false;

            if (file_version != 1 && file_version != CURRENT_SAVE_VERSION)
            {
                error = "Unsupported save version";
                return false;
            }

            // Game identity
            const bool needs_run_id = !root.contains("run_id");

            if (needs_run_id)
            {
                // Old saves did not contain a game identity
                loaded.run_id = generateRunId();
            }
            else
            {
                const auto &value = root.at("run_id");

                if (!value.is_string())
                {
                    error = "Expected string: run_id";
                    return false;
                }

                loaded.run_id = value.get<std::string>();

                if (loaded.run_id.empty())
                {
                    error = "run_id must not be empty";
                    return false;
                }
            }

            // Remaining session time
            // Older saves may contain this unused key; it is no longer required or read.
            // if (!readJsonFloat(root.at("time_left_ms"), loaded.time_left_ms, "time_left_ms", error))
            //     return false;

            // Player Load
            const auto &player = root.at("player");
            const auto &position = player.at("position");

            if (!readJsonFloat(position.at("x"), loaded.player.position.x, "player.position.x", error))
                return false;

            if (!readJsonFloat(position.at("y"), loaded.player.position.y, "player.position.y", error))
                return false;

            if (!readJsonInt(player.at("facing"), loaded.player.facing, "player.facing", error))
                return false;

            // Inventory Load
            const auto &inventory = root.at("inventory");

            if (!readJsonInt(inventory.at("selected_slot"), loaded.inventory.selected_slot, "inventory.selected_slot", error))
                return false;

            if (inventory.contains("loadout"))
            {
                const auto &loadout = inventory.at("loadout");
                if (!loadout.is_array())
                {
                    error = "Expected array: inventory.loadout";
                    return false;
                }
                for (const auto &entry : loadout)
                {
                    int item = -1;
                    if (!readJsonInt(entry, item, "inventory.loadout", error))
                        return false;
                    loaded.inventory.loadout.push_back(item);
                }
            }

            const auto &slots = inventory.at("slots");

            // Current Slot
            constexpr std::array<ItemType, 50> expected_types = {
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
                ItemType::TORCH_LIGHTNING,
                ItemType::FENCE,
                ItemType::WOOD_PATH,
                ItemType::BED,
                ItemType::STONE_POT,
                ItemType::CHRISTMAS_TREE,
                ItemType::WOOD_BENCH,
                ItemType::PICNIC_BASKET,
                ItemType::PICNIC_BLANKET,
                ItemType::STONE_BENCH,
                ItemType::PRAYER_STATUE,
                ItemType::POND,
                ItemType::BIRDHOUSE,
                ItemType::FLOATING_CRYSTAL,
                ItemType::FROG_STATUE,
                ItemType::ORB_MAN_STATUE,
                ItemType::FENCE_GATE,
                ItemType::BANNER_CROW,
                ItemType::BANNER_CRYSTAL,
	            ItemType::BANNER_HEART,
	            ItemType::BANNER_MUSHROOM,
	            ItemType::BANNER_SPACE,
	            ItemType::BANNER_SQUID,
	            ItemType::CRYSTAL_BALL,
	            ItemType::CRYSTAL_SHELF,
	            ItemType::RUNE_STONE,
	            ItemType::THRONE,
	            ItemType::WELL,
	            ItemType::SILVER_FIRE_TROPHY,
	            ItemType::SILVER_ICE_TROPHY,
	            ItemType::SILVER_LIGHTNING_TROPHY,
	            ItemType::SILVER_WATER_TROPHY,
	            ItemType::GOLD_FIRE_TROPHY,
	            ItemType::GOLD_ICE_TROPHY,
	            ItemType::GOLD_LIGHTNING_TROPHY,
	            ItemType::GOLD_WATER_TROPHY,
                ItemType::FINAL_TROPHY};

            // Older inventories may omit Potion 6 and/or trailing decorations.
            if (!slots.is_array() || slots.size() < expected_types.size() - 2 || slots.size() > expected_types.size())
            {
                error = "Invalid inventory slot count";
                return false;
            }

            const bool missing_potion_six =
                slots.at(9).is_object() &&
                slots.at(9).contains("type") &&
                slots.at(9).at("type").is_string() &&
                slots.at(9).at("type").get<std::string>() == "TORCH_FIRE";

            std::size_t expected_index = 0;
            for (std::size_t i = 0; i < slots.size(); ++i)
            {
                const auto &entry = slots.at(i);

                const std::string type_name = entry.at("type").get<std::string>();
                if (missing_potion_six && i == 9)
                {
                    loaded.inventory.slots.push_back({ItemType::POTION_6, 0});
                    ++expected_index;
                }

                if (expected_index >= expected_types.size() ||
                    type_name != itemTypeName(expected_types[expected_index]))
                {
                    error = "Invalid inventory slot type or order";
                    return false;
                }

                InventorySlotSaveData slot;
                slot.type = expected_types[expected_index++];

                if (!readJsonInt(entry.at("count"), slot.count, "inventory.slots.count", error))
                    return false;

                loaded.inventory.slots.push_back(slot);
            }

            while (expected_index < expected_types.size())
            {
                const ItemType missing_type = expected_types[expected_index++];
                if (missing_type != ItemType::FENCE &&
                    missing_type != ItemType::WOOD_PATH &&
                    missing_type != ItemType::BED &&
                    missing_type != ItemType::STONE_POT &&
                    missing_type != ItemType::CHRISTMAS_TREE &&
                    missing_type != ItemType::WOOD_BENCH &&
                    missing_type != ItemType::PICNIC_BASKET &&
                    missing_type != ItemType::PICNIC_BLANKET &&
                    missing_type != ItemType::STONE_BENCH &&
                    missing_type != ItemType::PRAYER_STATUE &&
                    missing_type != ItemType::POND &&
                    missing_type != ItemType::BIRDHOUSE &&
                    missing_type != ItemType::FLOATING_CRYSTAL &&
                    missing_type != ItemType::FROG_STATUE &&
                    missing_type != ItemType::ORB_MAN_STATUE &&
                    missing_type != ItemType::FENCE_GATE &&
                    missing_type != ItemType::BANNER_CROW &&
                    missing_type != ItemType::BANNER_CRYSTAL &&
	                missing_type != ItemType::BANNER_HEART &&
	                missing_type != ItemType::BANNER_MUSHROOM &&
	                missing_type != ItemType::BANNER_SPACE &&
	                missing_type != ItemType::BANNER_SQUID &&
	                missing_type != ItemType::CRYSTAL_BALL &&
	                missing_type != ItemType::CRYSTAL_SHELF &&
	                missing_type != ItemType::RUNE_STONE &&
	                missing_type != ItemType::THRONE &&
	                missing_type != ItemType::WELL &&
	                missing_type != ItemType::SILVER_FIRE_TROPHY &&
	                missing_type != ItemType::SILVER_ICE_TROPHY &&
	                missing_type != ItemType::SILVER_LIGHTNING_TROPHY &&
	                missing_type != ItemType::SILVER_WATER_TROPHY &&
	                missing_type != ItemType::GOLD_FIRE_TROPHY &&
	                missing_type != ItemType::GOLD_ICE_TROPHY &&
	                missing_type != ItemType::GOLD_LIGHTNING_TROPHY &&
	                missing_type != ItemType::GOLD_WATER_TROPHY &&
                    missing_type != ItemType::FINAL_TROPHY)
                {
                    error = "Missing required inventory slot";
                    return false;
                }
                loaded.inventory.slots.push_back({missing_type, 0});
            }

            // References use the saved slot order. Check bounds before migration
            // so inserting Potion 6 cannot make an invalid old index appear valid.
            const auto restore_slot_index = [&](int &index)
            {
                if (index < -1 || (index >= 0 &&
                                   static_cast<std::size_t>(index) >= slots.size()))
                    return false;
                if (missing_potion_six && index >= 9)
                    ++index;
                return true;
            };
            if (!restore_slot_index(loaded.inventory.selected_slot))
            {
                error = "Invalid saved selected slot";
                return false;
            }
            for (int &item : loaded.inventory.loadout)
            {
                if (!restore_slot_index(item))
                {
                    error = "Invalid saved ring loadout index";
                    return false;
                }
            }

            // Selected Inventory Load
            if (loaded.inventory.loadout.empty() && loaded.inventory.selected_slot >= InventorySaveData::LOADOUT_SIZE)
                // Older files without a custom loadout use slots 0..7. An old
                // out-of-ring selection has no restorable ring position.
                loaded.inventory.selected_slot = -1;

            // World Objects Load
            const auto &world = root.at("world_objects");

            if (!world.is_object())
            {
                error = "Expected object: world_objects";
                return false;
            }

            const auto &rocks = world.at("rocks");
            const auto &seed_bags = world.at("seed_bags");

            if (!rocks.is_array() || !seed_bags.is_array())
            {
                error = "Expected arrays: world_objects.rocks and seed_bags";
                return false;
            }

            // World Rocks Load
            for (const auto &entry : rocks)
            {
                RockSaveData rock;

                if (!readJsonPosition(entry.at("position"), rock.position, "world_objects.rocks.position", error))
                    return false;

                if (!entry.at("small").is_boolean())
                {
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
                ItemType::SEED_4};

            for (const auto &entry : seed_bags)
            {
                SeedBagSaveData bag;

                // Position Read
                if (!readJsonPosition(entry.at("position"), bag.position, "world_objects.seed_bags.position", error))
                    return false;

                const std::string type_name = entry.at("seed_type").get<std::string>();

                // Type Read
                bool found_type = false;

                for (ItemType type : seed_types)
                {
                    if (type_name == itemTypeName(type))
                    {
                        bag.seed_type = type;
                        found_type = true;
                        break;
                    }
                }

                if (!found_type)
                {
                    error = "Unknown seed type: " + type_name;
                    return false;
                }

                // Amount Read
                if (!readJsonInt(entry.at("amount"), bag.amount, "world_objects.seed_bags.amount", error))
                    return false;

                // Older saves recreated ordinary bags with the default 500 ms delay
                if (entry.contains("pickup_delay_ms") &&
                    !readJsonFloat(entry.at("pickup_delay_ms"), bag.pickup_delay_ms, "world_objects.seed_bags.pickup_delay_ms", error))
                    return false;

                if (entry.contains("collecting") &&
                    !readJsonBool(entry.at("collecting"), bag.collecting, "world_objects.seed_bags.collecting", error))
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

            // older saves have no biome objects; the biome creators make new ones
            if (world.contains("biome_objects") &&
                !readJsonPositions(world.at("biome_objects"), loaded.world_objects.biome_objects, "world_objects.biome_objects", error))
                return false;

            if (world.contains("fences"))
            {
                const auto &fences = world.at("fences");
                if (!fences.is_array())
                {
                    error = "Expected array: world_objects.fences";
                    return false;
                }

                for (const auto &entry : fences)
                {
                    if (!entry.is_object())
                    {
                        error = "Expected object: world_objects.fences entry";
                        return false;
                    }

                    glm::vec2 fence_position{0.f, 0.f};
                    if (!readJsonPosition(entry.at("position"), fence_position, "world_objects.fences.position", error))
                        return false;

                    loaded.world_objects.fences.push_back(fence_position);
                }
            }

            if (world.contains("fence_gates"))
            {
                const auto &fence_gates = world.at("fence_gates");
                if (!fence_gates.is_array())
                {
                    error = "Expected array: world_objects.fence_gates";
                    return false;
                }

                for (const auto &entry : fence_gates)
                {
                    if (!entry.is_object() || !entry.contains("position") || !entry.contains("open"))
                    {
                        error = "Expected fence gate position and open state";
                        return false;
                    }

                    FenceGateSaveData gate;
                    if (!readJsonPosition(entry.at("position"), gate.position,
                                          "world_objects.fence_gates.position", error) ||
                        !readJsonBool(entry.at("open"), gate.open,
                                      "world_objects.fence_gates.open", error))
                    {
                        return false;
                    }

                    loaded.world_objects.fence_gates.push_back(gate);
                }
            }

            if (world.contains("wood_paths") &&
                !readJsonPositions(world.at("wood_paths"), loaded.world_objects.wood_paths,
                                   "world_objects.wood_paths", error))
            {
                return false;
            }

            if (!readJsonPositions(world.at("beds"), loaded.world_objects.beds, "world_objects.beds", error))
                return false;

            if (!readJsonPositions(world.at("stone_pots"), loaded.world_objects.stone_pots, "world_objects.stone_pots", error))
                return false;

            if (!readJsonPositions(world.at("christmas_trees"), loaded.world_objects.christmas_trees, "world_objects.christmas_trees", error))
                return false;

            if (!readJsonPositions(world.at("wood_benches"), loaded.world_objects.wood_benches, "world_objects.wood_benches", error))
                return false;

            if (!readJsonPositions(world.at("picnic_baskets"), loaded.world_objects.picnic_baskets, "world_objects.picnic_baskets", error))
                return false;

            if (!readJsonPositions(world.at("picnic_blankets"), loaded.world_objects.picnic_blankets, "world_objects.picnic_blankets", error))
                return false;

            if (!readJsonPositions(world.at("stone_benches"), loaded.world_objects.stone_benches, "world_objects.stone_benches", error))
                return false;

            if (!readJsonPositions(world.at("prayer_statues"), loaded.world_objects.prayer_statues, "world_objects.prayer_statues", error))
                return false;

            if (!readJsonPositions(world.at("ponds"), loaded.world_objects.ponds, "world_objects.ponds", error))
                return false;
            if (!readJsonPositions(world.at("birdhouses"), loaded.world_objects.birdhouses, "world_objects.birdhouses", error))
                return false;
            if (!readJsonPositions(world.at("floating_crystals"), loaded.world_objects.floating_crystals, "world_objects.floating_crystals", error))
                return false;
            if (!readJsonPositions(world.at("frog_statues"), loaded.world_objects.frog_statues, "world_objects.frog_statues", error))
                return false;
            if (!readJsonPositions(world.at("orb_man_statues"), loaded.world_objects.orb_man_statues, "world_objects.orb_man_statues", error))
                return false;
            if (!readJsonPositions(world.at("banner_crows"), loaded.world_objects.banner_crows, "banner_crows", error))
                return false;
            if (!readJsonPositions(world.at("banner_crystals"), loaded.world_objects.banner_crystals, "banner_crystals", error))
                return false;
            if (!readJsonPositions(world.at("banner_hearts"), loaded.world_objects.banner_hearts, "banner_hearts", error))
                return false;
            if (!readJsonPositions(world.at("banner_mushrooms"), loaded.world_objects.banner_mushrooms, "banner_mushrooms", error))
                return false;
            if (!readJsonPositions(world.at("banner_spaces"), loaded.world_objects.banner_spaces, "banner_spaces", error))
                return false;
            if (!readJsonPositions(world.at("banner_squids"), loaded.world_objects.banner_squids, "banner_squids", error))
                return false;
            if (!readJsonPositions(world.at("crystal_balls"), loaded.world_objects.crystal_balls, "crystal_balls", error))
                return false;
            if (!readJsonPositions(world.at("crystal_shelves"), loaded.world_objects.crystal_shelves, "crystal_shelves", error))
                return false;
            if (!readJsonPositions(world.at("rune_stones"), loaded.world_objects.rune_stones, "rune_stones", error))
                return false;
            if (!readJsonPositions(world.at("thrones"), loaded.world_objects.thrones, "thrones", error))
                return false;
            if (!readJsonPositions(world.at("silver_fire_trophies"), loaded.world_objects.silver_fire_trophies, "silver_fire_trophies", error))
                return false;
            if (!readJsonPositions(world.at("silver_ice_trophies"), loaded.world_objects.silver_ice_trophies, "silver_ice_trophies", error))
                return false;
            if (!readJsonPositions(world.at("silver_lightning_trophies"), loaded.world_objects.silver_lightning_trophies, "silver_lightning_trophies", error))
                return false;
            if (!readJsonPositions(world.at("silver_water_trophies"), loaded.world_objects.silver_water_trophies, "silver_water_trophies", error))
                return false;
            if (!readJsonPositions(world.at("gold_fire_trophies"), loaded.world_objects.gold_fire_trophies, "gold_fire_trophies", error))
                return false;
            if (!readJsonPositions(world.at("gold_ice_trophies"), loaded.world_objects.gold_ice_trophies, "gold_ice_trophies", error))
                return false;
            if (!readJsonPositions(world.at("gold_lightning_trophies"), loaded.world_objects.gold_lightning_trophies, "gold_lightning_trophies", error))
                return false;
            if (!readJsonPositions(world.at("gold_water_trophies"), loaded.world_objects.gold_water_trophies, "gold_water_trophies", error))
                return false;
            if (!readJsonPositions(world.at("final_trophies"), loaded.world_objects.final_trophies, "final_trophies", error))
                return false;

            // Grass Tiles Load
            const auto &grass_tiles = root.at("grass_tiles");

            if (!grass_tiles.is_array())
            {
                error = "Expected array: grass_tiles";
                return false;
            }

            constexpr std::array<Element, 6> elements = {
                Element::NEUTRAL,
                Element::FIRE,
                Element::ICE,
                Element::WATER,
                Element::LIGHTNING};

            for (const auto &entry : grass_tiles)
            {
                GrassTileSaveData tile;

                // Row & Column Int Check
                if (!readJsonInt(entry.at("row"), tile.row, "grass_tiles.row", error))
                    return false;
                if (!readJsonInt(entry.at("col"), tile.col, "grass_tiles.col", error))
                    return false;

                // Element Check
                const std::string element_name = entry.at("element").get<std::string>();

                bool found_element = false;

                for (Element element : elements)
                {
                    if (element_name == elementName(element))
                    {
                        tile.element = element;
                        found_element = true;
                        break;
                    }
                }

                if (!found_element)
                {
                    error = "Unknown grass tile element: " + element_name;
                    return false;
                }

                if (!readJsonFloat(entry.at("charge"), tile.charge, "grass_tiles.charge", error))
                    return false;

                loaded.grass_tiles.push_back(tile);
            }

            // Day and Night Load
            const auto &day_night = root.at("day_night");

            if (!readJsonInt(day_night.at("days_passed"), loaded.day_night.days_passed, "day_night.days_passed", error))
                return false;

            if (!day_night.at("is_night").is_boolean())
            {
                error = "Expected boolean: day_night.is_night";
                return false;
            }
            loaded.day_night.is_night = day_night.at("is_night").get<bool>();

            if (!readJsonFloat(day_night.at("timer_ms"), loaded.day_night.timer_ms, "day_night.timer_ms", error))
                return false;

            // Older version-1 saves have no weather field and retain the SUNNY default.
            if (root.contains("weather"))
            {
                if (!root.at("weather").is_string())
                {
                    error = "Expected string: weather";
                    return false;
                }
                loaded.weather = root.at("weather").get<std::string>();
            }

            // AI Load
            const auto &ai = root.at("ai");

            if (!ai.is_object())
            {
                error = "Expected object: ai";
                return false;
            }

            if (!ai.at("plant_eaters").is_array())
            {
                error = "Expected array: ai.plant_eaters";
                return false;
            }

            if (!ai.at("obstacle_creators").is_array())
            {
                error = "Expected array: ai.obstacle_creators";
                return false;
            }

            const EaterState eater_states[] = {
                EaterState::SPAWNING,
                EaterState::EVALUATING,
                EaterState::MOVING,
                EaterState::EATING,
                EaterState::LEAVING,
                EaterState::FLEEING,
                EaterState::RETREATING};

            const auto &plant_eaters = ai.at("plant_eaters");

            for (const auto &entry : plant_eaters)
            {
                if (!entry.is_object())
                {
                    error = "Expected object: ai.plant_eaters entry";
                    return false;
                }

                PlantEaterSaveData eater;

                // Position
                if (!readJsonPosition(entry.at("position"), eater.position, "ai.plant_eaters.position", error))
                    return false;

                // State
                const auto &state_value = entry.at("state");
                if (!state_value.is_string())
                {
                    error = "Expected string: ai.plant_eaters.state";
                    return false;
                }

                const std::string state_name = state_value.get<std::string>();
                bool found_state = false;

                for (EaterState state : eater_states)
                {
                    if (state_name == eaterStateName(state))
                    {
                        eater.state = state;
                        found_state = true;
                        break;
                    }
                }

                if (!found_state)
                {
                    error = "Unknown eater state: " + state_name;
                    return false;
                }

                if (!readJsonFloat(entry.at("timer_ms"), eater.timer_ms, "ai.plant_eaters.timer_ms", error))
                    return false;

                if (!readJsonBool(entry.at("spawn_offscreen"), eater.spawn_offscreen, "ai.plant_eaters.spawn_offscreen", error))
                    return false;

                if (!readJsonBool(entry.at("drains"), eater.drains, "ai.plant_eaters.drains", error))
                    return false;

                // Drives
                if (!readJsonFloat(entry.at("hunger"), eater.hunger, "ai.plant_eaters.hunger", error))
                    return false;

                if (!readJsonFloat(entry.at("fear"), eater.fear, "ai.plant_eaters.fear", error))
                    return false;

                // Target
                if (!readJsonInt(entry.at("target_flower_id"), eater.target_flower_id, "ai.plant_eaters.target_flower_id", error))
                    return false;

                if (!readJsonTile(entry.at("target_tile"), eater.target_tile, "ai.plant_eaters.target_tile", error))
                    return false;

                // Awareness
                if (!readJsonPosition(
                        entry.at("last_known_player_tile"), eater.last_known_player_tile,
                        "ai.plant_eaters.last_known_player_tile", error))
                    return false;

                if (!readJsonFloat(entry.at("confidence"), eater.confidence, "ai.plant_eaters.confidence", error))
                    return false;

                // Movement
                if (!readJsonPath(entry.at("path"), eater.path, "ai.plant_eaters.path", error))
                    return false;

                // Pending interaction
                if (!readJsonBool(entry.at("shooed"), eater.shooed, "ai.plant_eaters.shooed", error))
                    return false;

                loaded.ai.plant_eaters.push_back(std::move(eater));
            }

            const auto &obstacle_creators = ai.at("obstacle_creators");

            const CreatorState creator_states[] = {
                CreatorState::SPAWNING,
                CreatorState::IDLE,
                CreatorState::WANDERING,
                CreatorState::DIGGING,
                CreatorState::SLEEPING};

            for (const auto &entry : obstacle_creators)
            {
                if (!entry.is_object())
                {
                    error = "Expected object: ai.obstacle_creators entry";
                    return false;
                }

                ObstacleCreatorSaveData creator;

                // Position
                if (!readJsonPosition(entry.at("position"), creator.position, "ai.obstacle_creators.position", error))
                    return false;

                // State
                const auto &state_value = entry.at("state");
                if (!state_value.is_string())
                {
                    error = "Expected string: ai.obstacle_creators.state";
                    return false;
                }

                const std::string state_name = state_value.get<std::string>();
                bool found_state = false;

                for (CreatorState state : creator_states)
                {
                    if (state_name == creatorStateName(state))
                    {
                        creator.state = state;
                        found_state = true;
                        break;
                    }
                }

                if (!found_state)
                {
                    error = "Unknown creator state: " + state_name;
                    return false;
                }

                if (!readJsonFloat(entry.at("timer_ms"), creator.timer_ms, "ai.obstacle_creators.timer_ms", error))
                    return false;

                if (!readJsonBool(
                        entry.at("spawn_offscreen"), creator.spawn_offscreen,
                        "ai.obstacle_creators.spawn_offscreen", error))
                    return false;

                // Movement
                if (!readJsonPath(entry.at("path"), creator.path, "ai.obstacle_creators.path", error))
                    return false;

                // Pending interaction
                if (!readJsonBool(entry.at("fed"), creator.fed, "ai.obstacle_creators.fed", error))
                    return false;

                loaded.ai.obstacle_creators.push_back(std::move(creator));
            }

            // Shared AI memory
            if (!readJsonFloatArray(ai.at("type_preferences"), loaded.ai.type_preferences, "ai.type_preferences", error))
                return false;

            if (!readJsonFloatArray(ai.at("zone_shoo_memory"), loaded.ai.zone_shoo_memory, "ai.zone_shoo_memory", error))
                return false;

            // Saves from before textures were added or the map grew: new textures go on the end, so pad
            // preferences with 0; zones no longer line up after a map resize, so let the AI start them fresh
            if (!loaded.ai.type_preferences.empty())
                loaded.ai.type_preferences.resize(static_cast<std::size_t>(texture_count), 0.f);
            const int zones_w = (garden_columns + AI_ZONE_SIZE - 1) / AI_ZONE_SIZE;
            const int zones_h = (garden_rows + AI_ZONE_SIZE - 1) / AI_ZONE_SIZE;
            if (loaded.ai.zone_shoo_memory.size() != static_cast<std::size_t>(zones_w * zones_h))
                loaded.ai.zone_shoo_memory.clear();

            // Flowers Load
            const auto &flowers = root.at("flowers");

            if (!flowers.is_array())
            {
                error = "Expected array: flowers";
                return false;
            }

            const TEXTURE_ASSET_ID flower_textures[] = {
                TEXTURE_ASSET_ID::FLOWER_BLUE,
                TEXTURE_ASSET_ID::FLOWER_RED,
                TEXTURE_ASSET_ID::FLOWER_YELLOW,
                TEXTURE_ASSET_ID::FLOWER_WHITE};

            const GrowthStage growth_stages[] = {
                GrowthStage::SPROUT,
                GrowthStage::BUD,
                GrowthStage::MATURE};

            for (const auto &entry : flowers)
            {
                if (!entry.is_object())
                {
                    error = "Expected object: flowers entry";
                    return false;
                }

                FlowerSaveData flower;

                if (!readJsonInt(entry.at("id"), flower.id, "flowers.id", error))
                    return false;
                if (!readJsonPosition(entry.at("position"), flower.position, "flowers.position", error))
                    return false;

                // Flower type
                const auto &texture_value = entry.at("mature_texture");
                if (!texture_value.is_string())
                {
                    error = "Expected string: flowers.mature_texture";
                    return false;
                }

                const std::string texture_name = texture_value.get<std::string>();
                bool found_texture = false;

                for (TEXTURE_ASSET_ID texture : flower_textures)
                {
                    if (texture_name == flowerTextureName(texture))
                    {
                        flower.mature_texture = texture;
                        found_texture = true;
                        break;
                    }
                }

                if (!found_texture)
                {
                    error = "Unknown flower texture: " + texture_name;
                    return false;
                }

                // Growth stage
                const auto &stage_value = entry.at("stage");
                if (!stage_value.is_string())
                {
                    error = "Expected string: flowers.stage";
                    return false;
                }

                const std::string stage_name = stage_value.get<std::string>();
                bool found_stage = false;

                for (GrowthStage stage : growth_stages)
                {
                    if (stage_name == growthStageName(stage))
                    {
                        flower.stage = stage;
                        found_stage = true;
                        break;
                    }
                }

                if (!found_stage)
                {
                    error = "Unknown flower growth stage: " + stage_name;
                    return false;
                }

                // Timers and pause state
                if (!readJsonFloat(
                        entry.at("growth_timer_ms"), flower.growth_timer_ms,
                        "flowers.growth_timer_ms", error))
                    return false;

                if (!readJsonFloat(
                        entry.at("seed_spawn_timer_ms"), flower.seed_spawn_timer_ms,
                        "flowers.seed_spawn_timer_ms", error))
                    return false;

                if (!readJsonBool(
                        entry.at("growth_paused"), flower.growth_paused,
                        "flowers.growth_paused", error))
                    return false;

                if (entry.contains("next_seed_slot") &&
                    !readJsonInt(entry.at("next_seed_slot"), flower.next_seed_slot,
                                 "flowers.next_seed_slot", error))
                    return false;

                loaded.flowers.push_back(flower);
            }

            // Harvested Seeds Load
            const auto &harvested_seeds = root.at("harvested_seeds");

            if (!harvested_seeds.is_array())
            {
                error = "Expected array: harvested_seeds";
                return false;
            }

            const ItemType harvested_seed_types[] = {
                ItemType::SEED_1,
                ItemType::SEED_2,
                ItemType::SEED_3,
                ItemType::SEED_4};

            for (const auto &entry : harvested_seeds)
            {
                if (!entry.is_object())
                {
                    error = "Expected object: harvested_seeds entry";
                    return false;
                }

                HarvestedSeedSaveData seed;

                if (!readJsonPosition(entry.at("position"), seed.position, "harvested_seeds.position", error))
                    return false;

                // Seed type
                const auto &type_value = entry.at("seed_type");
                if (!type_value.is_string())
                {
                    error = "Expected string: harvested_seeds.seed_type";
                    return false;
                }

                const std::string type_name = type_value.get<std::string>();
                bool found_type = false;

                for (ItemType type : harvested_seed_types)
                {
                    if (type_name == itemTypeName(type))
                    {
                        seed.seed_type = type;
                        found_type = true;
                        break;
                    }
                }

                if (!found_type)
                {
                    error = "Unknown harvested seed type: " + type_name;
                    return false;
                }

                if (!readJsonInt(entry.at("amount"), seed.amount, "harvested_seeds.amount", error))
                    return false;

                if (!readJsonFloat(
                        entry.at("pickup_delay_ms"), seed.pickup_delay_ms,
                        "harvested_seeds.pickup_delay_ms", error))
                    return false;

                if (!readJsonBool(
                        entry.at("collecting"), seed.collecting,
                        "harvested_seeds.collecting", error))
                    return false;

                if (!readJsonInt(
                        entry.at("source_flower_id"), seed.source_flower_id,
                        "harvested_seeds.source_flower_id", error))
                    return false;

                if (entry.contains("landing_position") && !entry.at("landing_position").is_null())
                {
                    glm::vec2 landing;

                    if (!readJsonPosition(entry.at("landing_position"), landing, "harvested_seeds.landing_position", error))
                        return false;
                    seed.landing_position = landing;
                }

                loaded.harvested_seeds.push_back(seed);
            }

            // Placed Torches Load
            const auto &torches = root.at("torches");

            if (!torches.is_array())
            {
                error = "Expected array: torches";
                return false;
            }

            const Element torch_elements[] = {
                Element::FIRE,
                Element::ICE,
                Element::WATER,
                Element::LIGHTNING};

            for (const auto &entry : torches)
            {
                if (!entry.is_object())
                {
                    error = "Expected object: torches entry";
                    return false;
                }

                TorchSaveData torch;

                if (!readJsonPosition(entry.at("position"), torch.position, "torches.position", error))
                    return false;

                const auto &element_value = entry.at("element");

                if (!element_value.is_string())
                {
                    error = "Expected string: torches.element";
                    return false;
                }

                const std::string element_name = element_value.get<std::string>();
                bool found_element = false;

                for (Element element : torch_elements)
                {
                    if (element_name == elementName(element))
                    {
                        torch.element = element;
                        found_element = true;
                        break;
                    }
                }

                if (!found_element)
                {
                    error = "Unknown torch element: " + element_name;
                    return false;
                }

                loaded.torches.push_back(torch);
            }

            // Owned Materials Load
            const auto &counts = root.at("material_counts");

            // older saves only have stone, mushroom and wood, the rest stay 0
            if (!counts.is_array() ||
                (counts.size() != loaded.material_counts.size() && counts.size() != 3))
            {
                error = "Expected material_counts array with 3 or " +
                        std::to_string(loaded.material_counts.size()) + " entries";
                return false;
            }

            for (std::size_t i = 0; i < counts.size(); ++i)
            {
                const std::string field = "material_counts[" + std::to_string(i) + "]";

                if (!readJsonInt(counts.at(i), loaded.material_counts[i], field.c_str(), error))
                    return false;
            }

            // Dropped Materials Load
            const auto &materials = root.at("materials");

            if (!materials.is_array())
            {
                error = "Expected array: materials";
                return false;
            }

            const MaterialType material_types[] = {
                MaterialType::STONE,
                MaterialType::MUSHROOM,
                MaterialType::WOOD,
                MaterialType::STAR_FRAGMENT,
                MaterialType::CRYSTAL,
                MaterialType::CORAL,
                MaterialType::FAIRY_DUST};

            for (const auto &entry : materials)
            {
                if (!entry.is_object())
                {
                    error = "Expected object: materials entry";
                    return false;
                }

                MaterialSaveData material;

                if (!readJsonPosition(entry.at("position"), material.position, "materials.position", error))
                    return false;

                const auto &type_value = entry.at("type");

                if (!type_value.is_string())
                {
                    error = "Expected string: materials.type";
                    return false;
                }

                const std::string type_name = type_value.get<std::string>();
                bool found_type = false;

                for (MaterialType type : material_types)
                {
                    if (type_name == materialTypeName(type))
                    {
                        material.type = type;
                        found_type = true;
                        break;
                    }
                }

                if (!found_type)
                {
                    error = "Unknown material type: " + type_name;
                    return false;
                }

                if (!readJsonInt(entry.at("amount"), material.amount, "materials.amount", error))
                    return false;
                if (!readJsonFloat(entry.at("pickup_delay_ms"), material.pickup_delay_ms, "materials.pickup_delay_ms", error))
                    return false;
                if (!readJsonBool(entry.at("collecting"), material.collecting, "materials.collecting", error))
                    return false;

                loaded.materials.push_back(material);
            }

            // Biome Creators Load (missing in older saves)
            if (root.contains("biome_creators"))
            {
                const auto &biome_creators = root.at("biome_creators");

                if (!biome_creators.is_array())
                {
                    error = "Expected array: biome_creators";
                    return false;
                }

                for (const auto &entry : biome_creators)
                {
                    if (!entry.is_object())
                    {
                        error = "Expected object: biome_creators entry";
                        return false;
                    }

                    BiomeCreatorSaveData creator;
                    if (!readJsonInt(entry.at("biome"), creator.biome, "biome_creators.biome", error))
                        return false;
                    if (!readJsonPosition(entry.at("position"), creator.position, "biome_creators.position", error))
                        return false;
                    if (!readJsonPosition(entry.at("target"), creator.target, "biome_creators.target", error))
                        return false;
                    if (!readJsonFloat(entry.at("timer_ms"), creator.timer_ms, "biome_creators.timer_ms", error))
                        return false;
                    if (!readJsonBool(entry.at("moving"), creator.moving, "biome_creators.moving", error))
                        return false;

                    loaded.biome_creators.push_back(creator);
                }
            }

            // Biomes Load (missing in older saves)
            if (root.contains("biomes"))
            {
                const auto &biomes = root.at("biomes");
                if (!biomes.is_object() || !biomes.contains("seed") || !biomes.contains("unlocked") ||
                    !biomes.at("unlocked").is_array())
                {
                    error = "Expected object with seed and unlocked: biomes";
                    return false;
                }

                if (!readJsonInt(biomes.at("seed"), loaded.biomes.seed, "biomes.seed", error))
                    return false;
                for (const auto &entry : biomes.at("unlocked"))
                {
                    int biome = 0;
                    if (!readJsonInt(entry, biome, "biomes.unlocked", error))
                        return false;
                    loaded.biomes.unlocked.push_back(biome);
                }
            }

            // Crow Load
            if (root.contains("crow"))
            {
                const auto &crow = root.at("crow");

                if (!crow.is_object())
                {
                    error = "Expected object: crow";
                    return false;
                }

                if (!readJsonInt(
                        crow.at("next_weekly_crow_day"), loaded.crow.next_weekly_crow_day,
                        "crow.next_weekly_crow_day", error))
                    return false;

                if (!readJsonOptionalInt(
                        crow.at("pending_weekly_crow_day"), loaded.crow.pending_weekly_crow_day,
                        "crow.pending_weekly_crow_day", error))
                    return false;

                if (!readJsonInt(
                        crow.at("weekly_crow_retry_day"), loaded.crow.weekly_crow_retry_day,
                        "crow.weekly_crow_retry_day", error))
                    return false;

                if (!readJsonOptionalInt(
                        crow.at("last_completed_weekly_crow_day"), loaded.crow.last_completed_weekly_crow_day,
                        "crow.last_completed_weekly_crow_day", error))
                    return false;

                if (!readJsonBool(
                        crow.at("crow_intro_completed"), loaded.crow.crow_intro_completed,
                        "crow.crow_intro_completed", error))
                    return false;

                loaded.crow.issued_result.reset();

                if (crow.contains("issued_result"))
                {
                    const auto &issued = crow.at("issued_result");

                    if (!issued.is_null())
                    {
                        CrowEvaluationResult result;

                        if (!readEvaluationJson(issued, result, error))
                            return false;

                        loaded.crow.issued_result = std::move(result);
                    }
                }
            }
            else
            {
                // Compatibility defaults for saves without Crow data
                const int saved_day = loaded.day_night.days_passed;

                if (saved_day < 0)
                {
                    error = "Invalid day count";
                    return false;
                }

                // First weekly evaluation strictly after the saved day
                const long long next_day = ((static_cast<long long>(saved_day) + 1) / 7 + 1) * 7 - 1;

                if (next_day > std::numeric_limits<int>::max())
                {
                    error = "Day count is too large for Crow scheduling";
                    return false;
                }

                loaded.crow = CrowSaveData{};
                loaded.crow.next_weekly_crow_day = static_cast<int>(next_day);
                loaded.crow.pending_weekly_crow_day.reset();
                loaded.crow.weekly_crow_retry_day = 0;
                loaded.crow.last_completed_weekly_crow_day.reset();
                loaded.crow.crow_intro_completed = true;
            }

            // Tutorial Progress Load
            if (root.contains("tutorial_progress"))
            {
                const auto &tutorial_progress = root.at("tutorial_progress");
                if (!tutorial_progress.is_object())
                {
                    error = "Expected object: tutorial_progress";
                    return false;
                }

                if (!readJsonBool(tutorial_progress.at("rain_tutorial"), loaded.tutorial_progress.rain_tutorial,
                                  "tutorial_progress.rain_tutorial", error))
                    return false;
                if (!readJsonBool(tutorial_progress.at("wind_tutorial"), loaded.tutorial_progress.wind_tutorial,
                                  "tutorial_progress.wind_tutorial", error))
                    return false;
                if (!readJsonBool(tutorial_progress.at("snow_tutorial"), loaded.tutorial_progress.snow_tutorial,
                                  "tutorial_progress.snow_tutorial", error))
                    return false;
                if (!readJsonBool(tutorial_progress.at("heatwave_tutorial"), loaded.tutorial_progress.heatwave_tutorial,
                                  "tutorial_progress.heatwave_tutorial", error))
                    return false;
                if (!readJsonBool(tutorial_progress.at("lightning_tutorial"), loaded.tutorial_progress.lightning_tutorial,
                                  "tutorial_progress.lightning_tutorial", error))
                    return false;
                if (tutorial_progress.contains("night_tutorial") && !readJsonBool(tutorial_progress.at("night_tutorial"), loaded.tutorial_progress.night_tutorial,
                            "tutorial_progress.night_tutorial", error))
                return false;
            }

            // Potion In-Flight Load
            if (root.contains("potion_flight") && !root.at("potion_flight").is_null())
            {
                const auto &value = root.at("potion_flight");

                if (!value.is_object())
                {
                    error = "Expected object: potion_flight";
                    return false;
                }

                PotionFlightSaveData potion;

                if (!readJsonTile(value.at("target_tile"), potion.target_tile, "potion_flight.target_tile", error) ||
                    !readJsonPosition(value.at("start_pos"), potion.start_pos, "potion_flight.start_pos", error) ||
                    !readJsonPosition(value.at("velocity"), potion.velocity, "potion_flight.velocity", error) ||
                    !readJsonFloat(value.at("elapsed_seconds"), potion.elapsed_seconds, "potion_flight.elapsed_seconds", error) ||
                    !readJsonPosition(value.at("wind_offset"), potion.wind_offset, "potion_flight.wind_offset", error) ||
                    !readJsonBool(value.at("destroys_obstacles"), potion.destroys_obstacles, "potion_flight.destroys_obstacles", error) ||
                    !readJsonBool(value.at("destroys_flowers"), potion.destroys_flowers, "potion_flight.destroys_flowers", error) ||
                    !readJsonBool(value.at("splatters"), potion.splatters, "potion_flight.splatters", error))
                    return false;

                const std::string element_name = value.at("target_element").get<std::string>();
                bool found_element = false;

                for (Element element : {Element::NEUTRAL, Element::FIRE, Element::ICE, Element::WATER, Element::LIGHTNING})
                {
                    if (element_name == elementName(element))
                    {
                        potion.target_element = element;
                        found_element = true;
                        break;
                    }
                }

                if (!found_element)
                {
                    error = "Unknown potion flight element: " + element_name;
                    return false;
                }

                loaded.potion_flight = potion;
            }

            // Version 1 : Held Object Legacy
            if (root.contains("held_object"))
            {
                const auto &held = root.at("held_object");

                if (!held.is_object())
                {
                    error = "Expected object: held_object";
                    return false;
                }

                const std::string kind = held.at("kind").get<std::string>();
                bool small = false;

                if (held.contains("small") && !readJsonBool(held.at("small"), small, "held_object.small", error))
                    return false;

                if (kind == "Rock")
                    loaded.world_objects.rocks.push_back({loaded.player.position, small});
                else if (kind == "Mushroom")
                    loaded.world_objects.mushrooms.push_back(loaded.player.position);
                else if (kind == "Branch")
                    loaded.world_objects.branches.push_back(loaded.player.position);
                else if (kind != "None" && kind != "Seed" && kind != "Potion")
                {
                    error = "Invalid legacy held object kind";
                    return false;
                }

                // Legacy seed/potion representations were already backed by inventory
            }

            // Normalize after parsing and applying compatibility defaults
            loaded.version = CURRENT_SAVE_VERSION;

            // Loaded data Validity Check
            if (!validateSaveData(loaded, error))
                return false;

            // Persist the generated ID before this game can produce history
            if (needs_run_id)
            {
                // Close the source file before replacing it on Windows
                file.close();

                std::string migration_error;

                if (!saveGame(loaded, path, migration_error))
                {
                    error = "Could not persist run_id migration: " + migration_error;
                    return false;
                }
            }

            out_data = std::move(loaded);
            return true;
        }
        catch (const std::exception &exception)
        {
            error = exception.what();
            return false;
        }
    }
}
