#include "Domain/Systems/TileContactSystem/TileContactSystem.h"

#include "Domain/Systems/TileQuery.h"

namespace TileContactSystem
{
	TileContactEffect Resolve(const sf::FloatRect& bounds, const Map& map)
	{
		TileContactEffect result;
		const sf::FloatRect contactBounds(
			{ bounds.position.x - TileQuery::EPSILON, bounds.position.y - TileQuery::EPSILON },
			{
				bounds.size.x + TileQuery::EPSILON * 2.f,
				bounds.size.y + TileQuery::EPSILON * 2.f
			}
		);

		const TileQuery::TileRange cols = TileQuery::ComputeTileRange(
			contactBounds.position.x,
			contactBounds.position.x + contactBounds.size.x,
			map.GetWidth()
		);
		const TileQuery::TileRange rows = TileQuery::ComputeTileRange(
			contactBounds.position.y,
			contactBounds.position.y + contactBounds.size.y,
			map.GetHeight()
		);

		const float tileSize = static_cast<float>(MapConfig::TILE_SIZE);

		for (int row = rows.first; row <= rows.last; ++row)
		{
			for (int col = cols.first; col <= cols.last; ++col)
			{
				const sf::FloatRect tileBounds(
					{ static_cast<float>(col) * tileSize, static_cast<float>(row) * tileSize },
					{ tileSize, tileSize }
				);
				if (!contactBounds.findIntersection(tileBounds))
				{
					continue;
				}

				const TileContactEffect& effect =
					GetTileProperties(map.GetTileAtCell(col, row)).contactEffect;
				const bool hasKnockback = effect.knockback.x != 0.f || effect.knockback.y != 0.f;
				const bool resultHasKnockback =
					result.knockback.x != 0.f || result.knockback.y != 0.f;
				if (effect.damage > result.damage ||
					(effect.damage == result.damage && hasKnockback && !resultHasKnockback))
				{
					result = effect;
				}
			}
		}

		return result;
	}
}
