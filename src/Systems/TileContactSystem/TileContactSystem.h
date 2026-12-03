#pragma once

#include <SFML/Graphics/Rect.hpp>

#include "Model/Map/Map.h"
#include "Model/Map/TileProperties.h"

class TileContactSystem
{
public:
	TileContactEffect Resolve(const sf::FloatRect& bounds, const Map& map) const;
};
