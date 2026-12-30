#pragma once

#include <cmath>

#include <SFML/System/Vector2.hpp>

#include "Domain/Model/LizardBoss/BossConfig.h"

namespace BossHelpers
{
	inline bool IsAtArenaEdge(
		const float positionX,
		const float minX,
		const float maxX,
		const float directionOrSpeed
	)
	{
		return (positionX <= minX && directionOrSpeed < 0.f) ||
			(positionX >= maxX && directionOrSpeed > 0.f);
	}

	inline sf::Vector2f RotateVector(const sf::Vector2f& vector, const float radians)
	{
		const float cosAngle = std::cos(radians);
		const float sinAngle = std::sin(radians);
		return {
			vector.x * cosAngle - vector.y * sinAngle,
			vector.x * sinAngle + vector.y * cosAngle
		};
	}

	inline VisualId SelectMoveVisual(
		const float velocityX,
		const BossVisualTuning& visuals
	)
	{
		return std::abs(velocityX) > ActorConfig::MOVE_THRESHOLD ? visuals.walk : visuals.idle;
	}

	inline VisualId SelectJumpOrFallVisual(
		const float velocityY,
		const BossVisualTuning& visuals
	)
	{
		return velocityY < 0.f ? visuals.jump : visuals.fall;
	}
}
