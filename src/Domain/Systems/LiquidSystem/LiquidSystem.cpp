#include "Domain/Systems/LiquidSystem/LiquidSystem.h"

#include <optional>

#include "Domain/Model/Map/TileProperties.h"
#include "Domain/Systems/TileQuery.h"

namespace LiquidSystem
{
	LiquidResult Resolve(const sf::FloatRect& bounds, const Map& map)
	{
		LiquidResult result;
		int highestOverlapPriority = 0;

		const TileQuery::TileRange cols = TileQuery::ComputeTileRange(
			bounds.position.x,
			bounds.position.x + bounds.size.x,
			map.GetWidth()
		);
		const TileQuery::TileRange rows = TileQuery::ComputeTileRange(
			bounds.position.y,
			bounds.position.y + bounds.size.y,
			map.GetHeight()
		);

		if (cols.IsEmpty() || rows.IsEmpty())
		{
			return result;
		}

		const float tileSize = static_cast<float>(MapConfig::TILE_SIZE);

		for (int row = rows.first; row <= rows.last; ++row)
		{
			for (int col = cols.first; col <= cols.last; ++col)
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
