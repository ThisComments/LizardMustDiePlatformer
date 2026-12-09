#pragma once

#include <memory>
#include <vector>

#include "Domain/Model/Entity/Entity.h"

class Collectible;
class Player;

namespace TriggerSystem
{
	std::vector<Collectible*> FindTriggeredCollectibles(
		const Player& player,
		const std::vector<std::unique_ptr<Entity>>& entities
	);
}
