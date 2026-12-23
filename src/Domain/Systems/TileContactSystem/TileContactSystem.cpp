#include "Domain/Systems/TileContactSystem/TileContactSystem.h"

#include <algorithm>
#include <cmath>

namespace
{
	constexpr float CONTACT_TOLERANCE = 0.001f;
}

namespace TileContactSystem
{
	TileContactEffect Resolve(const sf::FloatRect& bounds, const Map& map)
	{
		TileContactEffect result;
		const sf::FloatRect contactBounds(
			{ bounds.position.x - CONTACT_TOLERANCE, bounds.position.y - CONTACT_TOLERANCE },
			{
				bounds.size.x + CONTACT_TOLERANCE * 2.f,
				bounds.size.y + CONTACT_TOLERANCE * 2.f
			}
		);

		const float tileSize = static_cast<float>(TILE_SIZE);
		const int firstCol = std::max(0, static_cast<int>(std::floor(contactBounds.position.x / tileSize)));
		const int firstRow = std::max(0, static_cast<int>(std::floor(contactBounds.position.y / tileSize)));
		const int lastCol = std::min(
			map.GetWidth() - 1,
			static_cast<int>(std::floor((contactBounds.position.x + contactBounds.size.x) / tileSize))
		);
		const int lastRow = std::min(
			map.GetHeight() - 1,
			static_cast<int>(std::floor((contactBounds.position.y + contactBounds.size.y) / tileSize))
		);

		for (int row = firstRow; row <= lastRow; ++row)
		{
			for (int col = firstCol; col <= lastCol; ++col)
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
