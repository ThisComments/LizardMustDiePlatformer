#include "Domain/Systems/TileContactSystem/TileContactSystem.h"

#include <cmath>

#include "Domain/Systems/TileQuery.h"

namespace
{
	sf::Vector2f ResolveDirectionalKnockback(
		const sf::FloatRect& actorBounds,
		const sf::FloatRect& tileBounds,
		const sf::Vector2f& baseKnockback
	)
	{
		const sf::Vector2f actorCenter = actorBounds.position + actorBounds.size / 2.f;
		const sf::Vector2f tileCenter = tileBounds.position + tileBounds.size / 2.f;
		const sf::Vector2f delta = actorCenter - tileCenter;

		const float overlapX = (actorBounds.size.x + tileBounds.size.x) / 2.f - std::abs(delta.x);
		const float overlapY = (actorBounds.size.y + tileBounds.size.y) / 2.f - std::abs(delta.y);

		if (overlapX < overlapY)
		{
			const float dirX = delta.x >= 0.f ? 1.f : -1.f;
			return { dirX * std::abs(baseKnockback.x), 0.f };
		}

		const float dirY = delta.y >= 0.f ? 1.f : -1.f;
		return { 0.f, dirY * std::abs(baseKnockback.y) };
	}
}

namespace TileContactSystem
{
	TileContactEffect Resolve(const sf::FloatRect& bounds, const Map& map)
	{
		TileContactEffect result;
		const float padding = TileQuery::GROUND_CONTACT_TOLERANCE;
		const sf::FloatRect contactBounds(
			{ bounds.position.x - padding, bounds.position.y - padding },
			{
				bounds.size.x + padding * 2.f,
				bounds.size.y + padding * 2.f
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

				TileContactEffect effect =
					GetTileProperties(map.GetTileAtCell(col, row)).contactEffect;
				if (effect.damage <= 0)
				{
					continue;
				}

				effect.knockback = ResolveDirectionalKnockback(bounds, tileBounds, effect.knockback);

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
