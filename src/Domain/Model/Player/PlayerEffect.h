#pragma once

#include <cstdint>

enum class PlayerEffectType : std::uint8_t
{
	None = 0,
	Heal,
	SpeedBoost,
};

struct PlayerEffect
{
	PlayerEffectType type = PlayerEffectType::None;
	float value = 0.f;
	float duration = 0.f;
};
