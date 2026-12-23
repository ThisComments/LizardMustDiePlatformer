#include "Domain/Systems/TriggerSystem/TriggerSystem.h"

#include <limits>

#include "Domain/Model/Collectible/Collectible.h"
#include "Domain/Model/Interactable/Interactable.h"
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

			Collectible* collectible = entity->AsCollectible();
			if (collectible == nullptr ||
				collectible->IsCollected() ||
				collectible->GetPickupMode() != PickupMode::Touch)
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

	InteractableTarget FindNearestInteractable(
		const Player& player,
		const std::vector<std::unique_ptr<Entity>>& entities
	)
	{
		if (!player.IsAlive())
		{
			return {};
		}

		const sf::FloatRect playerBounds = player.GetBounds();
		const sf::Vector2f playerCenter = player.GetPosition();

		InteractableTarget nearest;
		float bestDistanceSquared = std::numeric_limits<float>::max();

		for (const std::unique_ptr<Entity>& entity : entities)
		{
			if (entity->IsPendingRemoval())
			{
				continue;
			}

			Interactable* interactable = entity->AsInteractable();
			if (interactable == nullptr || !interactable->CanInteract())
			{
				continue;
			}

			const sf::FloatRect bounds = interactable->GetInteractionBounds();
			if (!playerBounds.findIntersection(bounds))
			{
				continue;
			}

			const sf::Vector2f center = bounds.position + bounds.size / 2.f;
			const sf::Vector2f delta = center - playerCenter;
			const float distanceSquared = delta.x * delta.x + delta.y * delta.y;
			if (distanceSquared < bestDistanceSquared)
			{
				bestDistanceSquared = distanceSquared;
				nearest = { interactable, entity.get() };
			}
		}

		return nearest;
	}
}
