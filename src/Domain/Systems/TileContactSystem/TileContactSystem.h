#pragma once

#include <SFML/Graphics/Rect.hpp>

#include "Domain/Model/Map/Map.h"
#include "Domain/Model/Map/TileProperties.h"

namespace TileContactSystem
{
	TileContactEffect Resolve(const sf::FloatRect& bounds, const Map& map);
}
