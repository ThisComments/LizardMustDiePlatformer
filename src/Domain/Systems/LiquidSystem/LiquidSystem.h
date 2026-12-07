#pragma once

#include <SFML/Graphics/Rect.hpp>

#include "Domain/Common/PhysicsTypes.h"
#include "Domain/Model/Map/Map.h"

struct LiquidResult
{
	bool isInLiquid = false;
	MovementModifiers modifiers;
};

class LiquidSystem
{
public:
	LiquidResult Resolve(const sf::FloatRect& bounds, const Map& map) const;
};
