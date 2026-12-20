#pragma once

#include "Domain/Model/Collectible/Collectible.h"

namespace CollectibleConfig
{
	constexpr CollectibleSpec COIN_SPEC = {
		.type = CollectibleType::Coin,
		.hitboxSize = { 40.f, 40.f },
		.visualId = VisualId::Coin,
		.pickupMode = PickupMode::Touch,
		.useMode = CollectibleUseMode::Immediate,
		.effect = {
			.type = EffectType::Score,
			.value = 10.f,
			.duration = 0.f
		}
	};

	constexpr CollectibleSpec SPEED_POTION_SPEC = {
		.type = CollectibleType::SpeedPotion,
		.hitboxSize = { 40.f, 40.f },
		.visualId = VisualId::SpeedPotion,
		.pickupMode = PickupMode::Interact,
		.useMode = CollectibleUseMode::Immediate,
		.effect = {
			.type = EffectType::SpeedBoost,
			.value = 1.5f,
			.duration = 5.f
		}
	};

	constexpr CollectibleSpec HEAL_POTION_SPEC = {
		.type = CollectibleType::HealPotion,
		.hitboxSize = { 40.f, 40.f },
		.visualId = VisualId::HealPotion,
		.pickupMode = PickupMode::Interact,
		.useMode = CollectibleUseMode::Inventory,
		.effect = {
			.type = EffectType::Heal,
			.value = 40.f,
			.duration = 0.f
		}
	};

	constexpr const CollectibleSpec& GetSpec(const CollectibleType type)
	{
		switch (type)
		{
			case CollectibleType::Coin:
				return COIN_SPEC;

			case CollectibleType::SpeedPotion:
				return SPEED_POTION_SPEC;

			case CollectibleType::HealPotion:
				return HEAL_POTION_SPEC;
		}

		return COIN_SPEC;
	}
}
