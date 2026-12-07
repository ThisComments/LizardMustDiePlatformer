#pragma once

#include <cstdint>

enum class CollectibleType : std::uint8_t
{
	Coin = 0,
	Gem,
	SpeedPotion
};

enum class CollectibleEffectType : std::uint8_t
{
	None = 0,
	Score,
	Heal,
	SpeedBoost,
};

struct CollectibleEffect
{
	CollectibleEffectType type = CollectibleEffectType::None;
	float value = 0.f;
	float duration = 0.f;
};
