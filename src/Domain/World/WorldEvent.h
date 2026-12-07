#pragma once

#include <cstdint>
#include <string>

enum class WorldEventType : std::uint8_t
{
	PlayerJumped = 0,
	PlayerDashed,
	PlayerDamaged,
	PlayerHealed,
	CollectibleCollected,
	LizardDamaged,
	LizardAlert,
	LizardDied,
	WeaponSound,
	VictoryReached,
	PlayerDefeated,
};

struct WorldEvent
{
	WorldEventType type;
	int value = 0;
	std::string sound;
};
