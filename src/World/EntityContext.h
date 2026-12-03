#pragma once

#include <memory>
#include <vector>

#include <SFML/System/Vector2.hpp>

#include "Model/Map/Map.h"
#include "Systems/CollisionSystem/CollisionSystem.h"
#include "Systems/LiquidSystem/LiquidSystem.h"
#include "Systems/TileContactSystem/TileContactSystem.h"
#include "World/WorldEvent.h"

class Entity;

struct EntityContext
{
	const Map& map;
	const CollisionSystem& collisionSystem;
	const LiquidSystem& liquidSystem;
	const TileContactSystem& tileContactSystem;
	float gravity;
	sf::Vector2f playerPosition;
	float worldBottom;
	bool isPlayerAlive;
	std::vector<WorldEvent>& events;
	std::vector<std::unique_ptr<Entity>>& spawnQueue;
};
