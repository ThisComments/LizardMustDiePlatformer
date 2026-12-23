#pragma once

#include "Domain/Level/LevelId.h"
#include "Domain/World/World.h"
#include "Infrastructure/AudioManager/AudioManager.h"
#include "Infrastructure/KeyboardHandler/KeyboardHandler.h"
#include "Infrastructure/Level/Level.h"
#include "Infrastructure/ProjectPaths/ProjectPaths.h"
#include "Infrastructure/ResourceManager/ResourceManager.h"
#include "View/Screens/Screen.h"
#include "View/UI/HUD/HUD.h"
#include "View/UI/LevelIntroBanner/LevelIntroBanner.h"
#include "View/WorldView/CameraController/CameraController.h"
#include "View/WorldView/WorldRenderer/WorldRenderer.h"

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
		const ViewConfig& viewConfig,
		LevelId levelId,
		int initialScore = 0
	);

	int GetScore() const;
	float GetElapsedTime() const;

	ScreenCommand HandleEvent(
		const sf::Event& event,
		const sf::RenderWindow& window,
		const sf::View& uiView
	) override;
	ScreenCommand Update(float dt) override;
	void Render(sf::RenderWindow& window) const override;
	void OnResize(const ViewConfig& viewConfig) override;
	void OnEnter() override;
	void OnExit() override;
};
