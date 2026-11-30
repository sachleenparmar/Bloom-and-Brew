#include "tiny_ecs_registry.hpp"
#include "potion_system.hpp"
#include "world_init.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>

// ---- Rain splatter tuning ----
// In the rain the splash keeps its plus shape, but each of the 4 arms may slip by one tile.
const float SPLATTER_SLIP_CHANCE = 0.5f; // chance each arm slips (0 = normal plus, 1 = every arm slips)

void PotionSystem::init(RenderSystem *renderer_arg, ScoreSystem *score_system_arg)
{
	this->renderer = renderer_arg;
	this->score_system = score_system_arg;
}

bool PotionSystem::step(float elapsed_ms_since_last_update)
{
    auto& potions_registry = registry.potions;
    bool nav_changed = false; // Not used after removing repellant, keeping in case it becomes useful

    for (int i = (int) potions_registry.components.size()-1; i>=0; --i){
        Potion& potion = potions_registry.components[i];
        Entity& potion_entity = potions_registry.entities[i];

        Motion& motion = registry.motions.get(potion_entity);

        // Update potions that are currently in flight
        if (potion.is_flying){
            // Accumulate elapsed flight time in seconds
            potion.elapsed_seconds += elapsed_ms_since_last_update/1000;

            // Clamp elapsed time to the flight duration
            if (potion.elapsed_seconds >= FLIGHT_DURATION_SECONDS){
                potion.elapsed_seconds = FLIGHT_DURATION_SECONDS;
            }

            // Calculate ground position and height above the ground
            TrajectoryPoint potion_trajectory = calculate_trajectory_point(potion.start_pos, motion.velocity, potion.elapsed_seconds);

            // wind pushes the potion sideways more and more as it flies, so its path curves downwind
            const float flight_progress = potion.elapsed_seconds / FLIGHT_DURATION_SECONDS;
            motion.position = potion_trajectory.position + potion.wind_offset * flight_progress * flight_progress;
            registry.heights.get(potion_entity).h = potion_trajectory.height;

            // /* Debug log: Print elapsed flight time, ground position, and height */
            // std::cout << "Potion Flying: { Elapsed Time: " << potion.elapsed_seconds
            //     << " s / Ground Position: (" << motion.position.x << ", " << motion.position.y
            //     << ") / Height: " << potion.height << " }" << std::endl;

            // End flight and reset velocity and height upon landing
            if (potion.elapsed_seconds >= FLIGHT_DURATION_SECONDS){
                potion.is_flying = false;
                motion.velocity = vec2(0, 0);
                registry.heights.get(potion_entity).h = 0.f;
                potion.is_visible = false;

                //if (registry.grassTiles.has(potion.target_soil)){
                //    GrassTile& tile = registry.grassTiles.get(potion.target_soil);
                //    tile.element = potion.target_element;
                //}

                if (registry.grassTiles.has(potion.target_soil))
                {
                    const GrassTile& target = registry.grassTiles.get(potion.target_soil);

                    if (!potion.destroys_obstacles && !potion_splash_sounds.empty())
                    {
                        Mix_Chunk *splash = potion_splash_sounds[rand() % potion_splash_sounds.size()];
                        if (splash != nullptr)
                            Mix_PlayChannel(-1, splash, 0);
                    }
                    if (potion.destroys_flowers)
                    {
                        for (Entity flower : find_flowers_on_tile(target))
                            registry.remove_all_components_of(flower);
                    }
                    else
                    {
                        // in the rain the potion splatters: same centre tile, random tiles around it
                        std::vector<Entity> targets = potion.splatters ? find_splatter_soils(target)
                                                                       : find_target_soils(target);

                        // Destroy obstacles if the potion has the destroys_obstacles property set to true
                        if (potion.destroys_obstacles)
                        {
                            if (bomb_sound != nullptr)
                                Mix_PlayChannel(-1, bomb_sound, 0);

                            std::vector<Entity> obstacles_to_destroy = find_breakable_targets(targets);
                            for (Entity obstacle : obstacles_to_destroy)
                            {
                                const vec2 position = registry.motions.get(obstacle).position;
                                createMaterial(renderer, position, registry.breakables.get(obstacle).drop);
                                registry.remove_all_components_of(obstacle);
                            }
                            score_system->debris_broken += (int)obstacles_to_destroy.size();
                            nav_changed |= !obstacles_to_destroy.empty();
                        }
                        else
                        {
                            for (Entity e : targets)
                            {
                                GrassTile& tile = registry.grassTiles.get(e);
                                tile.element = potion.target_element;
                                tile.charge = TILE_CHARGE_MAX;
                            }
                        }
                    }
                } //FOR SPLASH

                /* Debug log: Print landing position, height, and flight status 
                std::cout << "Potion Landed: { Ground Position: (" << motion.position.x << ", " << motion.position.y
                    << ") / Height: " << potion.height
                    << " / Is Flying: " << std::boolalpha << potion.is_flying << " }" << std::endl;*/
            }
        }
    }
    return nav_changed;
}

std::vector<Entity> PotionSystem::find_target_soils(const GrassTile &target)
{
    std::vector<Entity> targets;

    for (Entity e : registry.grassTiles.entities)
    {
        GrassTile &tile = registry.grassTiles.get(e);

        int row_distance = abs(tile.row - target.row);
        int col_distance = abs(tile.column - target.column);

        if (row_distance + col_distance <= 1)
        {
            targets.push_back(e);
        }
    }

    return targets;
}

std::vector<Entity> PotionSystem::find_flowers_on_tile(const GrassTile &target)
{
    std::vector<Entity> flowers;
    for (Entity flower : registry.flowers.entities)
    {
        if (!registry.motions.has(flower))
            continue;

        const vec2 local = registry.motions.get(flower).position - world_bounds.min;
        if (local.x < 0.f || local.y < 0.f ||
            local.x >= garden_columns * ground_tile_size ||
            local.y >= garden_rows * ground_tile_size)
            continue;

        const int column = static_cast<int>(local.x / ground_tile_size);
        const int row = static_cast<int>(local.y / ground_tile_size);
        if (row == target.row && column == target.column)
            flowers.push_back(flower);
    }
    return flowers;
}

// The normal plus (centre + the 4 tiles next to it), except each arm has SPLATTER_SLIP_CHANCE
// to slip one tile: further out, or onto one of the two diagonals beside it.
// The centre tile is always hit.
std::vector<Entity> PotionSystem::find_splatter_soils(const GrassTile &target)
{
    // tiles within 2 of the centre, by offset from it
    std::map<std::pair<int, int>, Entity> nearby;
    for (Entity e : registry.grassTiles.entities)
    {
        const GrassTile &tile = registry.grassTiles.get(e);
        const int dr = tile.row - target.row;
        const int dc = tile.column - target.column;
        if (abs(dr) <= 2 && abs(dc) <= 2)
            nearby[{dr, dc}] = e;
    }

    std::vector<Entity> targets;
    auto add_tile = [&](int dr, int dc)
    {
        auto it = nearby.find({dr, dc});
        if (it == nearby.end())
            return;
        // two arms can slip onto the same diagonal: only splash it once
        for (Entity t : targets)
            if ((unsigned int)t == (unsigned int)it->second)
                return;
        targets.push_back(it->second);
    };

    add_tile(0, 0); // centre

    std::uniform_real_distribution<float> chance(0.f, 1.f);
    std::uniform_int_distribution<int> pick_slip(0, 2);
    const int ARMS[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}}; // up, down, left, right
    for (const auto &arm : ARMS)
    {
        int dr = arm[0];
        int dc = arm[1];
        if (chance(rng) < SPLATTER_SLIP_CHANCE)
        {
            const int side_r = arm[1]; // perpendicular to the arm
            const int side_c = arm[0];
            switch (pick_slip(rng))
            {
            case 0: dr += arm[0]; dc += arm[1]; break; // one tile further out
            case 1: dr += side_r; dc += side_c; break; // diagonal on one side
            case 2: dr -= side_r; dc -= side_c; break; // diagonal on the other side
            }
        }
        add_tile(dr, dc);
    }

    return targets;
}

std::vector<Entity> PotionSystem::find_breakable_targets(const std::vector<Entity> &tiles)
{
    std::vector<Entity> targets;
    for (Entity obstacle : registry.breakables.entities)
    {
        if (!registry.motions.has(obstacle) || !registry.colliders.has(obstacle))
            continue;

        const Motion &obstacle_motion = registry.motions.get(obstacle);
        const Collider &collider = registry.colliders.get(obstacle);
        const vec2 obstacle_center = obstacle_motion.position + collider.offset;
        const vec2 obstacle_half_size = collider.size * 0.5f;

        for (Entity tile_entity : tiles)
        {
            if (!registry.motions.has(tile_entity))
                continue;

            const vec2 tile_center = registry.motions.get(tile_entity).position;
            const vec2 tile_half_size = vec2(ground_tile_size * 0.5f);
            if (std::abs(obstacle_center.x - tile_center.x) <
                    obstacle_half_size.x + tile_half_size.x &&
                std::abs(obstacle_center.y - tile_center.y) <
                    obstacle_half_size.y + tile_half_size.y)
            {
                targets.push_back(obstacle);
                break;
            }
        }
    }
    return targets;
}

PotionSystem::TrajectoryPoint PotionSystem::calculate_trajectory_point(glm::vec2 start_pos, glm::vec2 initial_velocity, float elapsed_seconds)
{
    float initial_velocity_z = 0.5f * GRAVITY * FLIGHT_DURATION_SECONDS;
    vec2 potion_pos = start_pos + initial_velocity * elapsed_seconds;
    float potion_height = initial_velocity_z * elapsed_seconds - 0.5f * GRAVITY * (elapsed_seconds * elapsed_seconds) + HELD_ITEM_HEIGHT * (1.f - elapsed_seconds / FLIGHT_DURATION_SECONDS);
    return {potion_pos, potion_height};
}

void PotionSystem::launchPotion(Entity potion_entity, vec2 target_pos, vec2 wind_offset)
{
    Potion& potion = registry.potions.get(potion_entity);

    // Launch only if the potion is not already in flight
    if (!potion.is_flying){
        Motion& motion = registry.motions.get(potion_entity);

        potion.is_flying = true;
        potion.start_pos = motion.position;
        potion.elapsed_seconds = 0.f;
        potion.wind_offset = wind_offset;
        motion.velocity = (target_pos - potion.start_pos) / FLIGHT_DURATION_SECONDS;

        /* Debug log: Print launch position, target position, and initial ground velocity */
        std::cout << "Potion Launched: { Start Position: (" << potion.start_pos.x << ", " << potion.start_pos.y
            << ") / Target Position: (" << target_pos.x << ", " << target_pos.y
            << ") / Ground Velocity: (" << motion.velocity.x << ", " << motion.velocity.y
            << ") }" << std::endl;
    }
}
