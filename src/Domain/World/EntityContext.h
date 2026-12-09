#pragma once

#include <memory>
#include <vector>

#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Map/Map.h"
#include "Domain/World/WorldEvent.h"

class Entity;

struct EntityContext
{
	const Map& map;
	float gravity;
	sf::Vector2f playerPosition;
	float worldBottom;
	bool isPlayerAlive;
	std::vector<WorldEvent>& events;
	std::vector<std::unique_ptr<Entity>>& spawnQueue;
};
