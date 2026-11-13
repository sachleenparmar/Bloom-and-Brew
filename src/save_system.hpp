#pragma once

#include "common.hpp"
#include "save_data.hpp"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <string>

namespace SaveSystem
{
    const char* itemTypeName(ItemType type);
    const char* heldObjectKindName(HeldObjectKind kind);
    void printSaveData(const GameSaveData& data);

    nlohmann::json makeSaveJson(const GameSaveData& data);
    bool validateSaveData(const GameSaveData& data, std::string& error);

    bool saveGame(const GameSaveData& data, const std::filesystem::path& path, std::string& error);
    bool loadGame(GameSaveData& data, const std::filesystem::path& out_path, std::string& error);
}

