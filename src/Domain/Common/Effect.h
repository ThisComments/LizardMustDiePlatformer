#pragma once

#include <cstdint>

enum class EffectType : std::uint8_t
{
	None = 0,
	Score,
	Heal,
	SpeedBoost,
	DamageBoost,
};


struct EffectSpec
{
	EffectType type = EffectType::None;
	float value = 0.f;
	float duration = 0.f;
};
