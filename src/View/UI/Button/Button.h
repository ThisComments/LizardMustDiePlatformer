#pragma once

#include <cstdint>
#include <string>

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/System/Vector2.hpp>

#include "View/UI/UiStyle.h"

class Button
{
private:
	enum class State : std::uint8_t
	{
		Normal = 0,
		Selected = 1,
		Pressed = 2
	};

	sf::Vector2f m_basePosition;
	sf::Vector2f m_size;
	ButtonTheme m_theme;
	sf::RectangleShape m_shape;
	sf::RectangleShape m_topBevel;
	sf::RectangleShape m_leftBevel;
	sf::RectangleShape m_bottomBevel;
	sf::RectangleShape m_rightBevel;
	sf::Text m_label;
	bool m_isSelected;
	bool m_isPressed;

	State GetState() const;
	void ApplyState();
	void UpdateGeometry(const sf::Vector2f& offset);

public:
	Button(
		const sf::Font& font,
		const std::string& label,
		const sf::Vector2f& position,
		const sf::Vector2f& size,
		ButtonTheme theme = ButtonTheme::Primary
	);

	void SetPosition(const sf::Vector2f& position);
	void SetSelected(bool isSelected);
	void SetPressed(bool isPressed);
	bool Contains(const sf::Vector2f& point) const;
	void Render(sf::RenderTarget& target) const;
};
