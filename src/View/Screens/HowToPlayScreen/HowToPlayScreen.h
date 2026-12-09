#pragma once

#include <SFML/Graphics/Font.hpp>
#include <SFML/System/Vector2.hpp>

#include "View/Screens/Screen.h"
#include "View/UI/Menu/Menu.h"

class HowToPlayScreen final : public Screen
{
private:
	const sf::Font& m_font;
	sf::Vector2f m_screenSize;
	Menu m_menu;

	void DrawControlRows(sf::RenderWindow& window, const sf::Vector2f& cardPos) const;

public:
	HowToPlayScreen(const sf::Font& font, const sf::Vector2f& screenSize);

	ScreenCommand HandleEvent(
		const sf::Event& event,
		const sf::RenderWindow& window,
		const sf::View& uiView
	) override;
	ScreenCommand Update(float deltaTime) override;
	void Render(sf::RenderWindow& window) const override;
	void OnResize(const ViewConfig& viewConfig) override;
	void OnEnter() override;
};
