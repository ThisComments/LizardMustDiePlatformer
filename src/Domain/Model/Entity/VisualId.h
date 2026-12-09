#pragma once

#include <cstdint>

enum class VisualId : std::uint8_t
{
	None = 0,
	HeroIdle = 1,
	HeroRun = 2,
	HeroJump = 3,
	HeroFall = 4,
	AxeIdle = 5,
	AxeAttack = 6,
	SpearmanIdle = 7,
	SpearmanWalk = 8,
	SpearmanDeath = 9,
	SpearIdle = 10,
	SpearAttack = 11,
	SpitterIdle = 12,
	SpitterWalk = 13,
	SpitterDeath = 14,
	BlowgunIdle = 15,
	BlowgunAttack = 16,
	AcidProjectile = 17,
	Coin = 18,
	Gem = 19,
	SpeedPotion = 20,
	TileExplosion = 21,
	Count
};
