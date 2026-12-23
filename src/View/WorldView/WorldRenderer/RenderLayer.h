#pragma once

#include <cstdint>

enum class RenderLayer : std::uint8_t
{
	Background = 0,
	Pickups = 1,
	Characters = 2,
	Foreground = 3
};
