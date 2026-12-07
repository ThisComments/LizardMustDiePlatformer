#pragma once

#include <cstdint>
#include <optional>
#include <unordered_map>
#include <vector>

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RenderTarget.hpp>

#include "View/WorldView/AnimationComponent/AnimationComponent.h"
#include "View/WorldView/CameraController/CameraController.h"
#include "Infrastructure/Level/LevelConfig.h"
#include "Domain/Model/Entity/Entity.h"
#include "Infrastructure/ResourceManager/ResourceManager.h"
#include "View/WorldView/MapRenderer/MapRenderer.h"
#include "View/WorldView/ParallaxBackground/ParallaxBackground.h"
#include "View/WorldView/WorldRenderer/RenderLayer.h"
#include "Domain/World/World.h"

class WorldRenderer
{
private:
	struct WeaponVisualState
	{
		VisualId visualId;
		std::uint64_t attackId;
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

	const World& m_world;
	const CameraController& m_camera;
	ResourceManager& m_resources;
	sf::Color m_skyColor;
	ParallaxBackground m_background;
	MapRenderer m_mapRenderer;
	std::unordered_map<const Entity*, EntityVisualState> m_entityVisuals;
	std::vector<EntityVisualState> m_finishingVisuals;
	float m_nextPickupPhase;

	bool IsEntityAliveInWorld(const Entity* targetEntity) const;
	void UpdateWeaponVisual(
		const Entity& entity,
		EntityVisualState& state,
		sf::Color entityColor,
		float dt
	);
	void TransitionRemovedEntities();
	void UpdateFinishingVisuals(float dt);
	std::vector<const EntityVisualState*> SortVisualStates() const;
	void RenderVisualStates(
		sf::RenderTarget& target,
		const std::vector<const EntityVisualState*>& ordered
	) const;

public:
	WorldRenderer(
		const World& world,
		const CameraController& camera,
		ResourceManager& resourceManager,
		const LevelBackgroundConfig& backgroundConfig
	);

	void Update(float dt);
	void Render(sf::RenderTarget& target) const;
};
