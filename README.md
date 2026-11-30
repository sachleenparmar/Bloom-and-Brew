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
- **Core Gameplay Loop:** Explore and collect seeds → Plant flowers → Throw elemental potions to support growth → Collect seeds automatically from mature flowers → Craft items and protect the garden → Unlock biomes and add decorations → Improve the garden's weekly evaluation → Repeat.
- **M1 Scope:** The prototype currently supports player movement, rock removal, planting and relocating flowers, and aiming and throwing potions. Soil element changes, the full four-stage growth system, and seed rewards are planned for future milestones.
- **M2 Scope:** The game supports four flower types, elemental grass tiles, flower growth and seed production, inventory selection, potion crafting, and object interactions. Players can shoo away plant eaters and feed obstacle creators to protect their garden.
- **M3 Scope:** The game adds a day and night cycle that affects gameplay, with dynamic shadows, a night tint, and random daily weather (rain and wind). Players can break obstacles with the Bomb Potion, collect the materials left behind, and use them to craft new items such as the Lock Potion and torches. Seeds dropped by flowers are collected automatically, the score system is added more rules. We also improved tutorial that now allow players learn at their own pace with Back, Next and Skip. Players can also save and load their game.
- **M4 Scope:** The game now uses a day system with the time limit is removed. And instead of having a score at the end of the time limit, a crow now delivers a weekly letter rating for the garden based on the flowers and decoration you have. We also add much more decorations and some of them require new materials that is only obtainable after uncloking the biomes. There are 4 new biomes around each corner of the map. Each one contains its own unique materials that can be collected and use for trading in for items. Game now has total of 6 weather types that each boost a differetn seed colour. Interaction with AI is moved to right click, and stop working at night. Multiple UI are improved. A new inventory and hotbar, a sky clock with weather effect tips, multiples sound feedback for individual action. AND a brand new tutorial that teach you about the game and help you dive into playing. 

### Setting:

- **World:** The game takes place in an enchanted garden that has lost its former vitality.
- **Layout:** A 100 × 100 grass-tile map provides space for planting and exploration, with rocks hiding seeds and a cauldron serving as the crafting station.
- **Elemental Terrain:** Potions change the elemental properties of soil to support plant growth.  Each flower needs its matching element to grow, and the tile returns to neutral when that element is consumed.
- **Player Role:** Players bring life back to the garden by growing flowers, moving obstacles, collecting seeds, and managing creatures that eat plants or create new rocks.

<!-- ### Controls -->

<!-- - **WASD / Arrow keys:** Move the player.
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
- **0 (testing):** Set all inventory counts to 10 and the remaining game time to 60 minutes. -->

### How to Play

| Action | Control |
| --- | --- |
| Move the player | WASD |
| Select a hotbar item | Number keys 1–8 |
| Open / close the inventory / crafting | E |
| Unequip the held item | Q |
| Add an item to the hotbar | Left-click the item in the inventory |
| Remove an item from the hotbar | Left-click the assigned item again in the inventory |
| Plant a seed / throw a potion | Left-click a tile within the range ring |
| Open / close a fence gate | Right-click the gate while nearby |
| Pick up a decoration | Left-click the decoration while nearby |
| Shoo a slime or drainer | Right-click the creature while nearby |
| Feed a mushroom creature | Right-click the creature while holding seeds |
| Open crafting | Left-click the cauldron while nearby |
| Craft an item | Select a recipe, then click Craft |
| Scroll through recipes | Mouse wheel / scrollbar |
| View current weather effects | Hover over the weather icon |
| Skip the tutorial | Click the Skip button |
| Toggle debug mode | T |
| Open / close the pause menu or dismiss the active dialog | Esc |
| Close the evaluation letter | Click Close, press Enter, or press Esc |

#### Additional Controls

| Action | Control |
| --- | --- |
| Skip the current cutscene | J |

#### Debug Controls

Press **T** to enable debug mode before using these controls.

| Action | Control |
| --- | --- |
| Toggle the FPS counter | F |
| Restart the game | R |
| Add 10 of every item and set material counts to 10 | 0 |
| Trigger a crow test cutscene | L |
| Toggle the Bézier preview | B |
| Advance to the next day | N |
| Switch between day and night | P |
| Toggle rain | Y |
| Toggle wind | U |
| Cycle through weather types | I |
| Switch the hotbar layout | Tab |
| Cycle camera zoom | Z |
| Toggle camera lock | C |

### Gameplay
Players build and maintain an elemental garden by collecting seeds, growing flowers, crafting items, and protecting their plants. As the garden develops, players unlock new biomes, collect materials, and craft decorations to improve their weekly evaluation and work toward an S grade.

#### Plant, Grow, and Expand
<img src="doc/images/m4_seeds.png" alt="Find seeds" width="400">
<img src="doc/images/m4_planting.png" alt="Planting Seed" width="400">
<img src="doc/images/m4_potion_throwing.png" alt="Throwing Potion" width="400">
<img src="doc/images/m4_produce_seeds.png" alt="Mature Flower Produce Seeds" width="400">

- **Collect and plant:** Explore to find seeds and plant them in the garden.
- **Prepare the terrain:** Throw elemental potions to create the matching terrain flowers need to grow. Plan flower placement to make efficient use of each potion’s affected area.
- **Reinvest resources:** Mature flowers continuously produce seeds, which players can use for more planting, crafting potions, and unlocking biomes.
- 
#### Protect and Reorganize
<img src="doc/images/m4_flowers_w_fences.png" alt="Protect flowers with fences" width="400">
<img src="doc/images/m4_mushroom_sleep.png" alt="Creature : Obstacle Creator" width="400">
<img src="doc/images/m4_slime.png" alt="Creature : Eater" width="400">
<img src="doc/images/m4_drainer.png" alt="Creature : Drainer" width="400">

- **Protect the garden:** Respond to creatures that threaten flowers or elemental terrain, and place fences to block their access.
- **Balance priorities:** Decide when to defend existing plants and when to focus on expansion, crafting, or exploration.
- **Refine the layout:** Use Flower Clearing Potions to remove flowers and make room for a better arrangement, sacrificing existing plants in exchange for improved placement.

#### Explore and Decorate
<img src="doc/images/m4_new_biome_4.png" alt="New Biomes" width="600">
<img src="doc/images/m4_locked_biomes.png" alt="Unlock biomes with 150 seeds" width="400">
<img src="doc/images/m4_decorations.png" alt="New Decorations" width="400">

- **Unlock biomes:** Spend 150 seeds to unlock each new biome.
- **Gather and craft:** Explore for new materials and use them to craft additional decorations.
- **Personalize and progress:** Build a more varied garden. Decoration count and variety contribute to the evaluation, making exploration necessary to achieve an S grade.
  
#### Evaluate and Improve
<img src="doc/images/m4_evaluation.png" alt="Evaluation Letter" width="600">
<img src="doc/images/m4_crow_and_letter.png" alt="Crow dropping letter" width="300">

- **Receive feedback:** A crow delivers weekly evaluations with five-star category ratings and an overall grade from F to A and S.
- **Plan improvements:** Use the evaluation to decide what to grow, protect, or decorate next.
- **Continue developing:** Keep improving the garden across multiple weeks, and save and load to continue progress across play sessions.

# Milestone 4

## Milestone Engagement Criteria
### Strategic Garden Planning

**Criterion:** Players should make meaningful decisions about where to plant flowers and how to use limited resources and elemental potions efficiently.

**How M4 satisfies it:** Flowers require matching elemental terrain to grow, while potions affect an area of the garden. These mechanics encourage players to plan flower placement and choose when and where to use potions.

**M4 changes and validation:** We added a Flower Clearing Potion that lets players destroy flowers they planted incorrectly or clear space to reorganize their garden. Clearing a flower sacrifices the existing plant, creating a trade-off between keeping its growth progress and improving the garden layout. Once players establish reliable seed production and accumulate enough seeds, replanting becomes more affordable, allowing them to use the potion to refine flower placement and plan their garden more strategically.

---
### Balanced Garden Protection

**Criterion:** Protecting the garden should provide a manageable challenge while leaving players time to plant, craft, and explore.

**How M4 satisfies it:** Creatures threaten the garden in different ways, requiring players to decide when to respond to threats and when to focus on developing their garden.

**M4 changes and validation:** We added fences that block creatures from entering the garden and delayed the appearance of Flower Eaters, giving players more time to plant, craft, and explore early in the game. Once players become familiar with the mechanics and collect enough seeds, they can use fences to protect their garden. These changes aim to create a more gradual introduction to garden protection while giving players greater control over how they defend their plants.

---
### Clear Goals and Rewarding Progression

**Criterion:** Players should understand what they are working toward and feel rewarded for developing and maintaining their garden.

**How M4 satisfies it:** Players receive recurring weekly evaluations delivered by a crow, allowing them to continue developing their garden and track their progress over time. Individual evaluation categories use five-star ratings, while an overall grade from F to A and S makes the garden’s current quality easy to understand and gives players a clear goal to work toward. New biomes introduce additional materials and decorations, encouraging collection and letting players create a more varied, personalized garden. Save and load support allows players to return to their existing garden and continue working toward an S grade across multiple sessions.

**M4 changes and validation:**

- **Ongoing progression:** Replaced the one-time score shown after a fixed gameplay period with recurring weekly evaluations, supporting continued play and improvement.
- **Clearer feedback:** Replaced numerical category scores with five-star ratings and the overall numerical score with a letter grade, making progress easier to interpret.
- **Rebalanced flower ratings:** Playtesting showed that the previous maximum of 20 flowers was too easy to reach. We increased the five-star requirement to 60 flowers and adjusted the half-star thresholds to 1, 3, 6, 10, 15, 21, 28, 36, 47, and 60, creating a more demanding progression toward the highest rating.
- **Expanded collection and customization:** Added biome materials and new decorations beyond torches and fences, giving players more items to collect and more ways to decorate their garden.

---
### Accessible Learning and Clear Feedback

**Criterion:** First-time players should be able to learn the essential mechanics and begin playing without outside instructions.

**How M4 satisfies it:** A crow guide introduces essential mechanics through step-by-step dialogue, helping players learn as they play. Persistent control hints, an always-visible hotbar, and a day/night indicator keep frequently needed information accessible. Weather explanations appear when players encounter new weather, while hover descriptions and an updated manual let them review information when needed. Audio feedback reinforces button presses, inventory interactions, and crow dialogue.

**M4 changes and validation:**

- **Guided onboarding:** Replaced lengthy text instructions with a crow NPC that explains mechanics through a more interactive, conversational introduction.
- **Reduced information overload:** Spread explanations across gameplay instead of covering everything in the initial tutorial. Weather effects are introduced when each weather type first appears. Playtesting showed that players discovered seeds on the ground through exploration, so we left this interaction for players to discover independently.
- **Accessible reference information:** Added control hints in the bottom-left corner, weather-effect descriptions when hovering over the weather indicator, and manual entries covering newly added features.
- **Streamlined item selection:** Previously, players had to press Q to view their inventory whenever they wanted to select an item. We replaced this repeated interaction with an always-visible eight-slot hotbar. Players can customize its contents through the full inventory.
- **Clearer time and interaction feedback:** Added a day/night UI to communicate the current time of day and sound feedback for button presses, opening the inventory, and crow dialogue.

---
### Exploration and Discovery

**Criterion:** Players should have meaningful reasons to explore beyond their garden and spend accumulated resources, with exploration contributing directly to long-term progression.

**How M4 satisfies it:** Decoration count and variety contribute to the garden’s evaluation. Achieving an S grade requires players to visit other biomes, collect new materials, and craft different decorations, connecting exploration to the game’s main progression goal. Unlocking each biome costs 150 seeds, giving players a substantial use for the seeds continuously produced by mature flowers. This creates additional goals and activities once players establish reliable seed production.

**M4 changes and validation:**

- **Stronger exploration incentives:** Earlier attempts encouraged exploration through seeds hidden beneath rocks and additional collectible materials, but these offered limited motivation to keep exploring. We added decoration count and variety to the rating criteria so that obtaining materials and crafting decorations from other biomes becomes necessary to achieve an S grade.
- **More uses for accumulated seeds:** Added biome unlock costs, allowing players to spend surplus seeds on access to new areas, materials, and decoration options.
- **Rebalanced unlock costs:** Playtesting showed that the original cost of 50 seeds became too easy to afford once players understood the game. We increased the cost to 150 seeds per biome to make unlocking new areas a more substantial progression goal.
- **Extended gameplay:** Biomes give players activities beyond maintaining an established garden, connecting continued seed production with exploration, collection, and customization.

## Milestone Required Elements

### User Input

- **UI Input Handling:** Input handlers prioritize active interfaces, including the full inventory, crafting menu, save/load dialogs, and evaluation letter. These interfaces consume their mouse events, preventing clicks from also triggering actions in the game world. Selecting an item from the hotbar similarly does not trigger placement or potion throwing.
- **Inventory and Hotbar Controls:** Hotbar selection and inventory assignment validate item indices. Inventory and crafting scrolling are clamped to valid ranges. Hotbar changes display confirmation messages; when all eight slots are occupied, adding another item replaces the final slot and reports the replacement.
- **Crow Dialogue and Evaluation:** During input-locked dialogue, mouse clicks advance dialogue pages or activate the available skip control without reaching world interactions. The evaluation letter consumes other input and can be closed using `Esc`, `Enter`, or its close button. The close button requires both the press and release to occur inside it.
- **Action Validation:**
    - Potion throwing requires a usable held item, an active aim, and a valid target within the garden. Additional throws are blocked while a potion is already in flight.
    - Decoration placement checks available quantity, placement range, and valid locations. Items are deducted only for successful placements.
    - Crafting checks all ingredients before consuming resources. Insufficient ingredients trigger a failure sound and a diagnostic message.
    - Biome unlocking checks the required seed type and quantity before deducting seeds. Insufficient seeds trigger visual feedback on the lock.
- **Context-Sensitive Controls:** `Esc` closes the active evaluation, dialog, manual, crafting interface, or inventory, or toggles the pause menu as appropriate. Priority checks and early returns ensure that one press does not activate multiple actions. These actions are processed on key release to avoid repeated activation while held.
- **Movement Handling:** Movement is recalculated from currently held keys each update instead of accumulating velocity through key events. Opposing directions cancel, and diagonal input is normalized. Movement is stopped while crafting or during input-locked cutscenes.

### Memory Management

- **Tools used:**
  - **Entity logger:** an in-game logger prints the entity, render-request, raindrop and snowflake counts every 5 s.
  - **Leak detection:** the MSVC debug heap (`_CrtSetDbgFlag` with `_CRTDBG_LEAK_CHECK_DF` in `main.cpp`) lists any allocation still unfreed when the game exits.
  - **Code review:** we read through every resource load and free.
- **Test:** two play sessions of about 10 minutes each (Windows, Debug build), covering:
  - every weather type, cycled twice;
  - day/night skips with enemies spawning and digging;
  - planting, crafting and potion throwing;
  - opening and closing menus, debug mode, and save, load and restart.
- **Results:**
  - **No growth:** the entity count stays flat at about 10,340 (10,000 of those are the fixed grass tiles).
  - **Temporary increases go back down:** weather particles (capped at 1000 raindrops and 900 snowflakes), the crafting menu (about +70 UI entities) and debug collider lines (about +190) all raise the count briefly. Every one returns to the same baseline once it ends, including after two full weather cycles.
  - **Leak check:** exiting the game normally reported no memory leaks.
- **Issue found and fixed:** `rain_sound` and `wind_sound` were loaded twice in `WorldSystem::create_window()`. The second load overwrote the pointers, so the first two sounds were never freed. We removed the duplicate loads. This happens inside SDL_mixer, so the MSVC leak check couldn't see it; we found it by reading the code.
- **Other measures added since M3:**
  - **Snow:** snowflakes are capped (`MAX_SNOWFLAKES`), recycled like rain, and cleared immediately when the weather changes.
  - **Lightning:** lightning bolts and sparks remove themselves when their timer runs out.
  - **Bézier animations:** finished animations are pruned whenever a new one is added, so the list doesn't keep growing.
  - **Biome texture:** the biome map texture is only created once and updated on later games, not recreated.
  - **Restart/load:** restarting or loading removes every entity before the new world is built, so nothing carries over or doubles up.

### Realtime Performance

- **What was profiled:**
  - **Profiler:** Very Sleepy (sampling profiler), on a RelWithDebInfo build.
  - **Scenario:** ~130 s sessions of a stress test: thunderstorm with 1000 rain particles, cycling every weather, opening the inventory and crafting menus, and enemies active.
  - **Frame logger:** we also added an in-game logger that prints the average and worst frame time every 5 s, and a `[hitch]` line for any frame over 50 ms.
  - **Test machine:** Intel integrated GPU, vsync at 60 Hz.
- **Findings:**
  - **Frame rate:** the game holds a 16.7 ms average frame time (60 FPS) in every weather, including 1000 instanced rain particles.
  - **Headroom:** the main thread spent ~79% of each frame waiting for vsync, so actual game work was ~3.5 ms per frame.
  - **Top costs:**
    - **`drawShadow` (4.9%):** looped over every render request, including 10,000 grass tiles, with two hash lookups each before skipping them.
    - **`gl_has_errors` (3.7%):** `glGetError` forced the CPU to wait for the GPU every frame.
    - **`GrassInstancedDraw` (2.4%):** looked up each of the 10,000 tile positions every frame.
    - **`PhysicsSystem::step` (1.3%):** ran weather-particle lookups on every entity, even ones that never move.
- **Changes:**
  - **Shadows:** `drawShadow` now walks the render request array directly and skips grass, UI and ground layers before any lookup.
  - **GL error checks:** `gl_has_errors` now only runs in Debug builds (`#ifndef NDEBUG`).
  - **Grass:** tile positions are calculated from row/column (same formula as `createGarden`) instead of looked up.
  - **Physics:** skips entities with zero velocity before any lookups.
- **Impact:**
  - **`drawShadow`:** 4.9% → 2.6%.
  - **`gl_has_errors`:** 3.7% → 0%.
  - **`GrassInstancedDraw`:** 2.4% → 1.1%.
  - **`PhysicsSystem::step`:** 1.3% → 0.5%.
  - **Overall:** hash-map lookups overall dropped 72%, and total game work per frame went from ~21% to ~17% of the frame (~3.5 ms → ~2.8 ms), about 20% less CPU per frame.
- **Remaining issues:**
  - **Loading:** loading or starting a game causes a one-time 100–260 ms frame while the world is built (10,000 tiles plus biome generation).
  - **Rare hitch:** One 66 ms frame was observed during normal play while mushroom creatures were digging. A full navigation-grid rebuild after digging is a suspected cause, but this has not been confirmed.
  - **Dropped frames:** occasional single dropped frames (30–34 ms).
  - **Draw calls:** the largest remaining cost is one draw call per sprite in `drawTexturedMesh`, which sprite batching could reduce in future.

## Milestone Creative Features

### [1] Simple rendering effects - [Basic]

- **Implemented by:** All
- **Overview:** Shader uniforms change how the game looks based on time, player input and game events. Sprites glow and pulse, the world is tinted by the weather, lightning flashes the screen, heatwaves make the screen shimmer, night turns everything blue, and placement previews turn green or red depending on whether the spot is valid.
- **Implementation:**
  - **Glow:** The textured shader adds a glow colour on top of the sprite, controlled by `glow` and `glow_colour` uniforms. Each frame, the VFX system either pulses the glow up and down over time or fades it to a target value. The tutorial uses this to point out important objects.
  - **Weather tint and lightning:** Every sprite is blended toward an overhead colour (`OVERHEAD_COLOUR` / `OVERHEAD_STRENGTH`), which eases to a different colour for each weather. When lightning strikes, the tint jumps to white and quickly fades back.
  - **Fog:** A `fog_amount` uniform fades fog in and out with the weather. The post-processing shader also draws a fog wall around the player with a noisy edge. The tutorial ending opens it up by growing its radius.
  - **Heatwave shimmer:** During a heatwave, the screen texture coordinates are offset by small sine waves driven by a `time` uniform. The shimmer is stronger near the bottom of the screen, like heat rising off the ground.
  - **Day/night:** A `night_darkness` value is calculated from the time of day, smoothly fading at dawn and dusk. It blends the whole screen toward a dark blue at night.
  - **Placement preview:** When holding something to place, the preview under the mouse is tinted green if the spot is valid and red if not, updating as the mouse moves.
  - **Fades and scrolling:** An `alpha_mul` uniform fades trees out when the player walks behind them and fades objects in or out during cutscenes. The tutorial's rune strips scroll their texture by moving a `uv_offset` uniform over time.

### [27] Story elements - [Basic]

- **Implemented by:** Joaquin (cutscenes & text) & Jia (Text Panels)
- **Overview:** The story is told through cutscenes and dialogue with the Crow. The game starts at a fogged-in altar where the Crow guides the player through growing one flower of each element. When they bloom, the altar bursts, the fog clears, the camera tours the biomes, and the Crow steals the player's seeds and flies off, starting the main game. Later, the Crow returns with weekly evaluation letters and explains new weather when it first appears.
- **Implementation:**
  - **Cutscene system:** A cutscene is a list of steps such as saying a line, waiting, moving a character (in a straight line or along a Bézier curve), moving or zooming the camera, fading the screen, or animating any value. Steps run one after another, or at the same time when grouped with `with()`, and movements ease in and out so they look smooth.
  - **Story scripts:** The intro, the tutorial and the finale are all written as cutscenes. The finale takes the player's seeds, attaches them to the Crow, plays the altar burst with screen shake, opens the fog and runs the biome tour before giving control back.
  - **Dialogue box:** Lines show in a panel with the Crow's nametag. Text wraps to fit the box and splits into pages, and the player clicks to continue. There's an optional Skip button. Black bars slide in at the top and bottom whenever a cutscene takes control.
  - **Crow voice:** Each line plays short babble sounds, about one for every two words, picked at random from 40 clips and ending on a special end sound.
  - **Recurring visits:** Crow visits are queued and play when the player is free. They include the intro letter, weekly evaluation letters (the letter floats down along a Bézier curve and opens a rating screen), and a one-time tip the first time rain, wind or sun appears. Progress flags make sure each tip only plays once, and they're kept in the save file.
  - **Text rendering:** Fonts (PixelifySans and PressStart2P) are loaded with FreeType, and text is drawn one character at a time using each character's size and spacing.

### [9] Complex prescribed motion - [Basic]

- **Implemented by:** Jia
- **Overview:** Bézier motion is used during the crow's weekly evaluation delivery, when the letter follows a curved path before opening the garden rating screen. Nonlinear timing changes the animation's speed, creating smooth acceleration and deceleration.
- **How to observe:** Play until the crow delivers a weekly evaluation letter and watch the letter's curved flight before the evaluation screen opens.
- **Implementation:**
    - **Bézier spline path:** The motion path is defined using Bezier control points. The start and end points determine where the object begins and finishes, while the intermediate control points shape the curve.
    - **Position interpolation:** During each update, the Bézier function evaluates the object's position using a parameter between `0` and `1`, moving it smoothly along the curved path.
    - **Nonlinear timing:** Elapsed time is normalized by the animation duration and passed through a nonlinear timing function before being used as the Bezier parameter.
    - **Variable speed:** The timing function changes how quickly the parameter advances, allowing the object to accelerate and decelerate during the animation.
    - **Combined motion:** The Bezier spline controls the shape of the trajectory, while the timing function controls progression along it. Together, they produce smooth, curved motion with varying speed.

### [26] Numerous sophisticated integrated assets - [Basic]

- **Implemented by:** Asher / Joaquin
- **Overview:** The game plays sound effect for player actions, AI, weather and different UI, so players hear what happened and have a better experience in game.
- **Implementation:**
    - Loading: Each sound is loaded once when the game starts and played whenever its action happens.
    - Music fading: While the crow is talking or the crafting menu is open, the background music will fade down to 1/3 of its volume so the moment sound is more stand out. When its over, they will fade back in. Each frame, the volume moves a small step toward its target volume: `volume = volume - (1 - 1/3) * frame_time / 300 ms` while fading out and `1000 ms` for fading in.
    - Random sounds for repeated actions: Action that happen often, such as item colleciton, crow dialogue, has several verions of their sound, and one is picked at random each time, so they don’t feel repetitive.
 
### [28] Procedural map generation - [Basic]
- **Implemented by:** Sachleen
- **Overview:** Every new game generates a different map. The four corner biomes get new organic shapes each playthrough, and the garden and biomes are filled with randomly placed objects and scenery. The map comes from one seed stored in the save file, so loading rebuilds the same world.
- **Implementation:**
  - **Random seed:** A new game picks a random seed, and each biome derives its own seed from it. The seed is saved, so loading regenerates the same map.
  - **Biome shapes:** Based on Red Blob Games' "terrain from noise" approach, each tile's distance from its biome's corner is compared against a threshold pushed in and out by 3-octave value noise, giving each biome an uneven, organic edge. A core area near each corner is always included.
  - **Connectivity check:** Flood fills from each corner and from the garden centre remove biome pieces cut off from their corner and fill garden pockets trapped inside a biome, so every area stays connected.
  - **Smooth edges:** The tile map is blurred into a texture that the ground and fog shaders blend with, so biome edges look soft instead of square.
  - **Object placement:** Garden objects are scattered with spacing rules that keep them away from the altar and biomes. Biome objects and scenery are only placed where their whole footprint fits inside the biome, so nothing hangs over an edge.

## Milestone Screenshots

### Full Inventory and Customizable Hotbar

<img src="doc/images/m4_inventory.png" alt="Inventory" width="600">
<img src="doc/images/m4_hotbar.png" alt="Hotbar" width="300">

The full inventory lets players browse items and customize their eight-slot hotbar.

### Expanded Crafting Interface

<img src="doc/images/m4_crafting_more_decorations.png" alt="Dveloped crafting ui with more decorations" width="600">

The updated crafting UI includes new decoration recipes and displays available resources.

### Crow and Letter Delivery

<img src="doc/images/m4_crow_and_letter.png" alt="Crow dropping letter" width="300">

The crow delivers weekly evaluation letters with a new throwing animation.

### Crow Dialogue Interface

<img src="doc/images/m4_crow_dialogue.png" alt="Crow Dialogue UI" width="600">

The crow guides players through step-by-step dialogue and contextual explanations.

### Weekly Garden Evaluation

<img src="doc/images/m4_evaluation.png" alt="Weekly Garden Evaluation" width="600">

Weekly star ratings and an overall letter grade help players track their garden’s progress.

### Expanded Garden Decorations

<img src="doc/images/m4_decorations.png" alt="More Decorations" width="600">

New placeable decorations give players more ways to personalize their garden.

### Improved Gameplay UI

<img src="doc/images/m4_developed_ui.png" alt="Developed Gameplay UI" width="600">

The updated UI displays the day, time, and weather in the top-left, control hints in the bottom-left, and an always-visible hotbar in the bottom-right.

### Biome Unlocking

<img src="doc/images/m4_locked_biomes.png" alt="Unlocking Biomes with 150 seeds" width="600">

Players spend 150 seeds to unlock each biome, gaining access to new materials and decoration options.

### Forest Biome

<img src="doc/images/m4_new_biome_1.png" alt="Forest Biome" width="600">

A forest-themed area featuring dense greenery, trees, and woodland decorations.

### Crystal Biome

<img src="doc/images/m4_new_biome_2.png" alt="Crystal Biome" width="600">

A rocky area featuring colorful crystal formations and crystal-themed decorations.

### Ocean Biome

<img src="doc/images/m4_new_biome_3.png" alt="Ocean Biome" width="600">

An ocean-themed area featuring water effects, coral, and underwater decorations.

### Space Biome

<img src="doc/images/m4_new_biome_4.png" alt="Space Biome" width="600">

A space-themed area featuring a starry background, planets, and cosmic decorations.

### Heatwave Weather
<img src="doc/images/m4_heatwave.png" alt="Heatwave" width="400">

Heatwave weather adds a warm tint and heat distortion across the garden.

### Snow Weather

<img src="doc/images/m4_snow.png" alt="Snow" width="400">

Snow weather introduces falling snowflakes and a cool tint across the garden.

### Thunderstorm Weather

<img src="doc/images/m4_thunder.png" alt="Thunderstorm" width="300">

Thunderstorm weather combines rain, fog, and bright lightning strikes.

## Test Plan

The test plan document for milestone 4 is available here:

[View Test Plan](./doc/m4_test-plan.pdf)


---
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
    - **Water plant boost**: While it rains, each matching elemental flower produces twice as many seeds. Each plant gets the boost during rain.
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
