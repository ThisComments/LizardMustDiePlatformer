#include "Domain/Systems/TriggerSystem/TriggerSystem.h"

#include "Domain/Model/Collectible/Collectible.h"
#include "Domain/Model/Player/Player.h"

namespace TriggerSystem
{
	std::vector<Collectible*> FindTriggeredCollectibles(
		const Player& player,
		const std::vector<std::unique_ptr<Entity>>& entities
	)
	{
		std::vector<Collectible*> triggered;
		const sf::FloatRect playerBounds = player.GetBounds();

		for (const std::unique_ptr<Entity>& entity : entities)
		{
			if (entity->IsPendingRemoval())
			{
				continue;
			}

			auto* collectible = dynamic_cast<Collectible*>(entity.get());
			if (collectible == nullptr || collectible->IsCollected())
			{
				continue;
			}

			if (playerBounds.findIntersection(collectible->GetBounds()))
			{
				triggered.push_back(collectible);
			}
		}

		return triggered;
	}
}
