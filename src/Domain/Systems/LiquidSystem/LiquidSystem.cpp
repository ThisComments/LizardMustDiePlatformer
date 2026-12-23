#include "Domain/Systems/LiquidSystem/LiquidSystem.h"

#include <algorithm>
#include <cmath>
#include <optional>

#include "Domain/Model/Map/TileProperties.h"

namespace LiquidSystem
{
	LiquidResult Resolve(const sf::FloatRect& bounds, const Map& map)
	{
		LiquidResult result;
		int highestOverlapPriority = 0;

		const float tileSize = static_cast<float>(TILE_SIZE);
		const int firstCol = std::max(0, static_cast<int>(std::floor(bounds.position.x / tileSize)));
		const int firstRow = std::max(0, static_cast<int>(std::floor(bounds.position.y / tileSize)));
		const int lastCol = std::min(
			map.GetWidth() - 1,
			static_cast<int>(std::floor((bounds.position.x + bounds.size.x) / tileSize))
		);
		const int lastRow = std::min(
			map.GetHeight() - 1,
			static_cast<int>(std::floor((bounds.position.y + bounds.size.y) / tileSize))
		);

		for (int row = firstRow; row <= lastRow; ++row)
		{
			for (int col = firstCol; col <= lastCol; ++col)
			{
				const sf::FloatRect tileBounds(
					{ static_cast<float>(col) * tileSize, static_cast<float>(row) * tileSize },
					{ tileSize, tileSize }
				);

				if (!bounds.findIntersection(tileBounds))
				{
					continue;
				}

				const std::optional<TileLiquidProperties>& liquid =
					GetTileProperties(map.GetTileAtCell(col, row)).liquid;
				if (liquid &&
					(!result.isInLiquid || liquid->overlapPriority > highestOverlapPriority))
				{
					result.isInLiquid = true;
					result.modifiers = liquid->movementModifiers;
					highestOverlapPriority = liquid->overlapPriority;
				}
			}
		}

		return result;
	}
}
