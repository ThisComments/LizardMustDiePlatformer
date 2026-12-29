#pragma once

#include <cstdint>

enum class TileType : std::uint8_t
{
	Empty = 0,
	Ground = 1,
	Stone = 2,
	WoodPlanks = 3,
	Water = 4,
	Ice = 5,
	Lava = 6,
	Snow = 7,
	SnowBrick = 8,
	LizardTech = 9,
	WoodWallBg = 10,
	StoneWallBg = 11,
	Barrier = 12,
	WoodWindow = 13,
	LizardTechBg = 14,
	FloatingIceSpike = 15,
	FragileTile = 16,
	AtlantisPlatform = 17,
	AtlantisBrick = 18,
};

namespace MapConfig
{
	constexpr int TILE_TYPE_COUNT = 19;
}
