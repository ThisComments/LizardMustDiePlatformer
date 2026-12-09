#pragma once

#include <memory>
#include <vector>

#include "Domain/Model/Entity/Entity.h"
#include "Domain/World/WorldEvent.h"

namespace CombatSystem
{
	void Resolve(
		std::vector<std::unique_ptr<Entity>>& entities,
		std::vector<WorldEvent>& events
	);
}
