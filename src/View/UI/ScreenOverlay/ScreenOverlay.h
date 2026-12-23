#pragma once

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

class ScreenOverlay
{
private:
	sf::RectangleShape m_shape;

public:
	explicit ScreenOverlay(const sf::Vector2f& screenSize);

	void SetSize(const sf::Vector2f& screenSize);
	void Render(sf::RenderTarget& target) const;
};
