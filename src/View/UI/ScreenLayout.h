#pragma once

#include <cstddef>

#include <SFML/System/Vector2.hpp>

#include "View/UI/UiStyle.h"

namespace ScreenLayout
{
	constexpr sf::Vector2f MAIN_MENU_CARD_SIZE = { 620.f, 520.f };
	constexpr sf::Vector2f PAUSE_CARD_SIZE = { 620.f, 540.f };
	constexpr sf::Vector2f GAME_OVER_CARD_SIZE = { 640.f, 520.f };
	constexpr sf::Vector2f HOW_TO_PLAY_CARD_SIZE = { 820.f, 680.f };

	constexpr float CENTER_DIVISOR = 2.f;
	constexpr float LOGO_CENTER_Y_RATIO = 0.095f;
	constexpr float SUBTITLE_CENTER_Y_RATIO = 0.155f;

	inline sf::Vector2f CardPosition(
		const sf::Vector2f& screenSize,
		const sf::Vector2f& cardSize
	)
	{
		return {
			(screenSize.x - cardSize.x) / CENTER_DIVISOR,
			(screenSize.y - cardSize.y) / CENTER_DIVISOR
		};
	}

	inline sf::Vector2f LogoCenter(const sf::Vector2f& screenSize)
	{
		return { screenSize.x / CENTER_DIVISOR, screenSize.y * LOGO_CENTER_Y_RATIO };
	}

	inline sf::Vector2f SubtitleCenter(const sf::Vector2f& screenSize)
	{
		return { screenSize.x / CENTER_DIVISOR, screenSize.y * SUBTITLE_CENTER_Y_RATIO };
	}

	inline sf::Vector2f ButtonPosition(
		const sf::Vector2f& screenSize,
		const std::size_t index,
		const float startY
	)
	{
		return {
			(screenSize.x - UiStyle::BUTTON_SIZE.x) / CENTER_DIVISOR,
			startY + static_cast<float>(index) * (UiStyle::BUTTON_SIZE.y + UiStyle::BUTTON_SPACING)
		};
	}

	inline sf::Vector2f HudPosition()
	{
		return { UiStyle::SCREEN_MARGIN, UiStyle::SCREEN_MARGIN };
	}
}
