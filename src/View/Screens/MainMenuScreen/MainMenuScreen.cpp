#include "View/Screens/MainMenuScreen/MainMenuScreen.h"

#include <cstddef>
#include <optional>

#include "View/UI/ScreenLayout.h"
#include "View/UI/TextUtils/TextUtils.h"
#include "View/UI/UiStyle.h"

namespace
{
	constexpr std::size_t ITEM_START = 0;
	constexpr std::size_t ITEM_HOW_TO_PLAY = 1;
	constexpr std::size_t ITEM_EXIT = 2;

	constexpr const char* LOGO_TITLE = "РУСЫ ПРОТИВ ЯЩЕРОВ";
	constexpr const char* SUBTITLE = "СЛАВЯНСКИЙ ПЛАТФОРМЕР";
	constexpr const char* CARD_HEADER = "КНЯЖЕСКАЯ ИЗБА";
	constexpr const char* FOOTER_HINT = "W / S / Стрелки - выбор    Enter - подтвердить";

	constexpr float MENU_START_OFFSET_Y = 150.f;
	constexpr float CARD_HEADER_OFFSET_Y = 62.f;
	constexpr float DIVIDER_OFFSET_Y = 108.f;
	constexpr float DIVIDER_HORIZONTAL_MARGIN = 80.f;
	constexpr float FOOTER_HINT_OFFSET_Y = 52.f;
	constexpr float CENTER_DIVISOR = 2.f;

	float CalculateMenuStartY(const sf::Vector2f& screenSize)
	{
		const sf::Vector2f cardPos = ScreenLayout::CardPosition(
			screenSize,
			ScreenLayout::MAIN_MENU_CARD_SIZE
		);
		return cardPos.y + MENU_START_OFFSET_Y;
	}
}

MainMenuScreen::MainMenuScreen(const sf::Font& font, const sf::Vector2f& screenSize)
	:	m_font(font),
		m_screenSize(screenSize),
		m_menu(
			font,
			{
				{ "В БОЙ! РУБИТЬ ЯЩЕРОВ", ButtonTheme::Success },
				{ "КАК ИГРАТЬ", ButtonTheme::Alt },
				{ "ВЫЙТИ ИЗ ИГРЫ", ButtonTheme::Danger }
			},
			screenSize,
			CalculateMenuStartY(screenSize)
		)
{
}

ScreenCommand MainMenuScreen::HandleEvent(
	const sf::Event& event,
	const sf::RenderWindow& window,
	const sf::View& uiView
)
{
	const std::optional<std::size_t> activated = m_menu.HandleEvent(event, window, uiView);
	if (!activated)
	{
		return ScreenCommand::None;
	}

	if (*activated == ITEM_START)
	{
		return ScreenCommand::StartGame;
	}

	if (*activated == ITEM_HOW_TO_PLAY)
	{
		return ScreenCommand::HowToPlay;
	}

	if (*activated == ITEM_EXIT)
	{
		return ScreenCommand::Exit;
	}

	return ScreenCommand::None;
}

ScreenCommand MainMenuScreen::Update(const float)
{
	return ScreenCommand::None;
}

void MainMenuScreen::Render(sf::RenderWindow& window) const
{
	DrawPatternedBackground(window, m_screenSize);

	DrawCenteredText(
		window,
		m_font,
		LOGO_TITLE,
		UiStyle::LOGO_FONT_SIZE,
		ScreenLayout::LogoCenter(m_screenSize),
		UiStyle::GOLD_TEXT_COLOR
	);
	DrawCenteredText(
		window,
		m_font,
		SUBTITLE,
		UiStyle::SUBTITLE_FONT_SIZE,
		ScreenLayout::SubtitleCenter(m_screenSize),
		UiStyle::MUTED_TEXT_COLOR
	);

	const sf::Vector2f cardPos = ScreenLayout::CardPosition(
		m_screenSize,
		ScreenLayout::MAIN_MENU_CARD_SIZE
	);
	DrawCard(window, cardPos, ScreenLayout::MAIN_MENU_CARD_SIZE);

	DrawCenteredText(
		window,
		m_font,
		CARD_HEADER,
		UiStyle::CARD_TITLE_FONT_SIZE,
		{ m_screenSize.x / CENTER_DIVISOR, cardPos.y + CARD_HEADER_OFFSET_Y },
		UiStyle::GOLD_TEXT_COLOR
	);
	DrawDivider(
		window,
		{ m_screenSize.x / CENTER_DIVISOR, cardPos.y + DIVIDER_OFFSET_Y },
		ScreenLayout::MAIN_MENU_CARD_SIZE.x - DIVIDER_HORIZONTAL_MARGIN
	);

	m_menu.Render(window);

	DrawCenteredText(
		window,
		m_font,
		FOOTER_HINT,
		UiStyle::HINT_FONT_SIZE,
		{ m_screenSize.x / CENTER_DIVISOR, cardPos.y + ScreenLayout::MAIN_MENU_CARD_SIZE.y + FOOTER_HINT_OFFSET_Y },
		UiStyle::MUTED_TEXT_COLOR
	);
}

void MainMenuScreen::OnResize(const ViewConfig& viewConfig)
{
	m_screenSize = viewConfig.logicalSize;
	m_menu.UpdateLayout(m_screenSize, CalculateMenuStartY(m_screenSize));
}

void MainMenuScreen::OnEnter()
{
	m_menu.Reset();
}
