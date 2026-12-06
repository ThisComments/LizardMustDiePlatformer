#include "Screens/GameplayScreen/GameplayScreen.h"

#include <array>
#include <cstddef>
#include <random>

#include "Infrastructure/Input/PlayerInputEvent.h"
#include "Infrastructure/LevelRepository/LevelRepository.h"

namespace
{
	constexpr const char* LEVEL_1_FILE = "level1_hyperborea.txt";
	constexpr const char* LEVEL_2_FILE = "level2_airship.txt";
	constexpr const char* LEVEL_3_FILE = "level3_atlantis.txt";

	constexpr const char* HERO_JUMP_SOUND = "hero_jump";
	constexpr const char* HERO_DASH_SOUND = "hero_dash";
	constexpr const char* COLLECT_SOUND = "collect";
	constexpr const char* HERO_HEAL_SOUND = "hero_heal";
	constexpr const char* MELEE_HIT_SOUND = "melee_hit";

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

	const char* ResolveLevelFile(const LevelId level)
	{
		switch (level)
		{
			case LI_LEVEL_1:
				return LEVEL_1_FILE;

			case LI_LEVEL_2:
				return LEVEL_2_FILE;

			case LI_LEVEL_3:
				return LEVEL_3_FILE;
		}

		return LEVEL_1_FILE;
	}

	const char* PickRandomSound(const char* const* sounds, const std::size_t count)
	{
		static std::mt19937 generator(std::random_device{}());
		std::uniform_int_distribution<std::size_t> distribution(0, count - 1);

		return sounds[distribution(generator)];
	}
}

World GameplayScreen::CreateWorld(const ProjectPaths& paths, const LevelId level)
{
	return World(LevelRepository().Load(paths.Levels() / ResolveLevelFile(level)));
}

GameplayScreen::GameplayScreen(
	ResourceManager& resources,
	AudioManager& audioManager,
	const ProjectPaths& paths,
	const sf::Vector2f viewSize,
	const LevelId level
)
	: 	m_audio(audioManager),
		m_world(CreateWorld(paths, level)),
		m_camera(viewSize, m_world.GetBounds()),
		m_worldRenderer(m_world, m_camera, resources),
		m_hud(resources)
{
	m_hud.Update(m_world.GetStats());
	m_camera.Update(m_world.GetPlayer().GetPosition());
}

ScreenCommand GameplayScreen::HandleEvent(const sf::Event& event, const sf::RenderWindow&)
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

ScreenCommand GameplayScreen::Update(const float deltaTime)
{
	for (const PlayerInputEvent& inputEvent : m_keyboardHandler.TakeEvents())
	{
		m_world.PushPlayerInput(inputEvent);
	}

	m_world.Update(deltaTime);
	m_camera.Update(m_world.GetPlayer().GetPosition());
	m_worldRenderer.Update(deltaTime);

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
	m_worldRenderer.Render(window);

	window.setView(window.getDefaultView());
	m_hud.Render(window);
}

void GameplayScreen::OnEnter()
{
	m_audio.PlayMusic();
}

void GameplayScreen::OnExit()
{
	m_audio.StopMusic();
}

ScreenCommand GameplayScreen::ProcessWorldEvents()
{
	ScreenCommand command = ScreenCommand::None;

	for (const WorldEvent& event : m_world.DrainEvents())
	{
		switch (event.type)
		{
			case EVENT_PLAYER_JUMPED:
				m_audio.PlaySfx(HERO_JUMP_SOUND);
				break;

			case EVENT_PLAYER_DASHED:
				m_audio.PlaySfx(HERO_DASH_SOUND);
				break;

			
			case EVENT_PLAYER_DAMAGED:
			case EVENT_LIZARD_DAMAGED:
				m_audio.PlaySfx(MELEE_HIT_SOUND);
				break;

			case EVENT_COLLECTIBLE_COLLECTED:
				m_audio.PlaySfx(COLLECT_SOUND);
				break;

			case EVENT_PLAYER_HEALED:
				m_audio.PlaySfx(HERO_HEAL_SOUND);
				break;

			case EVENT_LIZARD_ALERT:
				m_audio.PlaySfx(PickRandomSound(LIZARD_ALERT_SOUNDS.data(), LIZARD_ALERT_SOUND_COUNT));
				break;

			case EVENT_LIZARD_DIED:
				m_audio.PlaySfx(PickRandomSound(LIZARD_DEATH_SOUNDS.data(), LIZARD_DEATH_SOUND_COUNT));
				break;

			case EVENT_WEAPON_SOUND:
				if (!event.sound.empty())
				{
					m_audio.PlaySfx(event.sound);
				}
				break;

			case EVENT_VICTORY_REACHED:
				m_audio.PlaySfx(VICTORY_SOUND);
				command = ScreenCommand::Victory;
				break;

			case EVENT_PLAYER_DEFEATED:
				m_audio.PlaySfx(DEFEAT_SOUND);
				command = ScreenCommand::Defeat;
				break;
		}
	}

	return command;
}

void GameplayScreen::ReleaseInput()
{
	m_keyboardHandler.Reset();

	m_world.PushPlayerInput({ INPUT_MOVE_LEFT_RELEASED });
	m_world.PushPlayerInput({ INPUT_MOVE_RIGHT_RELEASED });
	m_world.PushPlayerInput({ INPUT_JUMP_RELEASED });
}
