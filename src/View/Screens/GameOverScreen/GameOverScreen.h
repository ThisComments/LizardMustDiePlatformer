#pragma once

#include <cstdint>

#include <SFML/Graphics/Font.hpp>
#include <SFML/System/Vector2.hpp>

#include "Infrastructure/AudioManager/AudioManager.h"
#include "View/Screens/Screen.h"
#include "View/UI/Menu/Menu.h"
#include "View/UI/ScreenOverlay/ScreenOverlay.h"

enum class GameOverReason : std::uint8_t
{
	Victory = 0,
	FinalVictory,
	Defeat
};

class GameOverScreen final : public Screen
{
private:
	const sf::Font& m_font;
	sf::Vector2f m_screenSize;
	ScreenOverlay m_overlay;
	AudioManager& m_audio;
	Menu m_menu;
	GameOverReason m_reason;

public:
	GameOverScreen(const sf::Font& font, sf::Vector2f screenSize, GameOverReason reason, AudioManager& audio);

	ScreenCommand HandleEvent(const sf::Event& event, const sf::RenderWindow& window) override;
	ScreenCommand Update(float deltaTime) override;
	void Render(sf::RenderWindow& window) const override;
	void OnEnter() override;
	bool IsOverlay() const override;
};
