#include "score_system.hpp"
#include "tiny_ecs_registry.hpp"
#include <set>

namespace
{
    // Minimum flower count for each half-star step
    constexpr int FLOWER_RATING_THRESHOLDS[] = {
        // 1, 2, 4, 5, 8, 10, 13, 15, 18, 20
		1, 3, 6, 10, 15, 21, 28, 36, 47, 60
    };

	// Index: number of represented elements, from 0 to 4
	constexpr int ELEMENT_VARIETY_RATINGS[] = {
        0, 3, 5, 8, 10
    };

	constexpr int DECORATION_QUANTITY_THRESHOLDS[] = {
		1, 3, 6, 11, 16, 22, 29, 36, 43, 50
	};

	constexpr int DECORATION_VARIETY_THRESHOLDS[] = {
		1, 3, 5, 8, 11, 15, 19, 24, 30, 35
	};

	// Total Grade
	struct GradeThreshold {
		float minimum_score;
		const char* grade;
	};

	constexpr GradeThreshold GRADE_THRESHOLDS[] = {
		{100.f, "S"},
		{ 90.f, "A"},
		{ 75.f, "B"},
		{ 55.f, "C"},
		{ 30.f, "D"},
		{ 10.f, "E"},
		{  0.f, "F"}
	};
}

void ScoreSystem::reset()
{
	sprouts = 0, buds = 0, matures = 0;
	blue = 0, red = 0, yellow = 0, white = 0;
	debris_broken = 0;
	eaters_shooed = 0;
	creators_slept = 0;
	flowers_lost = 0;
	decoration_count = 0;
	decoration_variety_count = 0;
}

void ScoreSystem::count_flowers(bool is_holding_object, Entity held_object)
{
	sprouts = 0, buds = 0, matures = 0;
	blue = 0, red = 0, yellow = 0, white = 0;
	for (Entity f : registry.flowers.entities)
	{
		if (is_holding_object && f == held_object)
			continue; // held 

		const Flower &fl = registry.flowers.get(f);
		if (fl.stage == GrowthStage::SPROUT) {
			sprouts++;
		}
		else if (fl.stage == GrowthStage::BUD) {
			buds++;
		}
		else {
			matures++;
		}

		switch (fl.required_element)
		{
			case Element::WATER:blue++;break;
			case Element::FIRE:red++;break;
			case Element::LIGHTNING:yellow++;break;
			case Element::ICE:white++;break;
			default: break;
		}
	}
}

void ScoreSystem::count_decorations(bool is_holding_object, Entity held_object)
{
	decoration_count = 0;
	decoration_variety_count = 0;

	std::set<ItemType> decoration_types;

	// Fences and wood paths
	for (Entity entity : registry.placedDecorations.entities){
		if (is_holding_object && entity == held_object)
			continue; // held 
		
		if (registry.previewPlacement.has(entity))
            continue;

		const DecorationType type = registry.placedDecorations.get(entity).type;

		switch (type){
			case DecorationType::FENCE:
				decoration_count += 0.25;
				decoration_types.insert(ItemType::FENCE);
				break;

			case DecorationType::FENCE_GATE:
				decoration_count++;
				decoration_types.insert(ItemType::FENCE_GATE);
				break;

			case DecorationType::WOOD_PATH:
				decoration_count += 0.25;
				decoration_types.insert(ItemType::WOOD_PATH);
				break;

			case DecorationType::BED:
				decoration_count++;
				decoration_types.insert(ItemType::BED);
				break;

			case DecorationType::STONE_POT:
				decoration_count++;
				decoration_types.insert(ItemType::STONE_POT);
				break;

			case DecorationType::CHRISTMAS_TREE:
				decoration_count++;
				decoration_types.insert(ItemType::CHRISTMAS_TREE);
				break;

			case DecorationType::WOOD_BENCH:
				decoration_count++;
				decoration_types.insert(ItemType::WOOD_BENCH);
				break;

			case DecorationType::PICNIC_BASKET:
				decoration_count++;
				decoration_types.insert(ItemType::PICNIC_BASKET);
				break;

			case DecorationType::PICNIC_BLANKET:
				decoration_count++;
				decoration_types.insert(ItemType::PICNIC_BLANKET);
				break;

			case DecorationType::STONE_BENCH:
				decoration_count++;
				decoration_types.insert(ItemType::STONE_BENCH);
				break;

			case DecorationType::PRAYER_STATUE:
				decoration_count++;
				decoration_types.insert(ItemType::PRAYER_STATUE);
				break;

			case DecorationType::POND:
				decoration_count++;
				decoration_types.insert(ItemType::POND);
				break;

			case DecorationType::BIRDHOUSE:
				decoration_count++;
				decoration_types.insert(ItemType::BIRDHOUSE);
				break;

			case DecorationType::FLOATING_CRYSTAL:
				decoration_count++;
				decoration_types.insert(ItemType::FLOATING_CRYSTAL);
				break;

			case DecorationType::FROG_STATUE:
				decoration_count++;
				decoration_types.insert(ItemType::FROG_STATUE);
				break;

			case DecorationType::ORB_MAN_STATUE:
				decoration_count++;
				decoration_types.insert(ItemType::ORB_MAN_STATUE);
				break;

			case DecorationType::BANNER_CROW:
				decoration_count++;
				decoration_types.insert(ItemType::BANNER_CROW);
				break;

			case DecorationType::BANNER_CRYSTAL:
				decoration_count++;
				decoration_types.insert(ItemType::BANNER_CRYSTAL);
				break;

			case DecorationType::BANNER_HEART:
				decoration_count++;
				decoration_types.insert(ItemType::BANNER_HEART);
				break;

			case DecorationType::BANNER_MUSHROOM:
				decoration_count++;
				decoration_types.insert(ItemType::BANNER_MUSHROOM);
				break;

			case DecorationType::BANNER_SPACE:
				decoration_count++;
				decoration_types.insert(ItemType::BANNER_SPACE);
				break;

			case DecorationType::BANNER_SQUID:
				decoration_count++;
				decoration_types.insert(ItemType::BANNER_SQUID);
				break;

			case DecorationType::CRYSTAL_BALL:
				decoration_count++;
				decoration_types.insert(ItemType::CRYSTAL_BALL);
				break;

			case DecorationType::CRYSTAL_SHELF:
				decoration_count++;
				decoration_types.insert(ItemType::CRYSTAL_SHELF);
				break;

			case DecorationType::RUNE_STONE:
				decoration_count++;
				decoration_types.insert(ItemType::RUNE_STONE);
				break;

			case DecorationType::THRONE:
				decoration_count++;
				decoration_types.insert(ItemType::THRONE);
				break;

			case DecorationType::WELL:
				decoration_count++;
				decoration_types.insert(ItemType::WELL);
				break;

			case DecorationType::SILVER_FIRE_TROPHY:
				decoration_count++;
				decoration_types.insert(ItemType::SILVER_FIRE_TROPHY);
				break;

			case DecorationType::SILVER_ICE_TROPHY:
				decoration_count++;
				decoration_types.insert(ItemType::SILVER_ICE_TROPHY);
				break;

			case DecorationType::SILVER_LIGHTNING_TROPHY:
				decoration_count++;
				decoration_types.insert(ItemType::SILVER_LIGHTNING_TROPHY);
				break;

			case DecorationType::SILVER_WATER_TROPHY:
				decoration_count++;
				decoration_types.insert(ItemType::SILVER_WATER_TROPHY);
				break;

			case DecorationType::GOLD_FIRE_TROPHY:
				decoration_count++;
				decoration_types.insert(ItemType::GOLD_FIRE_TROPHY);
				break;

			case DecorationType::GOLD_ICE_TROPHY:
				decoration_count++;
				decoration_types.insert(ItemType::GOLD_ICE_TROPHY);
				break;

			case DecorationType::GOLD_LIGHTNING_TROPHY:
				decoration_count++;
				decoration_types.insert(ItemType::GOLD_LIGHTNING_TROPHY);
				break;

			case DecorationType::GOLD_WATER_TROPHY:
				decoration_count++;
				decoration_types.insert(ItemType::GOLD_WATER_TROPHY);
				break;

			default:
				break;
        }
	}

	// Torches
	for (Entity entity : registry.torches.entities){
		if (is_holding_object && entity == held_object)
			continue; // held 
		
		if (registry.previewPlacement.has(entity))
            continue;

		const Torch& torch = registry.torches.get(entity);

		if (!torch.placed)
            continue;	// Only count placed torches

		
		if (!registry.renderRequests.has(entity))
            continue;

        const RenderRequest& request = registry.renderRequests.get(entity);

        if (request.used_effect == EFFECT_ASSET_ID::TORCH || request.layer != RENDER_LAYER::WORLD)
			continue; // Ignore torches for light effect

		decoration_count++;

		switch (torch.element){
		case Element::FIRE:
			decoration_types.insert(ItemType::TORCH_FIRE);
			break;

		case Element::ICE:
			decoration_types.insert(ItemType::TORCH_ICE);
			break;

		case Element::WATER:
			decoration_types.insert(ItemType::TORCH_WATER);
			break;

		case Element::LIGHTNING:
			decoration_types.insert(ItemType::TORCH_LIGHTNING);
			break;

		default:
			break;
		}
	}

	decoration_variety_count = static_cast<int>(decoration_types.size());
}

int ScoreSystem::flower_rating() const
{
    const int flower_count = sprouts + buds + matures;

    int rating = 0;

    for (const int threshold : FLOWER_RATING_THRESHOLDS){
        if (flower_count < threshold)
			break;

        rating++;
    }

    return rating;
}

int ScoreSystem::element_variety_rating() const
{
    const int element_count =
        (blue > 0) +
        (red > 0) +
        (yellow > 0) +
        (white > 0);

    return ELEMENT_VARIETY_RATINGS[element_count];
}

int ScoreSystem::decoration_rating() const
{
    int rating = 0;

    for (const int threshold : DECORATION_QUANTITY_THRESHOLDS){
        if (decoration_count < threshold)
			break;

        rating++;
    }

    return rating;
}

int ScoreSystem::decoration_variety_rating() const
{
    int rating = 0;

    for (const int threshold : DECORATION_VARIETY_THRESHOLDS){
        if (decoration_variety_count < threshold)
            break;

        ++rating;
    }

    return rating;
}

// int ScoreSystem::flower_score() const
// {
// 	return sprouts * SPROUT_SCORE + buds * BUD_SCORE + matures * MATURE_SCORE;
// }

// int ScoreSystem::colour_bonus() const
// {
// 	if (blue > 0 && red > 0 && yellow > 0 && white > 0)
// 		return ALL_COLOURS_BONUS;
// 	return 0;
// }

// int ScoreSystem::debris_score() const
// {
// 	return debris_broken * DEBRIS_SCORE;
// }

// int ScoreSystem::shoo_score() const
// {
// 	return eaters_shooed * SHOO_SCORE;
// }

// int ScoreSystem::sleep_score() const
// {
// 	return creators_slept * SLEEP_SCORE;
// }

// int ScoreSystem::flower_lost_score() const
// {
// 	return flowers_lost * FLOWER_LOST_SCORE;
// }

float ScoreSystem::total_score() const
{
	const int rating_sum = 
		flower_rating() + element_variety_rating() +
		decoration_rating() + decoration_variety_rating();

    return static_cast<float>(rating_sum) * 2.5f;
}

std::string ScoreSystem::evaluation_grade() const
{
    const float score = total_score();

    for (const GradeThreshold& threshold : GRADE_THRESHOLDS){
        if (score >= threshold.minimum_score)
            return threshold.grade;
    }

    return "F";
}
