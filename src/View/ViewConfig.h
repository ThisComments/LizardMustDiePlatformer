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

	inline ViewConfig CalculateViewConfig(const sf::Vector2u& windowSize)
	{
		if (windowSize.x == 0 || windowSize.y == 0)
		{
			return {
				{ DEFAULT_LOGICAL_WIDTH, VIRTUAL_HEIGHT },
				{ { 0.f, 0.f }, { 1.f, 1.f } }
			};
		}

		const float aspect = static_cast<float>(windowSize.x) / static_cast<float>(windowSize.y);

		if (aspect < MIN_ASPECT_RATIO)
		{
			const float viewportHeight = aspect / MIN_ASPECT_RATIO;
			const float viewportTop = (1.f - viewportHeight) / 2.f;
			return {
				{ VIRTUAL_HEIGHT * MIN_ASPECT_RATIO, VIRTUAL_HEIGHT },
				{ { 0.f, viewportTop }, { 1.f, viewportHeight } }
			};
		}

		if (aspect > MAX_ASPECT_RATIO)
		{
			const float viewportWidth = MAX_ASPECT_RATIO / aspect;
			const float viewportLeft = (1.f - viewportWidth) / 2.f;
			return {
				{ VIRTUAL_HEIGHT * MAX_ASPECT_RATIO, VIRTUAL_HEIGHT },
				{ { viewportLeft, 0.f }, { viewportWidth, 1.f } }
			};
		}

		return {
			{ VIRTUAL_HEIGHT * aspect, VIRTUAL_HEIGHT },
			{ { 0.f, 0.f }, { 1.f, 1.f } }
		};
	}
}
