#include "View/Screens/GameplayScreen/GameplayScreen.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <random>
#include <string_view>
#include <vector>

#include <SFML/Graphics/View.hpp>

#include "Domain/Model/Player/PlayerInputEvent.h"
#include "Infrastructure/ResourceManager/AssetPaths.h"

namespace
{
	constexpr const char* HERO_JUMP_SOUND = "hero_jump";
	constexpr const char* HERO_DASH_SOUND = "hero_dash";
	constexpr const char* COLLECT_SOUND = "collect";
	constexpr const char* HERO_HEAL_SOUND = "hero_heal";
	constexpr const char* MELEE_HIT_SOUND = "melee_hit";
	constexpr const char* FRAGILE_TILE_STEP_SOUND = "fragile_tile_step";
	constexpr const char* FRAGILE_TILE_BREAK_SOUND = "fragile_tile_break";
	constexpr const char* CHEST_OPEN_SOUND = "chest_open";

	constexpr std::size_t LIZARD_ALERT_SOUND_COUNT = 12;

	constexpr std::array<const char*, LIZARD_ALERT_SOUND_COUNT> LIZARD_ALERT_SOUNDS = {
		"lizard_alert_1",
		"lizard_alert_2",
		"lizard_alert_3",
		"lizard_alert_4",
		"lizard_alert_5",
		"lizard_alert_6",
		"lizard_alert_7",
		"lizard_alert_8",
		"lizard_alert_9",
		"lizard_alert_10",
		"lizard_alert_11",
		"lizard_alert_12"
	};

	constexpr std::size_t LIZARD_DEATH_SOUND_COUNT = 5;

	constexpr std::array<const char*, LIZARD_DEATH_SOUND_COUNT> LIZARD_DEATH_SOUNDS = {
		"lizard_death_1",
		"lizard_death_2",
		"lizard_death_3",
		"lizard_death_4",
		"lizard_death_5"
	};

	constexpr const char* VICTORY_SOUND = "victory";
	constexpr const char* DEFEAT_SOUND = "defeat";

	const char* PickRandomSound(const char* const* sounds, const std::size_t count)
	{
		static std::mt19937 generator(std::random_device{}());
		std::uniform_int_distribution<std::size_t> distribution(0, count - 1);

		return sounds[distribution(generator)];
	}
}

GameplayScreen::GameplayScreen(
	ResourceManager& resources,
	AudioManager& audioManager,
	const ProjectPaths& paths,
	const ViewConfig& viewConfig,
	const LevelId levelId,
	const int initialScore
)
	:	m_audio(audioManager),
		m_level(levelId, paths),
		m_world(m_level.TakeData(), m_level.GetGravity(), initialScore),
		m_camera(viewConfig, m_world.GetBounds()),
		m_worldRenderer(m_world, m_camera, resources, m_level.GetBackground()),
		m_hud(
			resources,
			m_level.GetObjective(),
			viewConfig.logicalSize,
			m_world.GetPlayer().GetAbilitySpec().effect.type
		),
		m_introBanner(
			resources.GetFont(AssetPaths::UI_FONT),
			viewConfig.logicalSize,
			m_level.GetTitle(),
			m_level.GetObjective(),
			m_hud.GetObjectiveCenter()
		)
{
	m_hud.Update(m_world.GetStats());
	m_worldRenderer.SetInteractPrompt(m_world.GetStats().interactPromptPosition);
	m_camera.Update(m_world.GetPlayer().GetPosition());
}

int GameplayScreen::GetScore() const
{
	return m_world.GetStats().score;
}

float GameplayScreen::GetElapsedTime() const
{
	return m_world.GetStats().elapsedTime;
}

ScreenCommand GameplayScreen::HandleEvent(
	const sf::Event& event,
	const sf::RenderWindow&,
	const sf::View&
)
{
	const auto* keyPressed = event.getIf<sf::Event::KeyPressed>();
	if (keyPressed && keyPressed->code == sf::Keyboard::Key::Escape)
	{
		ReleaseInput();
		return ScreenCommand::Pause;
	}

	m_keyboardHandler.HandleEvent(event);
	return ScreenCommand::None;
}

ScreenCommand GameplayScreen::Update(const float dt)
{
	for (const PlayerInputEvent& inputEvent : m_keyboardHandler.TakeEvents())
	{
		m_world.PushPlayerInput(inputEvent);
	}

	m_world.Update(dt);
	m_camera.Update(m_world.GetPlayer().GetPosition());
	m_worldRenderer.Update(dt);
	m_worldRenderer.SetInteractPrompt(m_world.GetStats().interactPromptPosition);
	m_introBanner.Update(dt);

	const ScreenCommand command = ProcessWorldEvents();
	m_hud.Update(m_world.GetStats());

	if (command != ScreenCommand::None)
	{
		ReleaseInput();
	}
	return command;
}

void GameplayScreen::Render(sf::RenderWindow& window) const
{
	const sf::View uiView = window.getView();

	m_worldRenderer.Render(window);

	window.setView(uiView);
	m_hud.Render(window);
	m_introBanner.Render(window);
}

void GameplayScreen::OnResize(const ViewConfig& viewConfig)
{
	m_camera.SetViewConfig(viewConfig);
	m_camera.Update(m_world.GetPlayer().GetPosition());
	m_hud.SetViewSize(viewConfig.logicalSize);
	m_introBanner.SetViewSize(viewConfig.logicalSize);
}

void GameplayScreen::OnEnter()
{
	const LevelAudioConfig& levelAudio = m_level.GetAudio();

	if (levelAudio.playMusic)
	{
		const std::size_t trackCount = std::min(
			levelAudio.playlistTrackCount,
			levelAudio.playlistTracks.size()
		);
		if (trackCount > 0)
		{
			std::vector<std::string_view> trackIds;
			trackIds.reserve(trackCount);
			for (std::size_t i = 0; i < trackCount; ++i)
			{
				if (levelAudio.playlistTracks[i] != nullptr && *levelAudio.playlistTracks[i] != '\0')
				{
					trackIds.emplace_back(levelAudio.playlistTracks[i]);
				}
			}
			m_audio.PlayPlaylist(trackIds);
		}
		else
		{
			m_audio.PlayMusic();
		}
	}

	if (levelAudio.loopedSfx != nullptr && *levelAudio.loopedSfx != '\0')
	{
		m_audio.PlayLoopedSfx(levelAudio.loopedSfx);
	}
}

void GameplayScreen::OnExit()
{
	m_audio.StopMusic();
	m_audio.StopLoopedSfx();
}

ScreenCommand GameplayScreen::ProcessWorldEvents()
{
	ScreenCommand command = ScreenCommand::None;

	for (const WorldEvent& event : m_world.DrainEvents())
	{
		switch (event.type)
		{
			case WorldEventType::PlayerJumped:
				m_audio.PlaySfx(HERO_JUMP_SOUND);
				break;

			case WorldEventType::PlayerDashed:
				m_audio.PlaySfx(HERO_DASH_SOUND);
				break;

			case WorldEventType::WeaponSound:
			case WorldEventType::AbilitySound:
				if (!event.sound.empty())
				{
					m_audio.PlaySfx(event.sound);
				}
				break;

			case WorldEventType::PlayerDamaged:
			case WorldEventType::LizardDamaged:
				m_audio.PlaySfx(MELEE_HIT_SOUND);
				break;

			case WorldEventType::CollectibleCollected:
				m_audio.PlaySfx(COLLECT_SOUND);
				break;

			case WorldEventType::PlayerHealed:
				m_audio.PlaySfx(HERO_HEAL_SOUND);
				break;

			case WorldEventType::LizardAlert:
				m_audio.PlaySfx(PickRandomSound(LIZARD_ALERT_SOUNDS.data(), LIZARD_ALERT_SOUND_COUNT));
				break;

			case WorldEventType::LizardDied:
				m_audio.PlaySfx(PickRandomSound(LIZARD_DEATH_SOUNDS.data(), LIZARD_DEATH_SOUND_COUNT));
				break;

			case WorldEventType::VictoryReached:
				m_audio.StopAllSfx();
				m_audio.StopLoopedSfx();
				m_audio.PlaySfx(VICTORY_SOUND);
				command = ScreenCommand::Victory;
				break;

			case WorldEventType::PlayerDefeated:
				m_audio.StopAllSfx();
				m_audio.StopLoopedSfx();
				m_audio.PlaySfx(DEFEAT_SOUND);
				command = ScreenCommand::Defeat;
				break;

			case WorldEventType::FragileTileTriggered:
				m_audio.PlaySfx(FRAGILE_TILE_STEP_SOUND);
				break;

			case WorldEventType::FragileTileBroken:
				m_audio.PlaySfx(FRAGILE_TILE_BREAK_SOUND);
				m_worldRenderer.SpawnEffect(VisualId::TileExplosion, event.position);
				break;

			case WorldEventType::ChestOpened:
				m_audio.PlaySfx(CHEST_OPEN_SOUND);
				break;

			case WorldEventType::BossPhaseChanged:
			case WorldEventType::BossDefeated:
				break;
		}
	}

	return command;
}

void GameplayScreen::ReleaseInput()
{
	m_keyboardHandler.Reset();

	m_world.PushPlayerInput({ PlayerInputEventType::MoveLeftReleased });
	m_world.PushPlayerInput({ PlayerInputEventType::MoveRightReleased });
	m_world.PushPlayerInput({ PlayerInputEventType::JumpReleased });
}
