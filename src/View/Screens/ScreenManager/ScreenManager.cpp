#include "View/Screens/ScreenManager/ScreenManager.h"

#include <algorithm>
#include <optional>
#include <utility>

#include "Infrastructure/Level/LevelConfig.h"
#include "Infrastructure/ResourceManager/AssetPaths.h"
#include "Infrastructure/SaveSystem/SaveSystem.h"
#include "View/Screens/GameOverScreen/GameOverScreen.h"
#include "View/Screens/GameplayScreen/GameplayScreen.h"
#include "View/Screens/HowToPlayScreen/HowToPlayScreen.h"
#include "View/Screens/MainMenuScreen/MainMenuScreen.h"
#include "View/Screens/PauseScreen/PauseScreen.h"

namespace
{
	const GameplayScreen* FindActiveGameplay(const std::vector<std::unique_ptr<Screen>>& stack)
	{
		for (auto it = stack.rbegin(); it != stack.rend(); ++it)
		{
			if (const auto* gameplay = dynamic_cast<const GameplayScreen*>(it->get()))
			{
				return gameplay;
			}
		}

		return nullptr;
	}
}

ScreenManager::ScreenManager(
	ResourceManager& resources,
	AudioManager& audio,
	const ProjectPaths& paths,
	const sf::Vector2u& windowSize
)
	:	m_resources(resources),
		m_audio(audio),
		m_paths(paths),
		m_font(resources.GetFont(AssetPaths::UI_FONT)),
		m_viewConfig(ViewLayout::CalculateViewConfig(windowSize)),
		m_currentLevel(LevelId::Level1),
		m_runScore(0),
		m_runElapsedTime(0.f),
		m_exitRequested(false)
{
	UpdateUiView();
	Push(CreateMainMenu());
}

ScreenManager::~ScreenManager()
{
	m_audio.StopAllSfx();
	m_audio.StopLoopedSfx();
	while (!m_stack.empty())
	{
		Pop();
	}
}

void ScreenManager::OnResize(const sf::Vector2u& windowSize)
{
	m_viewConfig = ViewLayout::CalculateViewConfig(windowSize);
	UpdateUiView();

	for (std::unique_ptr<Screen>& screen : m_stack)
	{
		screen->OnResize(m_viewConfig);
	}
}

void ScreenManager::HandleEvent(const sf::Event& event, const sf::RenderWindow& window)
{
	if (m_stack.empty())
	{
		return;
	}

	Apply(m_stack.back()->HandleEvent(event, window, m_uiView));
}

void ScreenManager::Update(const float dt)
{
	if (m_stack.empty())
	{
		return;
	}

	Apply(m_stack.back()->Update(dt));
}

void ScreenManager::Render(sf::RenderWindow& window) const
{
	if (m_stack.empty())
	{
		return;
	}

	std::size_t first = m_stack.size() - 1;
	while (first > 0 && m_stack[first]->IsOverlay())
	{
		--first;
	}

	for (std::size_t i = first; i < m_stack.size(); ++i)
	{
		window.setView(m_uiView);
		m_stack[i]->Render(window);
	}
}

bool ScreenManager::IsExitRequested() const
{
	return m_exitRequested;
}

std::unique_ptr<Screen> ScreenManager::CreateMainMenu() const
{
	return std::make_unique<MainMenuScreen>(m_font, m_viewConfig.logicalSize, m_paths);
}

std::unique_ptr<Screen> ScreenManager::CreateGameplay() const
{
	return std::make_unique<GameplayScreen>(
		m_resources,
		m_audio,
		m_paths,
		m_viewConfig,
		m_currentLevel,
		0
	);
}

std::unique_ptr<Screen> ScreenManager::CreatePause() const
{
	return std::make_unique<PauseScreen>(m_font, m_viewConfig.logicalSize, m_audio);
}

std::unique_ptr<Screen> ScreenManager::CreateHowToPlay() const
{
	return std::make_unique<HowToPlayScreen>(m_font, m_viewConfig.logicalSize);
}

std::unique_ptr<Screen> ScreenManager::CreateGameOver(const bool isVictory) const
{
	GameOverReason reason = GameOverReason::Defeat;
	if (isVictory)
	{
		reason = IsFinalLevel() ? GameOverReason::FinalVictory : GameOverReason::Victory;
	}

	int totalScore = m_runScore;
	float totalElapsedTime = m_runElapsedTime;
	if (isVictory)
	{
		if (const GameplayScreen* gameplay = FindActiveGameplay(m_stack))
		{
			totalScore += std::max(0, gameplay->GetScore());
			totalElapsedTime += std::max(0.f, gameplay->GetElapsedTime());
		}
	}

	const SaveData saveData = {
		LevelConfig::GetLevelNumber(LevelConfig::GetNextLevel(m_currentLevel)),
		totalScore,
		totalElapsedTime
	};
	return std::make_unique<GameOverScreen>(
		m_font,
		m_viewConfig.logicalSize,
		reason,
		m_audio,
		m_paths,
		saveData
	);
}

void ScreenManager::UpdateUiView()
{
	m_uiView = sf::View(sf::FloatRect({ 0.f, 0.f }, m_viewConfig.logicalSize));
	m_uiView.setViewport(m_viewConfig.viewport);
}

bool ScreenManager::IsFinalLevel() const
{
	return LevelConfig::IsFinalLevel(m_currentLevel);
}

void ScreenManager::NextLevel()
{
	m_currentLevel = LevelConfig::GetNextLevel(m_currentLevel);
}

void ScreenManager::Apply(const ScreenCommand command)
{
	switch (command)
	{
		case ScreenCommand::None:
			break;

		case ScreenCommand::StartGame:
			m_currentLevel = LevelId::Level1;
			m_runScore = 0;
			m_runElapsedTime = 0.f;
			ReplaceAll(CreateGameplay());
			break;

		case ScreenCommand::LoadSave:
			if (!m_stack.empty())
			{
				if (const auto* mainMenu = dynamic_cast<const MainMenuScreen*>(m_stack.back().get()))
				{
					if (const std::optional<SaveData> saveData = mainMenu->GetSelectedSave())
					{
						m_currentLevel = LevelConfig::TryGetLevelByNumber(saveData->nextLevel)
							.value_or(LevelId::Level1);
						m_runScore = std::max(0, saveData->score);
						m_runElapsedTime = std::max(0.f, saveData->elapsedTime);
						ReplaceAll(CreateGameplay());
					}
				}
			}
			break;

		case ScreenCommand::Restart:
			ReplaceAll(CreateGameplay());
			break;

		case ScreenCommand::NextLvl:
			if (const GameplayScreen* gameplay = FindActiveGameplay(m_stack))
			{
				m_runScore += std::max(0, gameplay->GetScore());
				m_runElapsedTime += std::max(0.f, gameplay->GetElapsedTime());
			}
			NextLevel();
			ReplaceAll(CreateGameplay());
			break;

		case ScreenCommand::HowToPlay:
			ReplaceAll(CreateHowToPlay());
			break;

		case ScreenCommand::Pause:
			m_audio.StopAllSfx();
			Push(CreatePause());
			break;

		case ScreenCommand::Resume:
			Pop();
			break;

		case ScreenCommand::ReturnToMenu:
			m_currentLevel = LevelId::Level1;
			m_runScore = 0;
			m_runElapsedTime = 0.f;
			ReplaceAll(CreateMainMenu());
			break;

		case ScreenCommand::Victory:
			Push(CreateGameOver(true));
			break;

		case ScreenCommand::Defeat:
			if (const GameplayScreen* gameplay = FindActiveGameplay(m_stack))
			{
				m_runElapsedTime += std::max(0.f, gameplay->GetElapsedTime());
			}
			Push(CreateGameOver(false));
			break;

		case ScreenCommand::Exit:
			m_audio.StopAllSfx();
			m_audio.StopLoopedSfx();
			m_exitRequested = true;
			break;
	}
}

void ScreenManager::Push(std::unique_ptr<Screen> screen)
{
	m_stack.push_back(std::move(screen));
	m_stack.back()->OnEnter();
}

void ScreenManager::Pop()
{
	if (m_stack.empty())
	{
		return;
	}

	m_stack.back()->OnExit();
	m_stack.pop_back();
}

void ScreenManager::ReplaceAll(std::unique_ptr<Screen> screen)
{
	m_audio.StopAllSfx();
	m_audio.StopLoopedSfx();
	while (!m_stack.empty())
	{
		Pop();
	}
	Push(std::move(screen));
}
