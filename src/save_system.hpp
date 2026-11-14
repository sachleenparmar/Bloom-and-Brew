#pragma once

#include "common.hpp"
#include "save_data.hpp"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <string>

namespace SaveSystem
{
    const int CURRENT_SAVE_VERSION = 1;

    const char* itemTypeName(ItemType type);
    const char* heldObjectKindName(HeldObjectKind kind);
    const char* elementName(Element element);

    void printSaveData(const GameSaveData& data);

    nlohmann::json makeSaveJson(const GameSaveData& data);

    bool validatePosition(const glm::vec2& position, const char* field, std::string& error);
    bool validatePositions(const std::vector<glm::vec2>& positions, const char* field, std::string& error);
    bool validateSaveData(const GameSaveData& data, std::string& error);
    bool validateGrassTiles(const std::vector<GrassTileSaveData>& tiles, std::string& error);

    bool saveGame(const GameSaveData& data, const std::filesystem::path& path, std::string& error);

    bool readJsonInt(const nlohmann::json& value, int& out, const char* field, std::string& error);
    bool readJsonFloat(const nlohmann::json& value, float& out, const char* field, std::string& error);
    bool readJsonPosition(const nlohmann::json& value, glm::vec2& out, const char* field, std::string& error);
    bool readJsonPositions(const nlohmann::json& values, std::vector<glm::vec2>& out, const char* field, std::string& error);

    bool loadGame(GameSaveData& out_data, const std::filesystem::path& path, std::string& error);
}

