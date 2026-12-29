#pragma once

#include <algorithm>
#include <cmath>

#include "Domain/Model/Map/Map.h"

namespace TileQuery
{
	inline constexpr float EPSILON = 0.001f;
	inline constexpr float GROUND_CONTACT_TOLERANCE = 0.05f;

	struct TileRange
	{
		int first = 0;
		int last = -1;

		bool IsEmpty() const
		{
			return last < first;
		}
	};

	inline TileRange ComputeTileRange(
		const float min,
		const float max,
		const int tileCount
	)
	{
		TileRange range;
		if (tileCount == 0 || !std::isfinite(min) || !std::isfinite(max))
		{
			return range;
		}

		const float tileSize = static_cast<float>(MapConfig::TILE_SIZE);
		const float maxMapCoord = static_cast<float>(tileCount) * tileSize;
		if (max - EPSILON <= 0.f || min + EPSILON >= maxMapCoord)
		{
			return range;
		}

		const float maxIndex = static_cast<float>(tileCount - 1);
		const float first = std::clamp(std::floor((min + EPSILON) / tileSize), 0.f, maxIndex);
		const float last = std::clamp(std::floor((max - EPSILON) / tileSize), 0.f, maxIndex);

		range.first = static_cast<int>(first);
		range.last = static_cast<int>(last);
		return range;
	}
}
