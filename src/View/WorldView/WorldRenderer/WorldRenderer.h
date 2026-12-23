#pragma once

#include <optional>

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Entity/VisualId.h"
#include "Domain/World/World.h"
#include "Infrastructure/Level/LevelConfig.h"
#include "Infrastructure/ResourceManager/ResourceManager.h"
#include "View/WorldView/CameraController/CameraController.h"
#include "View/WorldView/DebugHitboxRenderer/DebugHitboxRenderer.h"
#include "View/WorldView/EntityRenderer/EntityRenderer.h"
#include "View/WorldView/MapRenderer/MapRenderer.h"
#include "View/WorldView/ParallaxBackground/ParallaxBackground.h"

class WorldRenderer
{
private:
	const World& m_world;
	const CameraController& m_camera;
	sf::Color m_skyColor;
	ParallaxBackground m_background;
	MapRenderer m_mapRenderer;
	EntityRenderer m_entityRenderer;
	DebugHitboxRenderer m_debugHitboxRenderer;
	sf::Text m_interactPromptText;
	std::optional<sf::Vector2f> m_interactPromptPosition;
	bool m_showDebugHitboxes;

	void RenderInteractPrompt(sf::RenderTarget& target) const;

public:
	WorldRenderer(
		const World& world,
		const CameraController& camera,
		ResourceManager& resourceManager,
		const LevelBackgroundConfig& backgroundConfig
	);

	void Update(float dt);
	void SpawnEffect(VisualId visualId, const sf::Vector2f& position);
	void SetInteractPrompt(const std::optional<sf::Vector2f>& position);
	void SetDebugHitboxesEnabled(bool enabled);
	void Render(sf::RenderTarget& target) const;
};
