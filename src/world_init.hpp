#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"
#include "render_system.hpp"

// These are hardcoded to the dimensions of the entity texture
// BB = bounding box
const float PLAYER_BB_WIDTH = 70.f;
const float PLAYER_BB_HEIGHT = 220.f;
const float FLOWER_BB_WIDTH = 46.f;
const float FLOWER_BB_HEIGHT = 75.f;
const float POTION_BB_WIDTH = 44.f;
const float POTION_BB_HEIGHT = 64.f;
const float ROCK_BB_WIDTH = 110.f;
const float ROCK_BB_HEIGHT = 120.f;
const float PLANT_EATER_BB_HEIGHT = 48.0f;
const float PLANT_EATER_BB_WIDTH = 48.0f;

// the player
Entity createPlayer(RenderSystem *renderer, vec2 pos);

// the flowers
Entity createFlower(RenderSystem *renderer, vec2 pos, TEXTURE_ASSET_ID texture);

// the sprouts
Entity createSprout(RenderSystem *renderer, vec2 pos, TEXTURE_ASSET_ID sprout_texture, TEXTURE_ASSET_ID mature_texture);

// the rocks
Entity createRock(RenderSystem *renderer, vec2 pos);

// the seed bag
Entity createSeedBag(RenderSystem *renderer, vec2 pos);

Entity createSprite(RenderSystem *renderer, vec2 pos, vec2 size, TEXTURE_ASSET_ID texture, RENDER_LAYER layer);

// a red line for debugging purposes
Entity createLine(vec2 position, vec2 size);

Entity createRainDrop(vec2 pos, vec2 velocity, vec2 size);

// how big the garden (plantable area)
const int garden_rows = 10;
const int garden_columns = 10;
const float ground_tile_size = 48.f;

// create a grass tile
Entity createGrassTile(vec2 position);

// create a soil tile
Entity createSoilTile(vec2 position, int row, int column);
void createGarden();

/* Potion System */
// Create a potion
Entity createPotion(RenderSystem *renderer, vec2 pos, TEXTURE_ASSET_ID texture);
Entity createPreviewDot(vec2 dot_scale, float time_fraction);

/* AI System */
// Create a Plant Eater
Entity createPlantEater(RenderSystem *renderer, vec2 pos);