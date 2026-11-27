#pragma once

#include "common.hpp"
#include "save_data.hpp"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <string>

namespace SaveSystem
{
    const int CURRENT_SAVE_VERSION = 2;
    const int CURRENT_SCORE_VERSION = 2;

    std::string generateRunId();

    void printScoreData(const ScoreSaveData& data);
    bool validateScoreData(const ScoreSaveData& data, std::string& error);
    bool saveScore(ScoreSaveData& data, const std::string& path, std::string& error);
    bool loadScore(std::vector<ScoreSaveData>& out_data, const std::string& path, std::string& error);

    nlohmann::json makeEvaluationJson(const CrowEvaluationResult& data);
    bool readEvaluationJson(const nlohmann::json& value, CrowEvaluationResult& out, std::string& error);
    bool validateEvaluation(const CrowEvaluationResult& data, std::string& error);

    const char* itemTypeName(ItemType type);
    const char* elementName(Element element);
    const char* eaterStateName(EaterState state);
    const char* creatorStateName(CreatorState state);
    const char* flowerTextureName(TEXTURE_ASSET_ID texture);
    const char* growthStageName(GrowthStage stage);
    const char* materialTypeName(MaterialType type);

    void printSaveData(const GameSaveData& data);

    nlohmann::json makePathJson(const PathSaveData& path);
    nlohmann::json makeSaveJson(const GameSaveData& data);

    bool validatePosition(const glm::vec2& position, const char* field, std::string& error);
    bool validatePositions(const std::vector<glm::vec2>& positions, const char* field, std::string& error);
    bool validateGrassTiles(const std::vector<GrassTileSaveData>& tiles, std::string& error);
    bool validatePath(const PathSaveData& path, int grid_width, int grid_height, std::string& error);
    bool validateUnitValue(float value, const char* field, std::string& error);
    bool validateMemory(const std::vector<float>& values, std::size_t expected_size, const char* field, std::string& error);
    bool validateAI(const AISaveData& ai, std::string& error);
    bool validateFlowers(const GameSaveData& data, std::string& error);
    bool validateTorches(const std::vector<TorchSaveData>& torches,std::string& error);
    bool validateMaterials(const GameSaveData& data, std::string& error);
    bool validateCrow(const GameSaveData& data, std::string& error);
    bool validatePotionFlight(const GameSaveData& data, std::string& error);
    
    bool validateSaveData(const GameSaveData& data, std::string& error);

    bool saveGame(const GameSaveData& data, const std::filesystem::path& path, std::string& error);

    bool readJsonInt(const nlohmann::json& value, int& out, const char* field, std::string& error);
    bool readJsonFloat(const nlohmann::json& value, float& out, const char* field, std::string& error);
    bool readJsonPosition(const nlohmann::json& value, glm::vec2& out, const char* field, std::string& error);
    bool readJsonPositions(const nlohmann::json& values, std::vector<glm::vec2>& out, const char* field, std::string& error);
    bool readJsonBool(const nlohmann::json& value, bool& out, const char* field, std::string& error);
    bool readJsonTile(const nlohmann::json& value, glm::ivec2& out, const char* field, std::string& error);
    bool readJsonPath(const nlohmann::json& value, PathSaveData& out, const char* field, std::string& error);
    bool readJsonFloatArray(const nlohmann::json& value, std::vector<float>& out, const char* field, std::string& error);
    bool readJsonOptionalInt(const nlohmann::json& value, std::optional<int>& out, const char* field, std::string& error);
    
    bool readSavedRunId(const std::filesystem::path& path, std::string& out_run_id, std::string& error);

    bool loadGame(GameSaveData &out_data, const std::filesystem::path &path, std::string &error);
}

