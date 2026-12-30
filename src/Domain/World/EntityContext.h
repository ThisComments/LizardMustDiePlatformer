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
	float gravity = 0.f;
	sf::Vector2f playerPosition = { 0.f, 0.f };
	float worldBottom = 0.f;
	bool isPlayerAlive = false;
	bool isPlayerGrounded = false;
	std::vector<WorldEvent>& events;
	std::vector<std::unique_ptr<Entity>>& spawnQueue;
};
