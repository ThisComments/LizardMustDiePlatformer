#pragma once

#include "Domain/Model/Collectible/Collectible.h"

namespace CollectibleConfig
{
	constexpr CollectibleSpec COIN_SPEC = {
		.hitboxSize = { 40.f, 40.f },
		.visualId = VisualId::Coin,
		.effect = {
			.type = CollectibleEffectType::Score,
			.value = 10.f,
			.duration = 0.f
		}
	};

	constexpr CollectibleSpec GEM_SPEC = {
		.hitboxSize = { 40.f, 40.f },
		.visualId = VisualId::Gem,
		.effect = {
			.type = CollectibleEffectType::Score,
			.value = 50.f,
			.duration = 0.f
		}
	};

	constexpr CollectibleSpec SPEED_POTION_SPEC = {
		.hitboxSize = { 40.f, 40.f },
		.visualId = VisualId::SpeedPotion,
		.effect = {
			.type = CollectibleEffectType::SpeedBoost,
			.value = 1.5f,
			.duration = 5.f
		}
	};

	constexpr const CollectibleSpec& GetSpec(const CollectibleType type)
	{
		switch (type)
		{
			case CollectibleType::Coin:
				return COIN_SPEC;

			case CollectibleType::Gem:
				return GEM_SPEC;

			case CollectibleType::SpeedPotion:
				return SPEED_POTION_SPEC;
		}

		return COIN_SPEC;
	}
}
