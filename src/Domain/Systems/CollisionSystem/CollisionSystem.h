#pragma once

#include <SFML/Graphics/Rect.hpp>

#include "Domain/Model/Map/Map.h"

struct AxisCollisionResult
{
	float allowedMovement = 0.f;
	bool collided = false;
	float normal = 0.f;
	bool isGrounded = false;
	float groundFriction = 0.f;
	float groundAccelerationScale = 1.f;
};

namespace CollisionSystem
{
	AxisCollisionResult ResolveHorizontal(const sf::FloatRect& bounds, const Map& map, float deltaX);
	AxisCollisionResult ResolveVertical(
		const sf::FloatRect& bounds,
		const Map& map,
		float deltaY,
		bool ignoreOneWay = false
	);
}
