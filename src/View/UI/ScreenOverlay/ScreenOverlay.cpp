#include "View/UI/ScreenOverlay/ScreenOverlay.h"

#include <cstdint>

#include <SFML/Graphics/Color.hpp>

#include "View/UI/UiStyle.h"

namespace
{
	constexpr sf::Color OVERLAY_BASE_COLOR(0, 0, 0);

	void ApplyOpacity(sf::RectangleShape& shape, const std::uint8_t alpha)
	{
		sf::Color color = OVERLAY_BASE_COLOR;
		color.a = alpha;
		shape.setFillColor(color);
	}
}

ScreenOverlay::ScreenOverlay(const sf::Vector2f& screenSize)
	:	m_shape(screenSize)
{
	ApplyOpacity(m_shape, UiStyle::OVERLAY_ALPHA);
}

void ScreenOverlay::SetSize(const sf::Vector2f& screenSize)
{
	m_shape.setSize(screenSize);
}

void ScreenOverlay::Render(sf::RenderTarget& target) const
{
	target.draw(m_shape);
}
