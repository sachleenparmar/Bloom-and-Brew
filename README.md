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

### Concept:

- **Bloom & Brew** is a cozy, 2D gardening game where players grow elemental flowers, collect seeds, and craft potions while managing resources and dealing with garden creatures.
- **Core Gameplay Loop:** Explore the garden → Remove obstacles (rocks) → Discover seeds → Plant a seed → Throw potions to change the soil's element → Grow the plant through sprout, bud, and mature → Harvest to obtain seeds → Repeat.
- **M1 Scope:** The prototype currently supports player movement, rock removal, planting and relocating flowers, and aiming and throwing potions. Soil element changes, the full four-stage growth system, and seed rewards are planned for future milestones.
- **M2 Scope:** The game supports four flower types, elemental grass tiles, flower growth and seed production, inventory selection, potion crafting, and object interactions. Players can shoo away plant eaters and feed obstacle creators to protect their garden.
- **M3 Scope:** The game adds a day and night cycle that affects gameplay, with dynamic shadows, a night tint, and random daily weather (rain and wind). Players can break obstacles with the Bomb Potion, collect the materials left behind, and use them to craft new items such as the Lock Potion and torches. Seeds dropped by flowers are collected automatically, the score system is added more rules. We also improved tutorial that now allow players learn at their own pace with Back, Next and Skip. Players can also save and load their game.

### Setting:

- **World:** The game takes place in an enchanted garden that has lost its former vitality.
- **Layout:** A 50 × 50 grass-tile map provides space for planting and exploration, with rocks hiding seeds and a cauldron serving as the crafting station.
- **Elemental Terrain:** Potions change the elemental properties of soil to support plant growth.  Each flower needs its matching element to grow, and the tile returns to neutral when that element is consumed.
- **Player Role:** Players bring life back to the garden by growing flowers, moving obstacles, collecting seeds, and managing creatures that eat plants or create new rocks.

### Controls

- **WASD / Arrow keys:** Move the player.
- **Mouse movement:** Aim and select items in the inventory ring.
- **Hold Q:** Open the inventory ring.
- **Release Q:** Equip the selected item and close the inventory.
- **X:** Unequip the currently selected inventory item.
- **Left mouse button:** Interact, plant seeds, or throw potions, depending on context.
- **Click a nearby rock/torch/mushroom/branch with empty hands:** Pick up the object.
- **Click a valid location while carrying an object:** Put down the object.
- **Click a nearby dropped seed bag with empty hands:** Collect seeds.
- **Click the crafting station while nearby and empty-handed:** Open the crafting UI.
- **Click a potion in the crafting UI:** Craft it if enough seeds are available.
- **Esc in the crafting UI:** Close the crafting UI.
- **Click a nearby Plant Eater with empty hands:** Shoo it away.
- **Click a nearby Obstacle Creator while holding a seed:** Feed it.
- **R:** Restart the current game mode.
- **Y:** Toggle rain.
- **U:** Toggle wind.
- **F:** Toggle the FPS counter.
- **T (hold):** Display collider outlines for inspection.
- **Tutorial Back / Next / Skip buttons:** Return to previous step / Advance to next step / Skip the tutorial
- **0 (testing):** Set all inventory counts to 10 and the remaining game time to 60 minutes.

# Milestone 3

## Milestone Engagement Criteria

### Gardening and Resources Management

- **Breakable obstacles:** Rocks, branches and mushrooms are now breakable. Players can destroy them with the new Bomb Potion.
- **Obstacles become resources:** When an obstacle is destroyed, it drops a material where it stood. Players walk over the materials to collect them, then use them at the cauldron to craft new items.
- **Bomb Potion:** Destroys rock, branch and mushroom in the area it lands on and leaves their materials behind. Crafted from 1 red seed and 1 yellow seed.
- **Lock Potion:** Coats the ground so enemies can't walk on or through it. Players can use it to protect their flowers from Plant Eaters. Crafted from 2 mushrooms and 1 white seed.
- **Torches:** Four light up torches (fire, ice, water and lightning) that players can place around the garden. Each one is crafted from 1 wood and 1 seed of the matching colour.
- **More crafting recipes:** The cauldron now has 10 recipes. New recipes mix seeds with materials from broken obstacles. The crafting menu also shows the ingredient counts and a short description for each item.

### Day and Night Gameplay Effects

- **Plants rest at night:** Flower growth pauses at night and continues from where it stopped in the morning, without restarting the growth timer. A flower on the wrong element still has its growth reset, day or night.
- **Creatures slow down at night:** Plant Eaters move at half their daytime speed at night (`NIGHT_SPEED_MULT` in `ai_system.cpp`), which makes night a safer time to tidy up the garden.
- **Visuals:** The screen fades to a dark blue tint toward the end of the day and brightens again in the morning, while shadows move with the sun and become faint at night. Menus and the inventory stay bright so they are always easy to read.

### Weather

- **Random daily weather:** When a full day/night cycle ends, `ParticleSystem::choose_random_weather()` picks the next day's weather using weighted chances: sunny (50%), rain (30%), or wind (20%). The weather lasts for that whole day and the following night. A new game or restart always starts sunny.
- **Rain:**
    - **Rain and fog:** Light-blue raindrops fall across the whole map, and a fog fades in while it rains.
    - **Slippery ground:** When the player lets go of the movement keys, they slide to a stop over about one tile instead of stopping instantly. Starting to walk or turning is still instant, and the player shows the idle pose while sliding.
    - **Potion splatter:** A potion thrown in the rain always hits its centre tile, but each of the four surrounding arms has a 50% chance to slip one tile further out or onto a diagonal. The splash keeps a rough plus shape but is less predictable.
    - **Water plant boost:** While it rains, each blue (water) sprout or bud grows one stage straight away, including seeds planted during the rain. Each plant gets the boost once per rain.
- **Wind:**
    - **Wind streaks:** Grey horizontal streaks blow across the map in one direction, picked at random each time the wind starts.
    - **Potions blown off course:** A thrown potion starts toward the aimed tile, then curves downwind and lands 2–3 tiles away, so players have to aim upwind. The splash is centred on where it lands.
    - **Walking speed:** Walking with the wind is 35% faster and walking against it is 35% slower. Walking straight across the wind is unaffected.

### Elemental Potions and Garden Planning

- **Potion Use:** The player throws elemental potion to convert terrain below plants, letting them grow.
- **Strategic Placement:** Potions convert 5 tiles into the respective element in a **+** shape, which means the player is encouraged to plant flowers of the same element close together to get the most value out of a potion. Terrain can only have one element, so the player has to be careful not to overwrite the wrong tiles.
- **M3 Improvements:** Potion throwing is impacted by the weather to add variety. In rainy weather the potion has a chance to “splatter”, causing the **+** shape to distort unpredictably. In windy weather, the potion is carried by the wind to change the landing spot.
- **Engagement:** As the player plays the game, they become more familiar with how to make the most use out of a potion and they have to learn to adapt to the changes to potion throwing in different weather.

### AI and Player Decisions

- **Plant Eater:** Plant eaters move to the player’s garden and try to eat the flowers. The player has to shoo them away or block their path using repellant potions to protect their plants.
- **Drainer:** Drainers behave like plant eaters, but instead of eating plants they drain away the elemental terrain beneath them. The player also has to shoo them away or block their path.
- **Obstacle Creator:** Obstacle creators wander around the garden and dig up obstacles. The player can feed them any seed to make them sleep or block their movement using repellant potions.
- **Player Decisions:** The player has to decide if they have to protect their garden from threats or if they can focus on growing flowers and exploring.
- **M3 Improvements:** We received feedback stating that the creatures were too difficult to deal with. To fix this, the creatures now spawn progressively based on how many days have passed and how many flowers the player has, to make the difficulty curve more gradual. The creatures also move and make decisions more slowly at night, allowing the player more opportunity to focus on other tasks. The obstacle creators were also somewhat inconsequential, but now they serve as a renewable source of materials for crafting.

### Progression and Playability

- **Progress Persistence:** Players can save their current game and load it later to continue developing the same garden without starting over.
- **Player Goal:** Players aim to achieve the highest possible score before time runs out by growing flowers, maintaining elemental diversity, clearing obstacles, and protecting their garden from creatures.
- **Results Screen:** When time runs out, the results screen displays the score breakdown and final total.
- Final Score = (Sprouts × 1) + (Buds × 3) + (Mature Flowers × 5) + Element Diversity Bonus (20 or 0) + Obstacles Broken + Plant Eaters Shooed + Obstacle Creators Put to Sleep − (Flowers Eaten × 2)

## Milestone Required Elements

## Robustness

### User Input

- **UI Input Handling:** 
  - `on_key()` and `on_mouse_button()` check the active UI state and **return early** when gameplay input should not be processed. UI interactions are handled separately, preventing clicks from triggering unintended gameplay actions behind menus.
- **Action Validation:**
    - Object interactions check interaction range, and potion throws require a valid target and an available potion.
    - Additional throws are blocked while a potion is already in flight.
    - Crafting checks all required ingredients before consuming resources.
- **Context-Sensitive Controls:** Shared controls such as `Esc` perform different actions depending on the active UI state.
    - The input handler checks state flags in priority order: dismissing a save/load dialog, returning from the score history or manual screen, resuming from the pause menu, closing the crafting menu, or opening the pause menu during gameplay. These checks use an `if / else if` chain followed by an early return, ensuring that a single Esc input triggers only one action. Esc actions are processed on key release, preventing repeated activation while the key is held down.

### Realtime Performance

**Profiling summary (what we measured, found, changed, and the result):**

| What was profiled | Tool | Finding | Change | Impact |
| --- | --- | --- | --- | --- |
| Draw calls per frame | In-game debug overlay (F): FPS and draw call counters.  | About 520-570 world draw calls per frame, mostly one per grass tile and one per rain drop. FPS was 60+ on Mac but only about 20-30 on Windows. | Instanced rendering for grass tiles and rain; wind reuses the rain buffer | About 20 world draw calls per frame  before later changes, and around 50 currently (hundreds fewer). Windows FPS [30 → 60]. |
| Debug mode lag | Debug overlay | Debug collision lines were created for every entity, including ones far off screen. | Lines are only created near the camera | Debug mode no longer drops FPS. used to half fps to 30 or even 10 fps.  |
| Per-draw GL calls | Code review of the draw loop | `glGetUniformLocation` was called for each draw. | Uniform locations cached once per shader | Less driver overhead per draw call. At least one less per cached uniform |

Remaining known limits: text remains to be instanced

- **What was profiled:** The game ran at 60+ FPS on Mac but only about 20-30 FPS on Windows (lower before the fixes), with noticeable lag in debug mode. We profiled with the in-game debug overlay (F), which shows FPS, world and total draw calls and the entity count, and by timing the update and draw steps.
- **What was found:**
    - The renderer issued one draw call per grass tile and per rain drop, so the world cost about 520-570 draw calls per frame. This CPU/driver overhead was much worse on Windows.
    - Every frame the draw loop went over all entities repeatedly, and `glGetUniformLocation` was called for each draw.
    - Debug mode created collision lines for every entity, including ones far off screen.
    - Some systems used the player's position from the previous frame, which made held items and previews visibly lag behind the player.
- **Changes made:**
    - **Instanced rendering for grass and rain:** Grass tiles and rain are drawn with instanced draw calls (`GrassInstancedDraw`, `RainInstancedDraw`, `ParticleInstancedDraw` in `render_system.cpp`). Each has its own VAO and an instance VBO holding per-instance data (position, size, tint, charge), uploaded once per frame with `glBufferSubData`. One call draws every tile or drop.
    - **Wind reuses the rain's instanced rendering:** Wind streaks use the same shader (`rain.vs.glsl`/`rain.fs.glsl`) and instance buffer as the rain, so all wind streaks are drawn in one call instead of up to 250.
    - **Safe instance buffer writes:** The buffer is allocated once for `MAX_RAIN_DROPS` entries and the instance count is clamped to it, so it never writes more particles than the buffer holds (no OpenGL errors or crashes).
    - **No collision checks for particles:** The physics system skips raindrops, wind streaks and grass tiles when it builds its list of collidable entities (`physics_system.cpp`).
    - **Cached uniform locations:** Uniform locations are fetched once per shader and stored in `uniform_locs[]`, instead of being looked up for every draw. Index counts per geometry are cached the same way.
    - **Off-screen culling and a single draw pass:** Entities outside the camera view (plus a margin) are skipped, including their shadows, and `draw()` goes over the render requests once, sorts each layer and draws the layers in order. Debug collision lines are only created for entities near the camera.
    - **Gradual particle ramp-up:** New weather adds only a few particles per frame (`RAIN_SPAWN_PER_FRAME`, `WIND_SPAWN_PER_FRAME`), so the start of rain or wind does not cause a frame spike.
    - **Update order restructured to remove input lag:** Everything that depends on where the player is now runs in `WorldSystem::post_physics_step()`, after the physics step has moved the player, instead of inside `WorldSystem::step()`, which runs before physics. The held item and torch position, tree occlusion fade, seed and material collection, the item ring, click targets and placement previews all read the player's current position, not the one from the previous frame. The order in `main.cpp` is: world step, flowers, AI, animation, physics, potions, post-physics step, particles, collisions.
- **Impact:**
    - World draw calls fell from about 520-570 to about 23 per frame (roughly 500 fewer, a drop of about 96%).
    - Windows FPS rose drastically from the 20-30 FPS range, including in debug mode, which now runs smoothly.
    - Held items, previews and the item ring follow the player with no one-frame lag, so movement feels responsive.
    - Weather particles cost one draw call each for rain and wind, however many are on screen.
- **Known remaining issues:** held item shadow offset and rain spawn after moving game window

### Memory Management

- **Particles are recycled:** Raindrops and wind streaks that leave the map are moved back to their starting edge (`update_rain()` and `update_wind()` in `particle_system.cpp`) instead of being destroyed and recreated. The same entities are reused for the whole weather period, so there is no constant allocation and freeing.
- **Particles are cleaned up when the weather changes:** When rain or wind stops (or the wind turns the other way), the particles already on screen finish their path and are then removed with `registry.remove_all_components_of`, so nothing is left behind and there are no leftover entities in the registry.
- **Particle counts are capped:** There are at most 1000 raindrops (`MAX_RAIN_DROPS`) and 250 wind streaks (`MAX_WIND_STREAKS`) at once, so memory use does not grow during long rainy or windy days.
- **Fixed-size GPU buffer:** The instance VBO is created once with `glBufferData` at its maximum size and then only updated, so no GPU buffers are created or destroyed while the weather changes. `MAX_WIND_STREAKS` is kept at or below `MAX_RAIN_DROPS` so wind can share the same buffer.
- **Reused draw lists:** The per-layer draw lists in `RenderSystem::draw()` are `static` vectors that are cleared and refilled every frame, so the main draw loop does not allocate each frame.
- **Short-lived debug entities:** Debug line entities are removed at the start of every step so they cannot build up.
- **Entity cleanup:** Removed entities (collected seeds, destroyed obstacles, removed enemies) are cleaned with `registry.remove_all_components_of`, and loading a save clears the old world first, so objects and items are not duplicated.

### Pause/Resume

- **Controls:** Clicking the Menu button pauses gameplay and opens the pause menu. Clicking Resume closes the menu and continues gameplay.
- **Implementation:** The main loop checks `renderer.menu_open` before running gameplay updates. While the menu is open, world updates, flower growth, AI, sprite animations, physics, potion movement, and collision handling are skipped.
- **State Preservation:** The current gameplay state remains in memory while paused. Resuming enables the same system updates without restarting the game or resetting progress.
- **Timing:** The frame timestamp continues to update while paused, preventing the paused duration from being accumulated into the next gameplay update.
- **Menu Interaction:** Event processing and rendering continue during the pause, keeping the menu responsive while the gameplay simulation is stopped.
- **Weather pauses with the game:** The particle system only updates while the menu is closed, so rain and wind freeze in place while paused and continue when resumed.

## Milestone Creative Features

### [2] Parallax scrolling backgrounds - [Basic]

- **Implemented by:** Joaquin
- **Overview:** The camera follows the player, and the flat top-down garden now has a tilted, pseudo-3D look. The ground recedes toward the top of the screen and everything standing on it gets smaller with distance, while the HUD and menus stay flat. Objects are also drawn in the right order, so whatever is lower on the screen is in front.
- **Implementation:**
    - A single `PERSPECTIVE` constant (0.65) controls the effect. The vertex shaders convert each position to a depth value from its screen height and compute a scale `s = (1 + persp) / (1 + persp * depth)`. The ground (`grass.vs.glsl`, and the `ground_warp` path in `textured.vs.glsl`) warps every vertex, so tiles squash toward the top of the screen.
    - Upright sprites warp only their base point and scale the rest of the sprite around it by `s`, so they get smaller with distance without shearing. Shadows use the ground warp so they lie flat on the ground.
    - `RENDER_LAYER` splits the render order at `FLAT_START`. Layers below it get `PERSPECTIVE`, and the tutorial panels, menu background and UI layers get 0, so they are not warped.
    - `RenderSystem::screenToWorld()` inverts the same math so mouse hover, pickup, aiming and placement land on the right tile. `screenToWorldFlat()` is used by the menus, and `worldToScreen()` goes forwards for in-world text and count badges.
    - `createProjectionMatrix()` makes the camera follow the player, clamps it to the garden edges and shifts it so the player sits slightly higher on screen.
    - World, ground and light layers are sorted by `compare_y()` in `RenderSystem::draw()`. `SortFollow` keeps an item in front of the entity it follows, and throw preview pips are sorted by their original x and y.
    - The ground (grass), ground layer, world sprites, player and overlay layers are all transformed in the vertex shaders by their depth, so each layer scales and shifts at a different rate as the camera follows the player.

### [5] Particle Systems (instance rendering) [Basic]

(Got the basic 10 marks for this in Milestone 1, and we implemented instanced rendering to get the remaining 10.)

- **Implemented by:** Sachleen, (instancing by Joaquin)
- **Description:**
    - **Particle system:** All weather particles live in `ParticleSystem` (`particle_system.cpp/.hpp`). The M1 rain was moved into it and reused for wind.
    - **Daily weather:** A new weather is chosen at random, using weighted chances, every time a full day/night cycle ends.
    - **Drawing:** Rain and wind are drawn as instanced particles: light-blue vertical drops for rain and grey horizontal streaks for wind.
    - **Gameplay effects:** Rain makes the ground slippery, splatters potions, and boosts water plants. Wind pushes thrown potions off course along a curved path and speeds up or slows down the player depending on their direction.
    - **Saving:** The weather is saved and loaded with the rest of the game.

### [7] 2D Dynamic Shadows- [Advanced]

- **Implemented by:** Asher
- **Overview:** Every object in the world casts a shadow that moves with the light onto the ground. Shadows turn from one side of an object to the other side over the day. It will be shorter at noon when light source is directly in front of the object, and longer at sunrise and sunset when light source is side way to the object. Shadows fade out at the end of the day and stay fainted at night. Entering the beginning of the day, it will also gradually fade in.
- **Implementation:**
    - In `RenderSystem::drawShadow()`, we draw each world objects a second time with the shadow shader. Transforming the original sprite by projecting it onto the ground and shear it away toward the direction from light source to the object.
    - Light moves across outside the map, from right to left over each day. Its position comes from `day_time` (how far the day has progress), so shadows rotate around the objects as time passes.
    - After we find the shadow direction by taking `(object position - light position)`, we apply the transformation to the sprits to turn them into shadows.
    - Sprites’ X direction stays the same, so the shadow is as wide as the object. Y direction is stretched by taking`direction x sprite_height x shadow_length` , laying the sprite on the ground as a shadow.
    - To create the fade in and out effect, we use `smoothstep()` for its colour intensity.

### Milestone Screenshots

### Rain

<img src="doc/images/rain.png" alt="Rain" width="600">

- **Description:** Rain falling across the garden with fog. The ground is slippery, potions splatter, and water plants get a growth boost.

### Wind

<img src="doc/images/wind.png" alt="Wind" width="600">

- **Description:** Grey wind streaks blowing across the garden. Thrown potions curve downwind, and walking speed changes with the wind direction.

### New Obstacles

<img src="doc/images/new_obstacles.png" alt="New obstacles" width="600">

- **Description:** The new obstacle types (trees, mushrooms, and branches).

### New Crafting Menu

<img src="doc/images/new_crafting_menu.png" alt="New crafting menu" width="600">

- **Description:** The new crafting interface with ingredient counts, scrolling to see recipes, and an item description at the bottom.

### Pause Menu

<img src="doc/images/pause_menu.png" alt="Pause menu" width="600">

- **Description:** The new pause menu which allows the player to save/load, quit, and read the user manual.

### Torch Decorations

<img src="doc/images/torch_decoration.png" alt="Torch decorations" width="600">

- **Description:** The 4 elemental torches which each emit their own colour

### New Items

<img src="doc/images/new_items.png" alt="New items" width="600">

- **Description:** The updated inventory ring with the new repellant, obstacle destroyer, and torches. Item quantity is tracked using a number instead of a tally counter.

### Performance Improvements

<img src="doc/images/performance_improvement.png" alt="Performance improvements" width="600">

- **Description:** Performace upgrades allow for an FPS of over 200.

### Home Menu

<img src="doc/images/home_menu.png" alt="Home menu" width="600">

- **Description:** The new home menu, where the player can start a game, look at the high score, look at the user manual, or quit the game.

### User Manual

<img src="doc/images/user_manual.png" alt="User manual" width="600">

- **Description:** A new user manual lets the player refresh their memory for the different game mechanics.

## Test Plan

The test plan document for milestone 3 is available here:

[View Test Plan](./doc/m3_test_plan.pdf)

# Milestone 2

## Milestone Engagement Criteria

### Inventory System

- **Hotbar and inventory:** An Animal Crossing-style ring hotbar/inventory opens up and shows the player how much of each item they have. Players select a slot to plant a seed or use a potion. Inventory counts update as items are harvested, crafted, and used.
- **Radial item selector:** Holding Q opens a ring selector around the player for quick item switching. Releasing Q equips the highlighted item.
- **Crafting:** Players open a crafting table with a left click near the crafting station and turn 3 seeds of one type into 1 potion of the matching element. This links harvesting to potion use, so growing different plants gives the player new tools for clearing obstacles.

### Planting and Flower Growth

- Players can plant blue, red, yellow, and white seeds on any nearby, empty grass tiles.
- Flowers grow through three stages: sprout, bud, and mature flower.
- Sprouts and buds advance after the tile has their required element for two continuous seconds. An incorrect element resets the growth timer.
- Each stage change consumes the element and returns the tile to neutral.
- Players can relocate flowers. Growth pauses while held and resumes after placement.

### Seed Production and Resource Management

- Mature flowers produce two batches of five matching seeds before disappearing.
- The first batch is produced after two seconds without another potion. The second requires the correct element for two seconds.
- Players collect dropped seeds for planting or potion crafting.
- Planting consumes one seed and automatically equips another seed bag if that type remains in inventory.

### Exploration and Object Interaction

- Map is extended to contain 50 × 50 grass tiles, with the entire map being plantable.
- Some rocks hide seed bags that players can uncover and collect.
- Players use mouse clicks to pick up and place nearby rocks and flowers.
- Placement checks prevent flowers from being planted on occupied tiles and rocks from being placed on flowers, other rocks, or either AI creatures.
- The crafting station opens only when the player is nearby, empty-handed, and clicked.

### Potion Throwing and Crafting

- **Potion throwing:** Players throw elemental potions onto planted tiles. Flowers grow when the tile’s element matches their growth requirements.
- **Crafting:** Three seeds of one type can be crafted into one matching potion.
- **Active gardening:** Players actively choose and apply potions to grow flowers rather than simply waiting.
- **Resource decisions:** Seeds can be planted to grow flowers and earn score, or used to craft potions needed for growth. Players must balance both uses to keep progressing.

### Potion Splash and Element Changing

- **Potion Throwing:** The target position snaps to the garden grid, and throwing range is limited to 3 tiles.
- **Element Selection:** Potions carry a target element that determines which element will be applied when they land. The available elements are Water (blue), Fire (red), Lightning (yellow), and Ice (white).
- **Splash Effect:** When a potion lands, it affects the targeted tile and its four cardinal neighbours (up, down, left, and right). This creates a cross-shaped splash area with a Manhattan distance of 1 from the impact tile.
- **Element Changing:** Every existing grass tile within the splash area has its element changed to the potion's target element.
- **Visual Feedback:** Changed tiles display the colour associated with their new element, allowing the player to see the effect of each potion.

### AI and Player Decisions

- **Plant Eater:** Players have to shoo away plant eaters to prevent them from eating the player’s plants.
- **Obstacle Creators:** Players have to feed obstacle creators any seed to make them fall asleep, preventing them from digging up rocks.

### Scoring and Results Screen

- **Score Calculation:** The final score is calculated by multiplying the total number of mature flowers by the number of distinct elements represented among them. The four possible elements are Water, Fire, Lightning, and Ice.
- **Flower Counting:** Only fully grown flowers contribute to the score. Flowers currently held by the player are excluded.
- **Element Diversity:** Having mature flowers of more different elements increases the score multiplier.
- **Results Screen:** When the game ends, a results screen displays the final score, total number of mature flowers, number of different elements, and the number of mature flowers for each element.
- **Debris Statistics:** The results screen also displays the number of rocks in the garden, although debris does not currently contribute to the score.

### Current Limitations
- Game values, including growth times, seed rewards, and crafting costs, may need further adjustments to improve gameplay balance.

## Milestone Required Elements

### Game AI

- **Behaviour:**
    - Plant Eater: Moves from plant to plant, eating them until it is full or sees no suitable plants. Afterwards, it leaves the garden and the cycle repeats.
    - Obstacle Creator: Wanders around the garden randomly, occasionally digging up a rock to block the player’s path.
- **Implementation:**
    - Bounded Dijkstra: Floods the area bounded by each creature’s range to determine the cost of moving to each tile. Obstacles such as rocks or the crafting station mark tiles as unreachable.
    - Finite State Machine: Each creature has a FSM to dictate their decisions by cycling between states.
    - A* (Plant Eater): The plant eater uses an A* algorithm to determine the shortest path to leave the garden.
- **Gameplay Use:**
    - The player can shoo the Plant Eater by clicking on it to prevent it from eating plants
    - The player can feed the Obstacle Creator any type of seed to make it sleep for one minute

### Mesh-Based Collisions

- **Collision mesh:** The rock uses a collision mesh traced from its sprite outline instead of a bounding box, so the player can walk right up to its visible edge without colliding with the empty space around it.
- **Mesh construction:** The outline consists of 14 points traced from the opaque pixels of `rock.png` in image pixel coordinates. These are converted to sprite space and turned into a triangle fan around the sprite’s centre (`makeRockMesh()` in `world_init.cpp`).
- **World transformation:** Each frame, the triangles are transformed into world space using the rock’s position and scale.
- **Collision detection:** The mesh test uses the Separating Axis Theorem (SAT) between the player’s collider box and each triangle. Both shapes are projected onto every edge normal, and a hit is reported only if no separating axis exists.
- **Collision resolution:** The player moves one axis at a time: the x movement is applied and undone if it hits the mesh, then the same for y. This lets the player slide along the rock’s slanted edges instead of stopping dead.

### Tutorial

- **Instructions:**
    - Move using **WASD**.
    - Pick up and place rocks to uncover hidden seeds.
    - Collect seeds and plant them on empty ground.
    - Open the inventory with **Q** and deselect items with **X**.
    - Throw matching elemental potions to grow flowers through **Sprout → Bud → Mature**.
    - Collect seed bags produced by mature flowers.
    - Trade **3 seeds for 1 potion** at the crafting table; press **Esc** to close its menu.
    - Shoo away **Plant Eaters** and feed **Obstacle Creators** to put them to sleep.
- **Implementation:**
    - A **12-step interactive tutorial** runs in a separate tutorial world.
    - Instruction panels introduce each mechanic and pause gameplay while players read.
    - **Action-based progression:** Practice steps respond to successful player actions rather than advancing through button clicks alone.
        - Picking up **and placing** a rock completes the rock interaction step.
        - Selecting the blue seed completes the inventory step.
        - Growing the planted flower to the required stage completes growth practice.
        - Collecting seeds produced by that flower completes harvesting practice.
        - Crafting a potion **and closing the menu** completes crafting practice.
        - Shooing a Plant Eater **and feeding an Obstacle Creator** completes creature practice.
    - **Responsive feedback:** Completing a practice goal automatically displays the next instruction panel, confirming success.
    - A goal panel remains fixed in the **top-left corner** during practice so players can review their current objective.
    - **Next** advances explanation-only steps or begins practice; **Skip** exits the tutorial, and **Start** on the final panel launches the main game.

### Basic 2D Physics

- **Aiming:** Players select a garden tile and release the left mouse button to throw toward its center.
- **Launch Velocity:** Calculated from the launch position, target position, and fixed flight duration.
- **Flight Motion:** Ground position and height are calculated using elapsed time, initial velocity, and gravity.
- **Landing:** Occurs when the flight duration ends, rather than through collision with ground sprites.

### Animation

- **Reusable Animation System:** Introduced a dedicated `AnimationSystem` that updates sprite animations independently of rendering. Shared by both player and enemies.
- **Configurable Spritesheets:** Animation components store spritesheet dimensions, allowing entities to use spritesheets with different row and column layouts.
- **Animation Segments:** Each animation segment defines a sequence of frames, frame duration, looping behaviour, and column offset. This allows different animation sequences and directional sprite variations to be configured.
- **Animation Playback:** The system advances frames according to elapsed time, supports looping and non-looping animations, and holds the final frame when a non-looping animation finishes.
- **Player Animation:** Player movement and aiming determine the appropriate facing direction, while movement controls whether the walking animation plays or returns to idle.
- **Enemy Animation:** Enemy velocity determines their facing direction. The states for each enemy dictates which animation to play: for example mushroom enemies switch to a 2 frame sleep animation when their state changes to sleep.

### Assets

- **Player:** The player sprite represents the character exploring the map, and has 8 directions for movement angles.
- **Cauldron:** Marks the crafting station where players turn seeds into potions.
- **Flowers:** Blue, red, yellow, and white flowers have separate sprout, bud, and bloom textures to show their growth stages.
- **Seeds:** Four seed textures distinguish the seed types in the inventory and on the map.
- **Enemies and Slime:** Two different enemies type with distinguish sprites. enemies have 4 directional sprites and walking(sprite & mushroom)
- **Grass:** Grass tiles form the map and change colour to show their current element. Neutral tiles retain their original appearance.

### FPS Counter

- **Implementation:** Added an FPS counter that tracks the number of frames rendered by `draw()`. Using `glfwGetTime()`, the system measures the actual elapsed time between updates and calculates average FPS by dividing the number of rendered frames by the elapsed time in seconds. The counter updates approximately every half-second and displays the rounded FPS value using `renderText()` on every frame.
- **Usage:** The FPS counter appears in the top-left corner of the screen and can be toggled on or off by pressing the **F** key.

## Milestone Creative Features

### [15] Advanced Decision Making - [Advanced]

- **Implemented by:** Nolé Farmer
- **Overview:** The Plant Eater chooses what to do using a score based decision system. It rewards good outcomes and penalizes bad one. Some information is learned and changes later decisions.
- **Hunger:** Rises over time and lowers with each plant eaten. A hungrier plant eater will tolerate farther distances to plants.
- **Fear:** Rises when the player is in the detection radius and fades otherwise. Higher fear makes risks more punishing in the score.
- **Rewards:** growth stage (sprout < bud < mature), cluster bonus (neighbouring plants), and learned flower-colour preference.
- **Penalties:** path cost, shoo-zone memory, and closeness to the player's last known position.
- **Formula:** score = (0.5 + hunger) × rewards − (1.5 − hunger) × path − (0.5 + fear) × (proximity + shoo memory)
- **Selection:** The pick is a weighted random choice among the top 3 plants using a softmax on the score gap, so the eater favours the best plant without being predictable. If no plant scores above the minimum threshold, it gives up and leaves.
- **Type preference:** Finishing a meal lowers hunger and raises that flower colour's preference, so the eater gradually develops a favourite.
- **Fear/shooing:** Being shooed sets fear to maximum and adds a penalty to the zone where it was shooed (and half of that to the neighbouring zones). This penalty decays exponentially, so the eater avoids that area for a while and then forgets. Fear carries over to its next visit.

## Milestone Screenshots

### Flower Growth and Elemental Grass

<img src="doc/images/Planting.png" alt="Flower growth stages" width="600">

<img src="doc/images/colour_tile.png" alt="Elemental grass tiles" width="600">

- **Description:** Flowers now grow through sprout, bud, and mature stages using their required elements. Coloured grass shows the elements applied by potions.

### Seed Production and Collection

<img src="doc/images/seed_production.png" alt="Seed production and collection" width="600">

- **Description:** Mature flowers produce matching seeds that players can collect for planting or crafting. Each flower produces two batches before disappearing.

### Hotbar and Radial Selector

<img src="doc/images/hotbar.png" alt="Hotbar and radial selector" width="600">

- **Description:** The Q ring selector displays the available seeds and potions with their inventory counts and allows the player to switch items.

### Crafting Table

<img src="doc/images/crafting_table.png" alt="Crafting table" width="600">

- **Description:** Players use the crafting station to turn three seeds of one type into a matching potion.

### Mesh-Based Rock Collision

<img src="doc/images/mesh-based-collision.png" alt="Mesh-based rock collision" width="600">

- **Description:** Collision follows the rock’s shape, allowing the player to move close to its visible edges.

### Potion Throwing Preview

<img src="doc/images/potion_throwing_preview.png" alt="Potion throwing preview" width="600">

- **Description:** The potion throw preview appears while the player is holding a potion.

### AI Creatures

<img src="doc/images/NPC.png" alt="AI creatures in the garden" width="600">

- **Description:** Players can shoo Plant Eaters away to protect flowers and feed Obstacle Creators seeds to put them to sleep.

## Test Plan

The test plan document for milestone 2 is available here:

[View Test Plan](./doc/m2-test-plan.pdf)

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

# Proposal

The game proposal document is available here:

[View Game Proposal](./doc/proposal.pdf)