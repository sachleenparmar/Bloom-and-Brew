# Game

## [Bloom & Brew (Renamed from Enchanted Petals)]

CPSC 427 - Fall 2026  
Team 10 - co-C

### Team Members

- Jia Jung: 25645458 (Personal GitHub: Kanox1221)
- Asher Fan: 20007597
- Joaquin Guerra: 67107714
- Sachleen Parmar: 19850262
- Nolé Farmer: 13896725

### Concept

- **Bloom & Brew** is a cozy gardening game where players grow elemental flowers by changing soil elements with potions.
- **Core Gameplay Loop:** Explore the garden → Remove obstacles (rocks and weeds) → Plant a seed → Throw potions to change the soil's element → Guide the plant through four growth stages → Harvest to obtain seeds → Repeat.
- **M1 Scope:** The prototype currently supports player movement, rock removal, planting and relocating flowers, and aiming and throwing potions. Soil element changes, the full four-stage growth system, and seed rewards are planned for future milestones.

### Setting

- **World:** The game takes place in an enchanted garden that has lost its former vitality.
- **Layout:** The garden is divided into square soil tiles where players can plant and grow flowers.
- **Elemental Soil:** Potions change the elemental properties of soil to support plant growth. Specific element types and their visual designs are still being refined.
- **Player Role:** Players restore the garden by clearing obstacles, cultivating flowers, and collecting seeds to continue planting.

### Controls

- **WASD / Arrow keys:** Move the player.
- **Mouse movement:** Select a soil tile.
- **Left mouse button (hold):** Hold to aim. Holding longer does not increase throwing strength.
- **Left mouse button (release):** Plant a seed on a nearby empty soil tile while holding a seed packet. When empty-handed, throw a potion toward the selected soil tile.
- **E:** Pick up or place a nearby rock or the selected flower.
- **R:** Restart the game.
- **Escape:** Close the game
- **T (hold):** Display collider outlines for inspection.
- **Y:** Toggle rain on or off.
- **1:** Hold a seed packet if nothing is held

# Proposal

The game proposal document is available here:

[View Game Proposal](./doc/proposal.pdf)

# Milestone 1
  
## Milestone Goals

### Planting Seed
- Render a grass map with a centred 10×10 soil garden in the middle.
- Player can equip the seeds by pressing 1 and plant it on a nearby, empty soil tile.
- Planted sprouts will gradually grow into mature blue flowers after two seconds.
- Player can pick up and replant flowers to a different empty soil tile as they desire.
- Planting and replanting are restricted to valid soil tiles within the garden.

### Potion Aiming and Trajectory

- **Aiming:** Players select a garden tile and release the left mouse button to throw toward its center.
- **Launch Velocity:** Calculated from the launch position, target position, and fixed flight duration.
- **Flight Motion:** Ground position and height are calculated using elapsed time, initial velocity, and gravity.
- **Landing:** Occurs when the flight duration ends, rather than through collision with ground sprites.
- **Restrictions:** Throws outside the garden, throws while holding an object, and additional throws during an active flight are prevented.
  
### Input-Driven and Event-Driven Interactions

- **Movement:** Keyboard input moves the player, with collision resolution and boundary clamping restricting movement.
- **Planting:** Releasing the left mouse button while holding a seed packet checks the selected tile. If valid, the seed packet is removed and a sprout is created.
- **Object Interaction:** Pressing E picks up or places a rock or flower when the interaction conditions are met.
- **Potion Throwing:** Holding the left mouse button aims the throw. Releasing it over valid soil launches a potion.
- **Growth Event:** After two seconds, a sprout changes its texture and scale to become a mature flower.
- **Restart:** Pressing R resets the game to its initial state.

## Milestone Required Elements

### Textured Geometry

- **Garden Creation:** The world area is filled with 48×48 grass tiles, with a centered 10×10 soil grid rendered above them.
- **Rendering System:** Each tile and plant has a sprite and shader assigned through its render request. Objects are assigned rendering layers to control their display order.
- **Potion Visibility:** Potion sprites are rendered only while `is_flying` is true. Launching enables rendering, and landing disables it.
- **Assets:** The prototype uses potion, flower, player, and background sprites. Some assets were drawn by team members, while others were downloaded from external sources.
  - **Potions:** Colored potion sprites represent the throwable potions.
  - **Flowers:** Seed packet, sprout, and flower sprites represent planting and growth.
  - **Player:** A character sprite represents the player moving around the garden.
  - **Background:** Grass and soil textures distinguish the surrounding terrain from the planting area.

### 2D Transformations - Flower Planting and Growth

- **Planting Position:** A new sprout is positioned at the center of the selected valid soil tile.
- **Pickup Translation:** A held flower follows the player's position and is rendered on the overlay layer.
- **Placement Translation:** Placing a flower moves it to the selected valid soil tile's center and restores it to the world layer.
- **Growth Scaling:** After two seconds, the sprout's texture changes to the mature flower texture, and its scale is updated to the mature flower's sprite size.

### 2D Transformations - Potion Motion

- **Translation:** The potion system updates the potion's ground position throughout its flight.
- **Height Offset:** The renderer offsets the sprite upward by its calculated height to display the flight arc.
- **Ground Position:** Maintained separately from the height offset for gameplay calculations.

### Game-space Boundaries 
- **Window Edges - Clamping:** After collisions are resolved, the player's bounding box is clamped inside the game space.
- **Result:** The player cannot leave the level and does not jitter at the edges.

### Collision Handling - Rock Pick up and Put down Interaction

- An AABB overlap check with a small interaction margin determines pickup range.
- Picking up a rock removes its `Solid` component.
- Placing the rock restores its `Solid` component, allowing it to block player movement again.

### Collision Handling - Player vs. Solid Objects 

- **Bounding Boxes:** The player, rocks and potions each have an axis-aligned bounding box (Collider with a size and offset). The player's box is offset down to cover only the legs and feet.
- **Detection:** After movement each frame, the player's box is tested for overlap against every entity tagged Solid.
- **Resolution:** On overlap, the player is pushed out along the axis with the smallest overlap, so it stops flush against the object.
- **Sliding:** Only one axis is corrected per collision, so the player slides along edges instead of sticking.
- **Debugging:** Holding T draws the collision boxes on screen.

### Key-frame / State Interpolation (Position Interpolation) - Potion Flight

- **Interpolated Property:** The potion's ground position moves from its launch position to the selected garden tile's center.
- **Ground Velocity:** Calculated as `(target_position - start_position) / flight_duration`.
- **Position Update:** Calculated each frame as `start_position + velocity * elapsed_time`.
- **Linear Interpolation:** This is mathematically equivalent to `position = (1 - alpha) * start_position + alpha * target_position`, where `alpha = elapsed_time / flight_duration`.
- **Overshoot Prevention:** Elapsed time is clamped to the flight duration.
- **Gameplay Use:** Interpolation controls the potion's actual ground movement during each throw. A separate gravity-based height calculation creates the visible arc.

### Key-frame / State Interpolation — Flower Pulsing

- **Interpolated Property:** Flowers repeatedly scale up and return to their original size while the player collides with them.
- **Implementation:** A `Pulse` component stores the cycle duration, elapsed time (`counter`), pulse intensity, default size, and an activation flag.
- **Time Parameter:** Each cycle is divided into two equal halves using `half_duration = duration / 2`:
  - **Growing:** `t = counter / half_duration`.
  - **Shrinking:** `t = (duration - counter) / half_duration`.
  - This makes `t` increase from `0` to `1`, then decrease back to `0`.
- **Linear Interpolation:** The flower's scale is calculated as `default_size * mix(1.0, 1.0 + intensity, t)`. The `mix` function linearly interpolates between the original scale multiplier and the enlarged multiplier.
- **Gameplay Use:** The pulsing animation provides visual feedback when the player collides with a flower.


## Milestone Creative Features

### [5] Particle systems - Rain [Basic]
- **Implemented by:** Sachleen Parmar
- **Description:**
  - Particles: Up to 250 raindrop entities, each with a random position, fall speed and length.
  - Rendering: Drops use a simple coloured quad on the overlay layer, so rain appears above the garden and player.
  - Recycling: Drops that fall below the screen are moved back to the top instead of being recreated.
  - Toggle: Y turns rain on or off. When off, existing drops finish falling, so the rain tapers off gradually.
  - Restart: Rain always resets to on when the game restarts with R.
  - Performance: Raindrops are skipped in collision checks to keep the game smooth.


### [21] Camera controls - [Basic]
- **Implemented by:** Nolé Farmer
- **Description:** 
  - The camera automatically follows the player when they move.
  - Each time the render system creates the projection matrix, it gets the player position and offsets the camera by the player’s world coordinates.


## Milestone Screenshots

### Planting Seed
<img src="doc/images/player_holding_seed.png" alt="Planting flower with seed (1)" width="600">

- **Description:** The player holds a seed packet near an empty soil tile, ready to plant.

<img src="doc/images/player_planted_flower.png" alt="Planting flower with seed (2)" width="600">

- **Description:** A planted sprout grows into a mature blue flower.


### Potion Trajectory and Throwing

<img src="doc/images/potion_flying.png" alt="Potion throwing" width="600">

- **Description:** A potion travels toward the selected soil tile along a calculated arc.

### User Interaction
#### Pick up
<img src="doc/images/pickup_rock.png" alt="Pick up rock" width="600">
<img src="doc/images/putdown_rock.png" alt="Place rock" width="600">

- **Description:** The player can pick up a nearby rock and place it elsewhere.

### World Boundaries
<img src="doc/images/world_boundaries.png" alt="World boundaries" width="600">

- **Description:** The player is confined to the playable area and cannot move into the blue region beyond the world boundaries.

## Test Plan

The test plan document for milestone 1 is available here:

[View Test Plan](./doc/test-plan.pdf)
