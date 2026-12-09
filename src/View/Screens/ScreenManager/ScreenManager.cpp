#include "View/Screens/ScreenManager/ScreenManager.h"

#include <algorithm>
#include <utility>

#include "Infrastructure/Level/LevelConfig.h"
#include "Infrastructure/ResourceManager/AssetPaths.h"
#include "View/Screens/GameOverScreen/GameOverScreen.h"
#include "View/Screens/GameplayScreen/GameplayScreen.h"
#include "View/Screens/HowToPlayScreen/HowToPlayScreen.h"
#include "View/Screens/MainMenuScreen/MainMenuScreen.h"
#include "View/Screens/PauseScreen/PauseScreen.h"

namespace
{
	constexpr int DEFEAT_SCORE_DIVISOR = 2;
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
		m_levelStartScore(0),
		m_completedLevelScore(0),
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

void ScreenManager::Update(const float deltaTime)
{
	if (m_stack.empty())
	{
		return;
	}

	Apply(m_stack.back()->Update(deltaTime));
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
	return std::make_unique<MainMenuScreen>(m_font, m_viewConfig.logicalSize);
}

std::unique_ptr<Screen> ScreenManager::CreateGameplay() const
{
	return std::make_unique<GameplayScreen>(
		m_resources,
		m_audio,
		m_paths,
		m_viewConfig,
		m_currentLevel,
		m_levelStartScore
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

	return std::make_unique<GameOverScreen>(m_font, m_viewConfig.logicalSize, reason, m_audio);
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
			m_levelStartScore = 0;
			m_completedLevelScore = 0;
			ReplaceAll(CreateGameplay());
			break;

		case ScreenCommand::Restart:
			m_completedLevelScore = m_levelStartScore;
			ReplaceAll(CreateGameplay());
			break;

		case ScreenCommand::NextLvl:
			m_levelStartScore = m_completedLevelScore;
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
			m_levelStartScore = 0;
			m_completedLevelScore = 0;
			ReplaceAll(CreateMainMenu());
			break;

		case ScreenCommand::Victory:
			if (!m_stack.empty())
			{
				if (const auto* gameplay = dynamic_cast<const GameplayScreen*>(m_stack.back().get()))
				{
					m_completedLevelScore = gameplay->GetScore();
				}
			}
			Push(CreateGameOver(true));
			break;

		case ScreenCommand::Defeat:
			if (!m_stack.empty())
			{
				if (const auto* gameplay = dynamic_cast<const GameplayScreen*>(m_stack.back().get()))
				{
					m_levelStartScore = std::max(0, gameplay->GetScore()) / DEFEAT_SCORE_DIVISOR;
					m_completedLevelScore = m_levelStartScore;
				}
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
