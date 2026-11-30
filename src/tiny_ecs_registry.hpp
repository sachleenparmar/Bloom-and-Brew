#pragma once
#include <vector>

#include "tiny_ecs.hpp"
#include "components.hpp"

class ECSRegistry
{
	// Callbacks to remove a particular or all entities in the system
	std::vector<ContainerInterface *> registry_list;

public:
	// Manually created list of all components this game has
	// TODO: A1 add a LightUp component
	ComponentContainer<DeathTimer> deathTimers;
	ComponentContainer<Motion> motions;
	ComponentContainer<Collision> collisions;
	ComponentContainer<Player> players;
	ComponentContainer<Mesh *> meshPtrs;
	ComponentContainer<RenderRequest> renderRequests;
	ComponentContainer<ScreenState> screenStates;
	ComponentContainer<DebugComponent> debugComponents;
	ComponentContainer<vec3> colors;

	/* Added for Bloom & Brew */
	ComponentContainer<GrassTile> grassTiles;
	// ComponentContainer<SoilTile> soilTiles;
	ComponentContainer<Potion> potions;
	ComponentContainer<Torch> torches;
	ComponentContainer<Fence> fences;
	ComponentContainer<FenceGate> fenceGates;
	ComponentContainer<DecoPath> decoPaths;
	ComponentContainer<PlacedDecoration> placedDecorations;
	ComponentContainer<Flower> flowers;
	ComponentContainer<Object> objects;
	ComponentContainer<Rock> rocks;
	ComponentContainer<Mushroom> mushrooms;
	ComponentContainer<Tree> trees;
	ComponentContainer<Branch> branches;
	ComponentContainer<Breakable> breakables;
	ComponentContainer<Collider> colliders;
	ComponentContainer<Solid> solids;
	ComponentContainer<Pulse> pulses;
	ComponentContainer<Seed> seeds;
	ComponentContainer<Material> materials;
	ComponentContainer<RainDrop> rainDrops;
	ComponentContainer<WindStreak> windStreaks;
	ComponentContainer<Snowflake> snowflakes;
	ComponentContainer<LightningBolt> lightningBolts;
	ComponentContainer<CraftingTable> craftingTables;
	ComponentContainer<CraftingMenu> craftingMenus;
	ComponentContainer<CraftingButton> craftingButtons;
	ComponentContainer<RadialSlot> radialSlots;
	ComponentContainer<RingDot> ringDots;
	ComponentContainer<RangeDot> rangeDots;
	ComponentContainer<PlantEater> plantEaters;
	ComponentContainer<PlantClaim> plantClaims;
	ComponentContainer<ObstacleCreator> obstacleCreators;
	ComponentContainer<BiomeCreator> biomeCreators;
	ComponentContainer<BiomeDecor> biomeDecors;
	ComponentContainer<BiomeObject> biomeObjects;
	ComponentContainer<Path> paths;
	ComponentContainer<Shooable> shooables;
	ComponentContainer<Feedable> feedables;
	ComponentContainer<ThrowingDotPreview> previewDots;
	ComponentContainer<ThrowingElementPreview> previewThrowing;
	ComponentContainer<PlacementPreview> previewPlacement;
	ComponentContainer<BreakablePreview> breakablePreviews;
	ComponentContainer<PickupPreview> previewPickup;
	ComponentContainer<FeedPreview> previewFeed;
	ComponentContainer<CollisionMesh> collisionMeshes;
	ComponentContainer<Animation> animations;
	ComponentContainer<Selectable> selectables;
	ComponentContainer<ScreenSpaceUI> screenSpaceUIs;
	ComponentContainer<SortFollow> sortFollows;
	ComponentContainer<Height> heights;
	ComponentContainer<OcclusionFade> occlusionFades;
	ComponentContainer<Crow> crows;
	ComponentContainer<DripDrop> dripDrops;
	ComponentContainer<Fade> fades;
	ComponentContainer<Glow> glows;
	ComponentContainer<UVScroll> uvScrolls;

	// constructor that adds all containers for looping over them
	// IMPORTANT: Don't forget to add any newly added containers!
	ECSRegistry()
	{
		// TODO: A1 add a LightUp component
		registry_list.push_back(&deathTimers);
		registry_list.push_back(&motions);
		registry_list.push_back(&collisions);
		registry_list.push_back(&players);
		registry_list.push_back(&meshPtrs);
		registry_list.push_back(&renderRequests);
		registry_list.push_back(&screenStates);
		registry_list.push_back(&debugComponents);
		registry_list.push_back(&colors);
		

		/* Added for Bloom & Brew */
		registry_list.push_back(&grassTiles);
		// registry_list.push_back(&soilTiles);
		registry_list.push_back(&potions);
		registry_list.push_back(&torches);
		registry_list.push_back(&fences);
		registry_list.push_back(&fenceGates);
		registry_list.push_back(&decoPaths);
		registry_list.push_back(&placedDecorations);
		registry_list.push_back(&flowers);
		registry_list.push_back(&objects);
		registry_list.push_back(&rocks);
		registry_list.push_back(&mushrooms);
		registry_list.push_back(&trees);
		registry_list.push_back(&branches);
		registry_list.push_back(&breakables);
		registry_list.push_back(&colliders);
		registry_list.push_back(&solids);
		registry_list.push_back(&pulses);
		registry_list.push_back(&seeds);
		registry_list.push_back(&materials);
		registry_list.push_back(&rainDrops);
		registry_list.push_back(&windStreaks);
		registry_list.push_back(&snowflakes);
		registry_list.push_back(&lightningBolts);
		registry_list.push_back(&craftingTables);
		registry_list.push_back(&craftingMenus);
		registry_list.push_back(&craftingButtons);
		registry_list.push_back(&radialSlots);
		registry_list.push_back(&ringDots);
		registry_list.push_back(&rangeDots);
		registry_list.push_back(&plantEaters);
		registry_list.push_back(&plantClaims);
		registry_list.push_back(&obstacleCreators);
		registry_list.push_back(&biomeCreators);
		registry_list.push_back(&biomeDecors);
		registry_list.push_back(&biomeObjects);
		registry_list.push_back(&paths);
		registry_list.push_back(&shooables);
		registry_list.push_back(&feedables);
		registry_list.push_back(&previewDots);
		registry_list.push_back(&previewThrowing);
		registry_list.push_back(&previewPlacement);
		registry_list.push_back(&breakablePreviews);
		registry_list.push_back(&previewPickup);
		registry_list.push_back(&previewFeed);
		registry_list.push_back(&collisionMeshes);
		registry_list.push_back(&animations);
		registry_list.push_back(&selectables);
		registry_list.push_back(&screenSpaceUIs);
		registry_list.push_back(&sortFollows);
		registry_list.push_back(&heights);
		registry_list.push_back(&occlusionFades);
		registry_list.push_back(&crows);
		registry_list.push_back(&dripDrops);
		registry_list.push_back(&fades);
		registry_list.push_back(&glows);
		registry_list.push_back(&uvScrolls);
	}

	void clear_all_components()
	{
		for (ContainerInterface *reg : registry_list)
			reg->clear();
	}

	void list_all_components()
	{
		printf("Debug info on all registry entries:\n");
		for (ContainerInterface *reg : registry_list)
			if (reg->size() > 0)
				printf("%4d components of type %s\n", (int)reg->size(), typeid(*reg).name());
	}

	void list_all_components_of(Entity e)
	{
		printf("Debug info on components of entity %u:\n", (unsigned int)e);
		for (ContainerInterface *reg : registry_list)
			if (reg->has(e))
				printf("type %s\n", typeid(*reg).name());
	}

	void remove_all_components_of(Entity e)
	{
		for (ContainerInterface *reg : registry_list)
			reg->remove(e);
	}
};

extern ECSRegistry registry;