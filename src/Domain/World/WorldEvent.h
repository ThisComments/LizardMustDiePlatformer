#pragma once

#include <cstdint>
#include <string>

#include <SFML/System/Vector2.hpp>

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
	AbilitySound,
	FragileTileTriggered,
	FragileTileBroken,
	ChestOpened,
	BossPhaseChanged,
	BossDefeated,
	VictoryReached,
	PlayerDefeated,
};

struct WorldEvent
{
	WorldEventType type = WorldEventType::PlayerJumped;
	int value = 0;
	std::string sound;
	sf::Vector2f position = { 0.f, 0.f };
};
