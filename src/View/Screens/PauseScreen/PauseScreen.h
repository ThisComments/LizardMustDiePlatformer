#pragma once

#include <string>

#include <SFML/Graphics/Font.hpp>
#include <SFML/System/Vector2.hpp>

#include "Infrastructure/AudioManager/AudioManager.h"
#include "View/Screens/Screen.h"
#include "View/UI/Menu/Menu.h"
#include "View/UI/ScreenOverlay/ScreenOverlay.h"

class PauseScreen final : public Screen
{
private:
	const sf::Font& m_font;
	sf::Vector2f m_screenSize;
	AudioManager& m_audio;
	ScreenOverlay m_overlay;
	Menu m_menu;
	std::string m_trackTitle;
	std::string m_trackArtist;

	void DrawTrackPanel(sf::RenderWindow& window, const sf::Vector2f& cardPos) const;

public:
	PauseScreen(const sf::Font& font, const sf::Vector2f& screenSize, AudioManager& audio);

	ScreenCommand HandleEvent(
		const sf::Event& event,
		const sf::RenderWindow& window,
		const sf::View& uiView
	) override;
	ScreenCommand Update(float deltaTime) override;
	void Render(sf::RenderWindow& window) const override;
	void OnResize(const ViewConfig& viewConfig) override;
	void OnEnter() override;
	void OnExit() override;
	bool IsOverlay() const override;
};
