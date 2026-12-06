#pragma once

#include "Model/Collectible/Collectible.h"

namespace CollectibleConfig
{
	constexpr CollectibleSpec COIN_SPEC = {
		.hitboxSize = { 40.f, 40.f },
		.visualId = VISUAL_COIN,
		.effect = { 
			.type = EFFECT_SCORE,
			.value = 10.f,
			.duration = 0.f }
	};

	constexpr CollectibleSpec GEM_SPEC = {
		.hitboxSize = { 40.f, 40.f },
		.visualId = VISUAL_GEM,
		.effect = { 
			.type = EFFECT_SCORE,
			.value = 50.f,
			.duration = 0.f }
	};

	constexpr CollectibleSpec SPEED_POTION_SPEC = {
		.hitboxSize = { 40.f, 40.f },
		.visualId = VISUAL_SPEED_POTION,
		.effect = { 
			.type = EFFECT_SPEED_BOOST,
			.value = 1.5f,
			.duration = 5.f }
	};

	constexpr const CollectibleSpec& GetSpec(const CollectibleType type)
	{
		switch (type)
		{
			case COLLECTIBLE_COIN:
				return COIN_SPEC;

			case COLLECTIBLE_GEM:
				return GEM_SPEC;

			case COLLECTIBLE_SPEED_POTION:
				return SPEED_POTION_SPEC;
		}

		return COIN_SPEC;
	}
}
