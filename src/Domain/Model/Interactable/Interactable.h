#pragma once

#include <memory>
#include <vector>

#include <SFML/Graphics/Rect.hpp>

#include "Domain/World/WorldEvent.h"

class Entity;
class Map;
class Player;

struct InteractionContext
{
	Player& player;
	const Map& map;
	std::vector<WorldEvent>& events;
	std::vector<std::unique_ptr<Entity>>& spawnQueue;
};

class Interactable
{
public:
	virtual ~Interactable() = default;

	virtual bool CanInteract() const = 0;
	virtual sf::FloatRect GetInteractionBounds() const = 0;
	virtual bool Interact(InteractionContext& context) = 0;
};
