#include "world_init.hpp"
#include "tiny_ecs_registry.hpp"

// Entity createSalmon(RenderSystem* renderer, vec2 pos)
// {
// 	auto entity = Entity();

// 	// Store a reference to the potentially re-used mesh object
// 	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SALMON);
// 	registry.meshPtrs.emplace(entity, &mesh);

// 	// Setting initial motion values
// 	Motion& motion = registry.motions.emplace(entity);
// 	motion.position = pos;
// 	motion.angle = 0.f;
// 	motion.velocity = { 0.f, 0.f };
// 	motion.scale = mesh.original_size * 300.f;
// 	motion.scale.y *= -1; // point front to the right

// 	// create an empty Salmon component for our character
// 	registry.players.emplace(entity);
// 	registry.renderRequests.insert(
// 		entity,
// 		{ TEXTURE_ASSET_ID::TEXTURE_COUNT, // TEXTURE_COUNT indicates that no texture is needed
// 			EFFECT_ASSET_ID::SALMON,
// 			GEOMETRY_BUFFER_ID::SALMON });

// 	return entity;
// }

// Entity createFish(RenderSystem* renderer, vec2 position)
// {
// 	// Reserve en entity
// 	auto entity = Entity();

// 	// Store a reference to the potentially re-used mesh object
// 	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
// 	registry.meshPtrs.emplace(entity, &mesh);

// 	// Initialize the position, scale, and physics components
// 	auto& motion = registry.motions.emplace(entity);
// 	motion.angle = 0.f;
// 	motion.velocity = { 0, 50 };
// 	motion.position = position;

// 	// Setting initial values, scale is negative to make it face the opposite way
// 	motion.scale = vec2({ -FISH_BB_WIDTH, FISH_BB_HEIGHT });

// 	// Create an (empty) Bug component to be able to refer to all bug
// 	registry.eatables.emplace(entity);
// 	registry.renderRequests.insert(
// 		entity,
// 		{
// 			TEXTURE_ASSET_ID::FISH,
// 			EFFECT_ASSET_ID::TEXTURED,
// 			GEOMETRY_BUFFER_ID::SPRITE
// 		});

// 	return entity;
// }

// Entity createEel(RenderSystem* renderer, vec2 position)
// {
// 	auto entity = Entity();

// 	// Store a reference to the potentially re-used mesh object (the value is stored in the resource cache)
// 	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
// 	registry.meshPtrs.emplace(entity, &mesh);

// 	// Initialize the motion
// 	auto& motion = registry.motions.emplace(entity);
// 	motion.angle = 0.f;
// 	motion.velocity = { 0, 100.f };
// 	motion.position = position;

// 	// Setting initial values, scale is negative to make it face the opposite way
// 	motion.scale = vec2({ -EEL_BB_WIDTH, EEL_BB_HEIGHT });

// 	// create an empty Eel component to be able to refer to all eels
// 	registry.deadlys.emplace(entity);
// 	registry.renderRequests.insert(
// 		entity,
// 		{
// 			TEXTURE_ASSET_ID::EEL,
// 			EFFECT_ASSET_ID::TEXTURED,
// 			GEOMETRY_BUFFER_ID::SPRITE
// 		});

// 	return entity;
// }

Entity createLine(vec2 position, vec2 scale)
{
	Entity entity = Entity();

	// Store a reference to the potentially re-used mesh object (the value is stored in the resource cache)
	registry.renderRequests.insert(
		entity, {
			TEXTURE_ASSET_ID::TEXTURE_COUNT,
			EFFECT_ASSET_ID::EGG,
			GEOMETRY_BUFFER_ID::DEBUG_LINE
		});

	// Create motion
	Motion& motion = registry.motions.emplace(entity);
	motion.angle = 0.f;
	motion.velocity = { 0, 0 };
	motion.position = position;
	motion.scale = scale;

	registry.debugComponents.emplace(entity);
	return entity;
}

// Entity createEgg(vec2 pos, vec2 size)
// {
// 	auto entity = Entity();

// 	// Setting initial motion values
// 	Motion& motion = registry.motions.emplace(entity);
// 	motion.position = pos;
// 	motion.angle = 0.f;
// 	motion.velocity = { 0.f, 0.f };
// 	motion.scale = size;

// 	// create an empty component for our eggs
// 	registry.deadlys.emplace(entity);
// 	registry.renderRequests.insert(
// 		entity, {
// 			TEXTURE_ASSET_ID::TEXTURE_COUNT, // TEXTURE_COUNT indicates that no txture is needed
// 			EFFECT_ASSET_ID::EGG,
// 			GEOMETRY_BUFFER_ID::EGG
// 		});

// 	return entity;
// }

Entity createGrassTile(vec2 position)
{
    Entity entity = Entity();
    Motion& motion = registry.motions.emplace(entity);
    motion.position = position;
    motion.scale = vec2(ground_tile_size);

    registry.grassTiles.emplace(entity);
    registry.renderRequests.insert(entity, {
        TEXTURE_ASSET_ID::GRASS,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE,
        RenderLayer::BACKGROUND
    });
    return entity;
}

Entity createSoilTile(vec2 position, int row, int column)
{
    Entity entity = Entity();
    Motion& motion = registry.motions.emplace(entity);
    motion.position = position;
    motion.scale = vec2(ground_tile_size);

    registry.soilTiles.insert(entity, {row, column, Element::NEUTRAL});
    registry.renderRequests.insert(entity, {
        TEXTURE_ASSET_ID::SOIL,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE,
        RenderLayer::GROUND
    });
    return entity;
}

void createGarden()
{
    vec2 soil_origin = {
        (window_width_px - garden_columns * ground_tile_size) / 2.f,
        (window_height_px - garden_rows * ground_tile_size) / 2.f
    };
    for (float y = 0.f; y < window_height_px; y += ground_tile_size) {
        for (float x = 0.f; x < window_width_px; x += ground_tile_size) {
            createGrassTile({x + ground_tile_size / 2.f,
                             y + ground_tile_size / 2.f});
        }
    }

    for (int row = 0; row < garden_rows; ++row) {
        for (int column = 0; column < garden_columns; ++column) {
            vec2 position = soil_origin + vec2(
                (column + 0.5f) * ground_tile_size,
                (row + 0.5f) * ground_tile_size
            );
            createSoilTile(position, row, column);
        }
    }
}

/* Potion System */
Entity createPotion(vec2 spawn_position)
{
    Entity entity = Entity();
    Motion& motion = registry.motions.emplace(entity);
    motion.position = spawn_position;
    Potion& potion = registry.potions.emplace(entity);
    potion.is_flying = false;

    return entity;
}
