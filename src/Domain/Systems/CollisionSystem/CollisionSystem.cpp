#include "Domain/Systems/CollisionSystem/CollisionSystem.h"

#include <algorithm>
#include <cmath>

#include "Domain/Model/Map/TileProperties.h"
#include "Domain/Systems/TileQuery.h"

namespace
{
	struct VerticalSweepResult
	{
		bool collided = false;
		float distance = 0.f;
	};

	struct GroundSurfaceContact
	{
		bool found = false;
		float overlap = 0.f;
		float gap = 0.f;
		float friction = 0.f;
		float accelerationScale = 1.f;
	};

	float Overlap(
		const float minA,
		const float maxA,
		const float minB,
		const float maxB
	)
	{
		return std::min(maxA, maxB) - std::max(minA, minB);
	}

	const TileProperties* GetSolidTile(const Map& map, const int col, const int row)
	{
		const TileProperties& properties = GetTileProperties(map.GetTileAtCell(col, row));
		return properties.collision.type == TileCollisionType::Solid ? &properties : nullptr;
	}

	const TileProperties* GetLandingTile(
		const Map& map,
		const int col,
		const int row,
		const bool ignoreOneWay
	)
	{
		const TileProperties& properties = GetTileProperties(map.GetTileAtCell(col, row));
		const TileCollisionType type = properties.collision.type;
		if (type == TileCollisionType::Solid || (!ignoreOneWay && type == TileCollisionType::OneWay))
		{
			return &properties;
		}
		return nullptr;
	}

	void TestHorizontalRow(
		const sf::FloatRect& bounds,
		const Map& map,
		const TileQuery::TileRange& cols,
		const int row,
		const float deltaX,
		float& nearest,
		bool& collided
	)
	{
		const float tileSize = static_cast<float>(MapConfig::TILE_SIZE);
		const float left = bounds.position.x;
		const float right = left + bounds.size.x;
		const float top = bounds.position.y;
		const float bottom = top + bounds.size.y;
		const float tileTop = static_cast<float>(row) * tileSize;
		const float tileBottom = tileTop + tileSize;

		if (Overlap(top, bottom, tileTop, tileBottom) <= TileQuery::EPSILON)
		{
			return;
		}

		for (int col = cols.first; col <= cols.last; ++col)
		{
			if (!GetSolidTile(map, col, row))
			{
				continue;
			}

			const float tileLeft = static_cast<float>(col) * tileSize;
			const float tileRight = tileLeft + tileSize;
			const float gap = deltaX > 0.f ? tileLeft - right : left - tileRight;
			if (gap < -TileQuery::EPSILON || gap > nearest + TileQuery::EPSILON)
			{
				continue;
			}

			const float clampedGap = std::max(0.f, gap);
			if (!collided || clampedGap < nearest)
			{
				nearest = clampedGap;
				collided = true;
			}
		}
	}

	VerticalSweepResult FindVerticalSweepCollision(
		const sf::FloatRect& bounds,
		const Map& map,
		const float deltaY,
		const bool ignoreOneWay
	)
	{
		VerticalSweepResult sweep;
		sweep.distance = std::abs(deltaY);

		const float sweepDown = std::max(0.f, deltaY);
		const float sweepUp = std::max(0.f, -deltaY);

		const TileQuery::TileRange rows = TileQuery::ComputeTileRange(
			bounds.position.y - sweepUp,
			bounds.position.y + bounds.size.y + sweepDown,
			map.GetHeight()
		);
		const TileQuery::TileRange cols = TileQuery::ComputeTileRange(
			bounds.position.x,
			bounds.position.x + bounds.size.x,
			map.GetWidth()
		);
		if (cols.IsEmpty() || rows.IsEmpty())
		{
			return sweep;
		}

		const bool movingDown = deltaY > 0.f;
		const float tileSize = static_cast<float>(MapConfig::TILE_SIZE);
		const float left = bounds.position.x;
		const float right = left + bounds.size.x;
		const float top = bounds.position.y;
		const float bottom = top + bounds.size.y;

		for (int row = rows.first; row <= rows.last; ++row)
		{
			const float tileTop = static_cast<float>(row) * tileSize;
			const float tileBottom = tileTop + tileSize;

			for (int col = cols.first; col <= cols.last; ++col)
			{
				const TileProperties* tile = movingDown
					? GetLandingTile(map, col, row, ignoreOneWay)
					: GetSolidTile(map, col, row);
				if (!tile)
				{
					continue;
				}

				const float tileLeft = static_cast<float>(col) * tileSize;
				const float tileRight = tileLeft + tileSize;
				if (Overlap(left, right, tileLeft, tileRight) <= TileQuery::EPSILON)
				{
					continue;
				}

				if (movingDown &&
					tile->collision.type == TileCollisionType::OneWay &&
					bottom > tileTop + TileQuery::EPSILON)
				{
					continue;
				}

				const float gap = movingDown ? tileTop - bottom : top - tileBottom;
				if (gap < -TileQuery::EPSILON || gap > sweep.distance + TileQuery::EPSILON)
				{
					continue;
				}

				const float clampedGap = std::max(0.f, gap);
				if (!sweep.collided || clampedGap < sweep.distance)
				{
					sweep.distance = clampedGap;
					sweep.collided = true;
				}
			}
		}

		return sweep;
	}

	GroundSurfaceContact ResolveGroundSurface(
		const sf::FloatRect& bounds,
		const Map& map,
		const bool ignoreOneWay
	)
	{
		GroundSurfaceContact best;

		const float left = bounds.position.x;
		const float right = left + bounds.size.x;
		const float bottom = bounds.position.y + bounds.size.y;

		const TileQuery::TileRange rows = TileQuery::ComputeTileRange(
			bottom - TileQuery::EPSILON,
			bottom + TileQuery::GROUND_CONTACT_TOLERANCE,
			map.GetHeight()
		);
		const TileQuery::TileRange cols = TileQuery::ComputeTileRange(left, right, map.GetWidth());
		if (cols.IsEmpty() || rows.IsEmpty())
		{
			return best;
		}

		const float tileSize = static_cast<float>(MapConfig::TILE_SIZE);

		for (int row = rows.first; row <= rows.last; ++row)
		{
			const float tileTop = static_cast<float>(row) * tileSize;
			const float gap = tileTop - bottom;
			if (gap < -TileQuery::EPSILON || gap > TileQuery::GROUND_CONTACT_TOLERANCE + TileQuery::EPSILON)
			{
				continue;
			}

			const float clampedGap = std::max(0.f, gap);

			for (int col = cols.first; col <= cols.last; ++col)
			{
				const TileProperties* tile = GetLandingTile(map, col, row, ignoreOneWay);
				if (!tile)
				{
					continue;
				}

				const float tileLeft = static_cast<float>(col) * tileSize;
				const float tileRight = tileLeft + tileSize;
				const float overlap = Overlap(left, right, tileLeft, tileRight);
				if (overlap <= TileQuery::EPSILON)
				{
					continue;
				}

				const bool hasMoreOverlap = overlap > best.overlap + TileQuery::EPSILON;
				const bool hasEqualOverlapCloser =
					std::abs(overlap - best.overlap) <= TileQuery::EPSILON && clampedGap < best.gap;

				if (!best.found || hasMoreOverlap || hasEqualOverlapCloser)
				{
					best.found = true;
					best.overlap = overlap;
					best.gap = clampedGap;
					best.friction = tile->collision.friction;
					best.accelerationScale = tile->collision.accelerationScale;
				}
			}
		}

		return best;
	}
}

namespace CollisionSystem
{
	AxisCollisionResult ResolveHorizontal(
		const sf::FloatRect& bounds,
		const Map& map,
		const float deltaX
	)
	{
		AxisCollisionResult result;
		result.allowedMovement = deltaX;

		if (deltaX == 0.f || !std::isfinite(deltaX))
		{
			result.allowedMovement = 0.f;
			return result;
		}

		const float left = bounds.position.x;
		const float right = left + bounds.size.x;
		const float top = bounds.position.y;
		const float bottom = top + bounds.size.y;

		const TileQuery::TileRange cols = TileQuery::ComputeTileRange(
			std::min(left, left + deltaX),
			std::max(right, right + deltaX),
			map.GetWidth()
		);
		const TileQuery::TileRange rows = TileQuery::ComputeTileRange(top, bottom, map.GetHeight());
		if (cols.IsEmpty() || rows.IsEmpty())
		{
			return result;
		}

		float nearest = std::abs(deltaX);
		for (int row = rows.first; row <= rows.last; ++row)
		{
			TestHorizontalRow(bounds, map, cols, row, deltaX, nearest, result.collided);
		}

		if (result.collided)
		{
			result.allowedMovement = deltaX > 0.f ? nearest : -nearest;
			result.normal = deltaX > 0.f ? -1.f : 1.f;
		}

		return result;
	}

	AxisCollisionResult ResolveVertical(
		const sf::FloatRect& bounds,
		const Map& map,
		const float deltaY,
		const bool ignoreOneWay
	)
	{
		AxisCollisionResult result;
		result.allowedMovement = deltaY;

		if (!std::isfinite(deltaY))
		{
			result.allowedMovement = 0.f;
			return result;
		}

		if (deltaY == 0.f)
		{
			const GroundSurfaceContact ground = ResolveGroundSurface(bounds, map, ignoreOneWay);
			if (ground.found)
			{
				result.isGrounded = true;
				result.groundFriction = ground.friction;
				result.groundAccelerationScale = ground.accelerationScale;
			}
			return result;
		}

		const bool movingDown = deltaY > 0.f;
		const VerticalSweepResult sweep = FindVerticalSweepCollision(bounds, map, deltaY, ignoreOneWay);
		if (!sweep.collided)
		{
			return result;
		}

		result.collided = true;
		result.allowedMovement = movingDown ? sweep.distance : -sweep.distance;
		result.normal = movingDown ? -1.f : 1.f;

		if (movingDown)
		{
			sf::FloatRect landedBounds = bounds;
			landedBounds.position.y += result.allowedMovement;

			const GroundSurfaceContact ground = ResolveGroundSurface(landedBounds, map, ignoreOneWay);
			if (ground.found)
			{
				result.isGrounded = true;
				result.groundFriction = ground.friction;
				result.groundAccelerationScale = ground.accelerationScale;
			}
		}

		return result;
	}
}
