#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Entity/Entity.h"
#include "Domain/Model/Entity/VisualId.h"
#include "Infrastructure/ResourceManager/ResourceManager.h"
#include "View/WorldView/AnimationComponent/AnimationComponent.h"
#include "View/WorldView/WorldRenderer/RenderLayer.h"

class EntityRenderer
{
private:
	struct WeaponVisualState
	{
		VisualId visualId;
		std::uint64_t attackId;
		const char* spriteSheetPath;
		AnimationComponent animation;
	};

	struct EntityVisualState
	{
		VisualId visualId;
		RenderLayer layer;
		float renderDepth;
		AnimationComponent animation;
		std::optional<WeaponVisualState> weapon;
	};

	ResourceManager& m_resources;
	std::unordered_map<const Entity*, EntityVisualState> m_entityVisuals;
	std::vector<EntityVisualState> m_finishingVisuals;
	std::unordered_set<const Entity*> m_aliveEntitiesBuffer;
	mutable std::vector<const EntityVisualState*> m_orderedVisualsBuffer;
	float m_nextPickupPhase;

	void SyncEntityVisual(const Entity& entity, float dt);
	void UpdateWeaponVisual(
		const Entity& entity,
		EntityVisualState& state,
		sf::Color entityColor,
		float dt
	);
	void TransitionRemovedEntities(const std::vector<std::unique_ptr<Entity>>& entities);
	void UpdateFinishingVisuals(float dt);
	void SortVisualStates() const;

public:
	explicit EntityRenderer(ResourceManager& resourceManager);

	void Update(const std::vector<std::unique_ptr<Entity>>& entities, float dt);
	void SpawnEffect(VisualId visualId, const sf::Vector2f& position);
	void Render(sf::RenderTarget& target) const;
};
