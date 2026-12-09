#pragma once

#include <memory>
#include <vector>

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/View.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Event.hpp>

#include "Domain/Level/LevelId.h"
#include "Infrastructure/AudioManager/AudioManager.h"
#include "Infrastructure/ProjectPaths/ProjectPaths.h"
#include "Infrastructure/ResourceManager/ResourceManager.h"
#include "View/Screens/Screen.h"
#include "View/Screens/ScreenCommand.h"
#include "View/ViewConfig.h"

class ScreenManager
{
private:
	ResourceManager& m_resources;
	AudioManager& m_audio;
	const ProjectPaths& m_paths;
	const sf::Font& m_font;
	ViewConfig m_viewConfig;
	sf::View m_uiView;
	std::vector<std::unique_ptr<Screen>> m_stack;
	LevelId m_currentLevel;
	int m_levelStartScore;
	int m_completedLevelScore;
	bool m_exitRequested;

	std::unique_ptr<Screen> CreateMainMenu() const;
	std::unique_ptr<Screen> CreateGameplay() const;
	std::unique_ptr<Screen> CreateHowToPlay() const;
	std::unique_ptr<Screen> CreatePause() const;
	std::unique_ptr<Screen> CreateGameOver(bool isVictory) const;

	void UpdateUiView();
	bool IsFinalLevel() const;
	void NextLevel();
	void Apply(ScreenCommand command);
	void Push(std::unique_ptr<Screen> screen);
	void Pop();
	void ReplaceAll(std::unique_ptr<Screen> screen);

public:
	ScreenManager(
		ResourceManager& resources,
		AudioManager& audio,
		const ProjectPaths& paths,
		const sf::Vector2u& windowSize
	);

	~ScreenManager();

	ScreenManager(const ScreenManager&) = delete;
	ScreenManager& operator=(const ScreenManager&) = delete;

	void OnResize(const sf::Vector2u& windowSize);
	void HandleEvent(const sf::Event& event, const sf::RenderWindow& window);
	void Update(float deltaTime);
	void Render(sf::RenderWindow& window) const;

	bool IsExitRequested() const;
};
