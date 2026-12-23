#pragma once

#include <cstdint>

enum class CollectibleType : std::uint8_t
{
	Coin = 0,
	SpeedPotion,
	HealPotion,
};

enum class PickupMode : std::uint8_t
{
	Touch = 0,
	Interact,
};

enum class CollectibleUseMode : std::uint8_t
{
	Immediate = 0,
	Inventory,
};
