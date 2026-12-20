#pragma once

#include <vector>

#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Collectible/CollectibleType.h"

struct LootEntry
{
	CollectibleType itemType = CollectibleType::Coin;
	int minCount = 1;
	int maxCount = 1;
	float dropChance = 1.f;
};

namespace ChestConfig
{
	constexpr sf::Vector2f COLLISION_SIZE = { 48.f, 40.f };
	constexpr sf::Vector2f INTERACTION_PADDING = { 12.f, 8.f };
	constexpr float DROP_HORIZONTAL_SPACING = 34.f;

	inline const std::vector<LootEntry> DEFAULT_LOOT_TABLE = {
		{ CollectibleType::Coin, 3, 3, 1.f },
		{ CollectibleType::HealPotion, 1, 1, 1.f }
	};
}
