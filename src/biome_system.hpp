#pragma once

#include "common.hpp"
#include "components.hpp"
#include <cmath>

enum class Biome
{
    GARDEN,
    SPACE,
    CRYSTAL,
    UNDERWATER,
    FAIRY,
    COUNT
};

struct BiomeDef
{
    const char *name;
    ivec2 min_tile;   // (column, row) of the top-left tile
    ivec2 size_tiles; // (columns, rows)
    vec3 ground_colour;
    vec3 ambient_tint;
};

const int BIOME_SIZE_TILES = 16;

inline const BiomeDef &get_biome_def(Biome biome)
{
    static const BiomeDef defs[(int)Biome::COUNT] = {
        {"Garden", {0, 0}, {0, 0}, {1.f, 1.f, 1.f}, {1.f, 1.f, 1.f}},
        {"Space", {0, 0}, {BIOME_SIZE_TILES, BIOME_SIZE_TILES}, {17 / 255.f, 12 / 255.f, 69 / 255.f}, {0.75f, 0.75f, 1.f}},
        {"Crystal Caves", {garden_columns - BIOME_SIZE_TILES, 0}, {BIOME_SIZE_TILES, BIOME_SIZE_TILES}, {222 / 255.f, 194 / 255.0f, 1.f}, {0.9f, 0.8f, 1.f}},
        {"Underwater", {0, garden_rows - BIOME_SIZE_TILES}, {BIOME_SIZE_TILES, BIOME_SIZE_TILES}, {92 / 255.f, 191 / 255.f, 237 / 255.f}, {0.55f, 0.85f, 1.f}},
        {"Fairy Grove", {garden_columns - BIOME_SIZE_TILES, garden_rows - BIOME_SIZE_TILES}, {BIOME_SIZE_TILES, BIOME_SIZE_TILES}, {252 / 255.f, 172 / 255.f, 238 / 255.f}, {1.f, 0.8f, 0.95f}},
    };
    return defs[(int)biome];
}

inline Biome biome_at_tile(int row, int column)
{
    for (int i = 1; i < (int)Biome::COUNT; i++)
    {
        const BiomeDef &d = get_biome_def((Biome)i);
        if (column >= d.min_tile.x && column < d.min_tile.x + d.size_tiles.x &&
            row >= d.min_tile.y && row < d.min_tile.y + d.size_tiles.y)
            return (Biome)i;
    }
    return Biome::GARDEN;
}

inline Biome biome_at(vec2 world_pos)
{
    const vec2 local = (world_pos - world_bounds.min) / ground_tile_size;
    return biome_at_tile((int)std::floor(local.y), (int)std::floor(local.x));
}

inline vec2 biome_center(Biome biome)
{
    if (biome == Biome::GARDEN)
        return (world_bounds.min + world_bounds.max) * 0.5f;
    const BiomeDef &d = get_biome_def(biome);
    return world_bounds.min + (vec2(d.min_tile) + vec2(d.size_tiles) * 0.5f) * ground_tile_size;
}

inline float biome_edge_dist(vec2 p, Biome biome)
{
    const BiomeDef &d = get_biome_def(biome);
    const vec2 lo = world_bounds.min + vec2(d.min_tile) * ground_tile_size;
    const vec2 hi = lo + vec2(d.size_tiles) * ground_tile_size;
    const vec2 q = glm::abs(p - (lo + hi) * 0.5f) - (hi - lo) * 0.5f;
    return glm::length(glm::max(q, vec2(0.f))) + std::min(std::max(q.x, q.y), 0.f);
}

//colour to multiply onto a sprite at this position
inline vec3 biome_ambient_tint(vec2 p)
{
    const float BLEND = 1.5f * ground_tile_size; 
    vec3 tint(1.f);
    for (int i = 1; i < (int)Biome::COUNT; i++)
    {
        const float w = 1.f - glm::smoothstep(-BLEND, BLEND, biome_edge_dist(p, (Biome)i));
        tint = glm::mix(tint, get_biome_def((Biome)i).ambient_tint, w);
    }
    return tint;
}