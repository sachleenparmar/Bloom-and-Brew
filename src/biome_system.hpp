#pragma once

#include "common.hpp"
#include "components.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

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
    ivec2 corner; // (0 = left, 1 = right), (0 = top, 1 = bottom)
    vec3 ground_colour;
    vec3 ambient_tint;
};

inline const BiomeDef &get_biome_def(Biome biome)
{
    static const BiomeDef defs[(int)Biome::COUNT] = {
        {"Garden", {0, 0}, {1.f, 1.f, 1.f}, {1.f, 1.f, 1.f}},
        {"Space", {1, 1}, {17 / 255.f, 12 / 255.f, 69 / 255.f}, {0.75f, 0.75f, 1.f}},//yellow light
        {"Crystal Caves", {0, 0}, {222 / 255.f, 194 / 255.0f, 1.f}, {0.9f, 0.8f, 1.f}},//white light
        {"Underwater", {1, 0}, {92 / 255.f, 191 / 255.f, 237 / 255.f}, {0.55f, 0.85f, 1.f}},//blue light
        {"Fairy Grove", {0, 1}, {252 / 255.f, 172 / 255.f, 238 / 255.f}, {1.f, 0.8f, 0.95f}},//red light
    };
    return defs[(int)biome];
}

// Shapes follow https://www.redblobgames.com/maps/terrain-from-noise/ :
// layered value noise (octaves) pushes the edge of a distance-from-corner shape in and out.
const float BIOME_RADIUS_TILES = 42.f;
                                       // while the four together are only ~36% of the map (the garden stays the biggest part)
const float BIOME_EDGE_NOISE = 0.6f; // how far the noise can move the edge (fraction of the radius)
const float BIOME_CORE = 0.6f;       // always part of the biome, so the creator always has somewhere to stand

struct BiomeMap
{
    uint32_t seed = 0;
    std::array<uint8_t, garden_rows * garden_columns> tiles = {};
    std::array<std::vector<ivec2>, (int)Biome::COUNT> tile_lists; // (column, row)
    std::array<vec2, (int)Biome::COUNT> lock_pos = {};             // world position of each biome's padlock
};

const vec2 BIOME_LOCK_SIZE = {35.f, 67.5f}; // padlock art is 14x27

inline BiomeMap &biome_map()
{
    static BiomeMap map;
    return map;
}

inline Biome biome_at_tile(int row, int column)
{
    if (row < 0 || row >= garden_rows || column < 0 || column >= garden_columns)
        return Biome::GARDEN;
    return (Biome)biome_map().tiles[row * garden_columns + column];
}

inline Biome biome_at(vec2 world_pos)
{
    const vec2 local = (world_pos - world_bounds.min) / ground_tile_size;
    return biome_at_tile((int)std::floor(local.y), (int)std::floor(local.x));
}

inline float biome_hash(int x, int y, uint32_t seed)
{
    uint32_t h = seed + (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xffffffu) / (float)0xffffffu;
}

inline float biome_value_noise(float x, float y, uint32_t seed)
{
    const int ix = (int)std::floor(x), iy = (int)std::floor(y);
    float fx = x - ix, fy = y - iy;
    fx = fx * fx * (3.f - 2.f * fx);
    fy = fy * fy * (3.f - 2.f * fy);
    const float top = biome_hash(ix, iy, seed) + (biome_hash(ix + 1, iy, seed) - biome_hash(ix, iy, seed)) * fx;
    const float bottom = biome_hash(ix, iy + 1, seed) + (biome_hash(ix + 1, iy + 1, seed) - biome_hash(ix, iy + 1, seed)) * fx;
    return top + (bottom - top) * fy;
}

// 0..1, three octaves like the article's 1 + 1/2 + 1/4 mix
inline float biome_fbm(float x, float y, uint32_t seed)
{
    float sum = 0.f, amp = 1.f, freq = 1.f, total = 0.f;
    for (int o = 0; o < 2; o++)
    {
        sum += amp * biome_value_noise(x * freq + o * 17.37f, y * freq + o * 31.71f, seed + o * 1013u);
        total += amp;
        amp *= 0.5f;
        freq *= 2.f;
    }
    return sum / total;
}

// how far (column, row) is from the biome's corner, 1 = BIOME_RADIUS_TILES; half diagonal so edges sit on an angle
inline float biome_corner_distance(Biome biome, int row, int column)
{
    const BiomeDef &d = get_biome_def(biome);
    const float dx = d.corner.x ? garden_columns - column - 0.5f : column + 0.5f;
    const float dy = d.corner.y ? garden_rows - row - 0.5f : row + 0.5f;
    const float round_dist = std::sqrt(dx * dx + dy * dy);
    const float diagonal_dist = (dx + dy) / std::sqrt(2.f);
    return (0.5f * round_dist + 0.5f * diagonal_dist) / BIOME_RADIUS_TILES;
}

inline void generate_biome_map(uint32_t seed)
{
    BiomeMap &map = biome_map();
    map.seed = seed;
    map.tiles.fill((uint8_t)Biome::GARDEN);

    for (int b = 1; b < (int)Biome::COUNT; b++)
    {
        const uint32_t biome_seed = seed * 7919u + b * 104729u;
        for (int row = 0; row < garden_rows; row++)
            for (int col = 0; col < garden_columns; col++)
            {
                const float d = biome_corner_distance((Biome)b, row, col);
                const float e = biome_fbm(col / 8.f, row / 8.f, biome_seed);
                if (d < BIOME_CORE || d < 1.f + (e - 0.5f) * BIOME_EDGE_NOISE)
                    map.tiles[row * garden_columns + col] = (uint8_t)b;
            }
    }
    //each tile becomes whatever most of its 8 neighbours are (so it doesnt look blocky, old game dev trick)
    for (int pass = 0; pass < 2; pass++)
    {
        const auto before = map.tiles; 
        for (int row = 0; row < garden_rows; row++)
            for (int col = 0; col < garden_columns; col++)
            {
                int counts[(int)Biome::COUNT] = {};
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++)
                    {
                        if (dx == 0 && dy == 0)
                            continue;
                        const int r = std::clamp(row + dy, 0, garden_rows - 1);
                        const int c = std::clamp(col + dx, 0, garden_columns - 1);
                        counts[before[r * garden_columns + c]]++;
                    }
                for (int b = 0; b < (int)Biome::COUNT; b++)
                    if (counts[b] >= 5) 
                        map.tiles[row * garden_columns + col] = (uint8_t)b;
            }
    }

    // flood fills: drop biome islands cut off from their corner, fill garden holes trapped inside a biome
    auto flood = [&](int start_row, int start_col, uint8_t value, std::vector<bool> &seen)
    {
        std::vector<ivec2> stack = {{start_col, start_row}};
        while (!stack.empty())
        {
            const ivec2 t = stack.back();
            stack.pop_back();
            if (t.x < 0 || t.y < 0 || t.x >= garden_columns || t.y >= garden_rows)
                continue;
            const int i = t.y * garden_columns + t.x;
            if (seen[i] || map.tiles[i] != value)
                continue;
            seen[i] = true;
            stack.push_back({t.x + 1, t.y});
            stack.push_back({t.x - 1, t.y});
            stack.push_back({t.x, t.y + 1});
            stack.push_back({t.x, t.y - 1});
        }
    };

    std::vector<bool> connected(map.tiles.size(), false);
    for (int b = 1; b < (int)Biome::COUNT; b++)
    {
        const BiomeDef &d = get_biome_def((Biome)b);
        flood(d.corner.y ? garden_rows - 1 : 0, d.corner.x ? garden_columns - 1 : 0, (uint8_t)b, connected);
    }
    flood(garden_rows / 2, garden_columns / 2, (uint8_t)Biome::GARDEN, connected);

    for (int row = 0; row < garden_rows; row++)
        for (int col = 0; col < garden_columns; col++)
        {
            const int i = row * garden_columns + col;
            if (connected[i])
                continue;
            if (map.tiles[i] == (uint8_t)Biome::GARDEN)
            {
                const int right = col >= garden_columns / 2, bottom = row >= garden_rows / 2;
                for (int b = 1; b < (int)Biome::COUNT; b++)
                    if (get_biome_def((Biome)b).corner == ivec2(right, bottom))
                        map.tiles[i] = (uint8_t)b;
            }
            else
                map.tiles[i] = (uint8_t)Biome::GARDEN;
        }

    for (std::vector<ivec2> &list : map.tile_lists)
        list.clear();
    for (int row = 0; row < garden_rows; row++)
        for (int col = 0; col < garden_columns; col++)
            map.tile_lists[map.tiles[row * garden_columns + col]].push_back({col, row});

    // padlock sits on the corner-to-centre diagonal, two tiles in from the garden edge
    for (int b = 1; b < (int)Biome::COUNT; b++)
    {
        const BiomeDef &d = get_biome_def((Biome)b);
        auto diagonal_tile = [&](int k)
        { return ivec2(d.corner.x ? garden_columns - 1 - k : k, d.corner.y ? garden_rows - 1 - k : k); };
        int last = 0;
        while (biome_at_tile(diagonal_tile(last + 1).y, diagonal_tile(last + 1).x) == (Biome)b)
            last++;
        map.lock_pos[b] = world_bounds.min + (vec2(diagonal_tile(std::max(0, last - 2))) + 0.5f) * ground_tile_size;
    }
}

inline vec2 biome_center(Biome biome)
{
    if (biome == Biome::GARDEN)
        return (world_bounds.min + world_bounds.max) * 0.5f;
    const BiomeDef &d = get_biome_def(biome);
    const int column = d.corner.x ? garden_columns - 8 : 7;
    const int row = d.corner.y ? garden_rows - 8 : 7;
    return world_bounds.min + vec2(column + 0.5f, row + 0.5f) * ground_tile_size;
}

// how much of a biome surrounds a world position (0..1), blended the same way as the biome map texture the ground uses
inline float biome_weight_at(vec2 p, Biome biome)
{
    const vec2 local = (p - world_bounds.min) / ground_tile_size - 0.5f;
    const ivec2 base = ivec2(glm::floor(local));
    const vec2 f = local - vec2(base);
    float corner[2][2];
    for (int y = 0; y < 2; y++)
        for (int x = 0; x < 2; x++)
        {
            int hits = 0;
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++)
                    hits += biome_at_tile(std::clamp(base.y + y + dy, 0, garden_rows - 1),
                                          std::clamp(base.x + x + dx, 0, garden_columns - 1)) == biome;
            corner[y][x] = hits / 9.f;
        }
    const float top = corner[0][0] + (corner[0][1] - corner[0][0]) * f.x;
    const float bottom = corner[1][0] + (corner[1][1] - corner[1][0]) * f.x;
    return glm::smoothstep(0.f, 1.f, top + (bottom - top) * f.y);
}

//colour to multiply onto a sprite at this position
inline vec3 biome_ambient_tint(vec2 p)
{
    vec3 tint(1.f);
    for (int i = 1; i < (int)Biome::COUNT; i++)
        tint = glm::mix(tint, get_biome_def((Biome)i).ambient_tint, biome_weight_at(p, (Biome)i));
    return tint;
}

const int BIOME_UNLOCK_SEEDS = 150;

struct BiomeUnlockCost
{
    ItemType seed;
    int amount;
    const char *seed_name;
    vec3 colour;
};

inline BiomeUnlockCost get_biome_unlock_cost(Biome biome)
{
    switch (biome)
    {
    case Biome::UNDERWATER:
        return {ItemType::SEED_1, BIOME_UNLOCK_SEEDS, "blue", {0.45f, 0.7f, 1.f}};
    case Biome::FAIRY:
        return {ItemType::SEED_2, BIOME_UNLOCK_SEEDS, "red", {1.f, 0.45f, 0.45f}};
    case Biome::SPACE:
        return {ItemType::SEED_3, BIOME_UNLOCK_SEEDS, "yellow", {1.f, 0.9f, 0.35f}};
    case Biome::CRYSTAL:
        return {ItemType::SEED_4, BIOME_UNLOCK_SEEDS, "white", {1.f, 1.f, 1.f}};
    default:
        return {ItemType::SEED_1, 0, "", {1.f, 1.f, 1.f}};
    }
}
