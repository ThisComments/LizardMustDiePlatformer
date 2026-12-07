#pragma once

#include <SFML/System/Vector2.hpp>

#include "View/WorldView/CameraController/CameraController.h"
#include "Infrastructure/AudioManager/AudioManager.h"
#include "Infrastructure/KeyboardHandler/KeyboardHandler.h"
#include "Infrastructure/Level/Level.h"
#include "Domain/Level/LevelId.h"
#include "Infrastructure/ResourceManager/ProjectPaths.h"
#include "Infrastructure/ResourceManager/ResourceManager.h"
#include "View/Screens/Screen.h"
#include "View/UI/HUD/HUD.h"
#include "View/UI/LevelIntroBanner/LevelIntroBanner.h"
#include "View/WorldView/WorldRenderer/WorldRenderer.h"
#include "Domain/World/World.h"

class GameplayScreen final : public Screen
{
private:
	AudioManager& m_audio;
	Level m_level;
	World m_world;
	KeyboardHandler m_keyboardHandler;
	CameraController m_camera;
	WorldRenderer m_worldRenderer;
	HUD m_hud;
	LevelIntroBanner m_introBanner;

	ScreenCommand ProcessWorldEvents();
	void ReleaseInput();

public:
	GameplayScreen(
		ResourceManager& resources,
		AudioManager& audioManager,
		const ProjectPaths& paths,
		sf::Vector2f viewSize,
		LevelId levelId,
		int initialScore = 0
	);

	int GetScore() const;

	ScreenCommand HandleEvent(const sf::Event& event, const sf::RenderWindow& window) override;
	ScreenCommand Update(float deltaTime) override;
	void Render(sf::RenderWindow& window) const override;
	void OnEnter() override;
	void OnExit() override;
};
