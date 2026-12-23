#pragma once

#include <memory>
#include <vector>

#include "Domain/Model/Entity/Entity.h"

class Collectible;
class Interactable;
class Player;

struct InteractableTarget
{
	Interactable* interactable = nullptr;
	const Entity* entity = nullptr;
};

namespace TriggerSystem
{
	std::vector<Collectible*> FindTriggeredCollectibles(
		const Player& player,
		const std::vector<std::unique_ptr<Entity>>& entities
	);

	InteractableTarget FindNearestInteractable(
		const Player& player,
		const std::vector<std::unique_ptr<Entity>>& entities
	);
}
