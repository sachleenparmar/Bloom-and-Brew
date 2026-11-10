#include "tiny_ecs_registry.hpp"
#include "potion_system.hpp"
#include <iostream>

bool PotionSystem::step(float elapsed_ms_since_last_update)
{
    auto& potions_registry = registry.potions;
    bool nav_changed = false;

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
            motion.position = potion_trajectory.position;
            potion.height = potion_trajectory.height;

            // /* Debug log: Print elapsed flight time, ground position, and height */
            // std::cout << "Potion Flying: { Elapsed Time: " << potion.elapsed_seconds
            //     << " s / Ground Position: (" << motion.position.x << ", " << motion.position.y
            //     << ") / Height: " << potion.height << " }" << std::endl;

            // End flight and reset velocity and height upon landing
            if (potion.elapsed_seconds >= FLIGHT_DURATION_SECONDS){
                potion.is_flying = false;
                motion.velocity = vec2(0, 0);
                potion.height = 0.f;
                potion.is_visible = false;

                //if (registry.grassTiles.has(potion.target_soil)){
                //    GrassTile& tile = registry.grassTiles.get(potion.target_soil);
                //    tile.element = potion.target_element;
                //}

                if (registry.grassTiles.has(potion.target_soil))
                {
                    const GrassTile& target = registry.grassTiles.get(potion.target_soil);

                    std::vector<Entity> targets = find_target_soils(target);

                    for (Entity e : targets){
                        GrassTile& tile = registry.grassTiles.get(e);
                        nav_changed |= (tile.element == Element::REPELLANT) !=
                                       (potion.target_element == Element::REPELLANT);
                        tile.element = potion.target_element;
                    }
                } //FOR SPLASH

                /* Debug log: Print landing position, height, and flight status */
                std::cout << "Potion Landed: { Ground Position: (" << motion.position.x << ", " << motion.position.y
                    << ") / Height: " << potion.height
                    << " / Is Flying: " << std::boolalpha << potion.is_flying << " }" << std::endl;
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

PotionSystem::TrajectoryPoint PotionSystem::calculate_trajectory_point(glm::vec2 start_pos, glm::vec2 initial_velocity, float elapsed_seconds)
{
    float initial_velocity_z = 0.5f * GRAVITY * FLIGHT_DURATION_SECONDS;
    vec2 potion_pos = start_pos + initial_velocity * elapsed_seconds;
    float potion_height = initial_velocity_z * elapsed_seconds - 0.5f * GRAVITY * (elapsed_seconds * elapsed_seconds);
    return {potion_pos, potion_height};
}

void PotionSystem::launchPotion(Entity potion_entity, vec2 target_pos)
{
    Potion& potion = registry.potions.get(potion_entity);

    // Launch only if the potion is not already in flight
    if (!potion.is_flying){
        Motion& motion = registry.motions.get(potion_entity);

        potion.is_flying = true;
        potion.start_pos = motion.position;
        potion.elapsed_seconds = 0.f;
        motion.velocity = (target_pos - potion.start_pos) / FLIGHT_DURATION_SECONDS;

        /* Debug log: Print launch position, target position, and initial ground velocity */
        std::cout << "Potion Launched: { Start Position: (" << potion.start_pos.x << ", " << potion.start_pos.y
            << ") / Target Position: (" << target_pos.x << ", " << target_pos.y
            << ") / Ground Velocity: (" << motion.velocity.x << ", " << motion.velocity.y
            << ") }" << std::endl;
    }
}
