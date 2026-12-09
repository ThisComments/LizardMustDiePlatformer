#pragma once

#include <algorithm>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

struct ViewConfig
{
	sf::Vector2f logicalSize;
	sf::FloatRect viewport;
};

namespace ViewLayout
{
	constexpr float VIRTUAL_HEIGHT = 900.f;
	constexpr float DEFAULT_LOGICAL_WIDTH = 1440.f;
	constexpr float MIN_ASPECT_RATIO = 4.f / 3.f;
	constexpr float MAX_ASPECT_RATIO = 2.4f;
	constexpr float FULL_VIEWPORT = 1.f;
	constexpr float CENTER_DIVISOR = 2.f;

	inline ViewConfig CalculateViewConfig(const sf::Vector2u& windowSize)
	{
		if (windowSize.x == 0 || windowSize.y == 0)
		{
			return {
				{ DEFAULT_LOGICAL_WIDTH, VIRTUAL_HEIGHT },
				{ { 0.f, 0.f }, { FULL_VIEWPORT, FULL_VIEWPORT } }
			};
		}

		const float aspect = static_cast<float>(windowSize.x) / static_cast<float>(windowSize.y);

		if (aspect < MIN_ASPECT_RATIO)
		{
			const float viewportHeight = aspect / MIN_ASPECT_RATIO;
			const float viewportTop = (FULL_VIEWPORT - viewportHeight) / CENTER_DIVISOR;
			return {
				{ VIRTUAL_HEIGHT * MIN_ASPECT_RATIO, VIRTUAL_HEIGHT },
				{ { 0.f, viewportTop }, { FULL_VIEWPORT, viewportHeight } }
			};
		}

		if (aspect > MAX_ASPECT_RATIO)
		{
			const float viewportWidth = MAX_ASPECT_RATIO / aspect;
			const float viewportLeft = (FULL_VIEWPORT - viewportWidth) / CENTER_DIVISOR;
			return {
				{ VIRTUAL_HEIGHT * MAX_ASPECT_RATIO, VIRTUAL_HEIGHT },
				{ { viewportLeft, 0.f }, { viewportWidth, FULL_VIEWPORT } }
			};
		}

		return {
			{ VIRTUAL_HEIGHT * aspect, VIRTUAL_HEIGHT },
			{ { 0.f, 0.f }, { FULL_VIEWPORT, FULL_VIEWPORT } }
		};
	}
}
