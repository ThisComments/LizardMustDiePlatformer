#include "View/Screens/GameOverScreen/GameOverScreen.h"

#include <cstddef>
#include <optional>
#include <vector>

#include "View/UI/ScreenLayout.h"
#include "View/UI/TextUtils/TextUtils.h"
#include "View/UI/UiStyle.h"

namespace
{
	constexpr std::size_t ITEM_PRIMARY = 0;
	constexpr std::size_t ITEM_MENU = 1;

	constexpr const char* VICTORY_TITLE = "ЯЩЕРЫ РАЗБИТЫ!";
	constexpr const char* VICTORY_MESSAGE = "Земли Гипербореи очищены\nот окаянной скверны!";
	constexpr const char* FINAL_VICTORY_TITLE = "ВЕЛИКАЯ ПОБЕДА!";
	constexpr const char* FINAL_VICTORY_MESSAGE = "Все ящеры снова разбиты!\nРусь может спать спокойно!";
	constexpr const char* DEFEAT_TITLE = "БОГАТЫРЬ ПАЛ";
	constexpr const char* DEFEAT_MESSAGE = "Ящеры одолели дружину\nв этом бою...";

	constexpr const char* VICTORY_HINT = "Enter — дальше    R — заново    Esc — в избу";
	constexpr const char* FINAL_VICTORY_HINT = "Enter — новый поход    R — заново    Esc — в избу";
	constexpr const char* DEFEAT_HINT = "R — новый поход    Esc — вернуться в избу";

	constexpr float MENU_OFFSET_Y = 275.f;
	constexpr float CARD_TITLE_OFFSET_Y = 62.f;
	constexpr float DIVIDER_OFFSET_Y = 108.f;
	constexpr float DIVIDER_HORIZONTAL_MARGIN = 80.f;
	constexpr float BANNER_HORIZONTAL_MARGIN = 90.f;
	constexpr float BANNER_HEIGHT = 105.f;
	constexpr float BANNER_OFFSET_X = 45.f;
	constexpr float BANNER_OFFSET_Y = 135.f;
	constexpr float HINT_OFFSET_Y = 45.f;
	constexpr float CENTER_DIVISOR = 2.f;

	float CalculateGameOverMenuY(const sf::Vector2f& screenSize)
	{
		const sf::Vector2f cardPos = ScreenLayout::CardPosition(
			screenSize,
			ScreenLayout::GAME_OVER_CARD_SIZE
		);
		return cardPos.y + MENU_OFFSET_Y;
	}

	std::vector<MenuItemSpec> BuildMenuItems(const GameOverReason reason)
	{
		switch (reason)
		{
			case GameOverReason::Victory:
				return {
					{ "ДАЛЬШЕ", ButtonTheme::Gold },
					{ "ВЫЙТИ В ИЗБУ", ButtonTheme::Danger }
				};

			case GameOverReason::FinalVictory:
				return {
					{ "НОВЫЙ ПОХОД", ButtonTheme::Gold },
					{ "ВЫЙТИ В ИЗБУ", ButtonTheme::Danger }
				};

			case GameOverReason::Defeat:
				return {
					{ "ОТОМСТИТЬ ЯЩЕРАМ", ButtonTheme::Success },
					{ "ВЫЙТИ В ИЗБУ", ButtonTheme::Danger }
				};
		}

		return {};
	}

	const char* GetTitle(const GameOverReason reason)
	{
		switch (reason)
		{
			case GameOverReason::Victory:
				return VICTORY_TITLE;
			case GameOverReason::FinalVictory:
				return FINAL_VICTORY_TITLE;
			case GameOverReason::Defeat:
				return DEFEAT_TITLE;
		}

		return DEFEAT_TITLE;
	}

	const char* GetMessage(const GameOverReason reason)
	{
		switch (reason)
		{
			case GameOverReason::Victory:
				return VICTORY_MESSAGE;
			case GameOverReason::FinalVictory:
				return FINAL_VICTORY_MESSAGE;
			case GameOverReason::Defeat:
				return DEFEAT_MESSAGE;
		}

		return DEFEAT_MESSAGE;
	}

	const char* GetHint(const GameOverReason reason)
	{
		switch (reason)
		{
			case GameOverReason::Victory:
				return VICTORY_HINT;
			case GameOverReason::FinalVictory:
				return FINAL_VICTORY_HINT;
			case GameOverReason::Defeat:
				return DEFEAT_HINT;
		}

		return DEFEAT_HINT;
	}

	ScreenCommand GetPrimaryCommand(const GameOverReason reason)
	{
		switch (reason)
		{
			case GameOverReason::Victory:
				return ScreenCommand::NextLvl;
			case GameOverReason::FinalVictory:
				return ScreenCommand::StartGame;
			case GameOverReason::Defeat:
				return ScreenCommand::Restart;
		}

		return ScreenCommand::Restart;
	}
}

GameOverScreen::GameOverScreen(
	const sf::Font& font,
	const sf::Vector2f& screenSize,
	const GameOverReason reason,
	AudioManager& audio
)
	:	m_font(font),
		m_screenSize(screenSize),
		m_overlay(screenSize),
		m_audio(audio),
		m_menu(font, BuildMenuItems(reason), screenSize, CalculateGameOverMenuY(screenSize)),
		m_reason(reason)
{
}

ScreenCommand GameOverScreen::HandleEvent(
	const sf::Event& event,
	const sf::RenderWindow& window,
	const sf::View& uiView
)
{
	if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>())
	{
		if (keyPressed->code == sf::Keyboard::Key::R)
		{
			return ScreenCommand::Restart;
		}

		if (keyPressed->code == sf::Keyboard::Key::Escape)
		{
			return ScreenCommand::ReturnToMenu;
		}
	}

	const std::optional<std::size_t> activated = m_menu.HandleEvent(event, window, uiView);
	if (!activated)
	{
		return ScreenCommand::None;
	}

	if (*activated == ITEM_PRIMARY)
	{
		return GetPrimaryCommand(m_reason);
	}

	if (*activated == ITEM_MENU)
	{
		return ScreenCommand::ReturnToMenu;
	}

	return ScreenCommand::None;
}

ScreenCommand GameOverScreen::Update(const float)
{
	return ScreenCommand::None;
}

void GameOverScreen::Render(sf::RenderWindow& window) const
{
	const bool isVictory = m_reason != GameOverReason::Defeat;

	m_overlay.Render(window);

	const sf::Vector2f cardPos = ScreenLayout::CardPosition(
		m_screenSize,
		ScreenLayout::GAME_OVER_CARD_SIZE
	);
	DrawCard(window, cardPos, ScreenLayout::GAME_OVER_CARD_SIZE);

	DrawCenteredText(
		window,
		m_font,
		GetTitle(m_reason),
		UiStyle::CARD_TITLE_FONT_SIZE,
		{ m_screenSize.x / CENTER_DIVISOR, cardPos.y + CARD_TITLE_OFFSET_Y },
		isVictory ? UiStyle::VICTORY_COLOR : UiStyle::DEFEAT_COLOR
	);
	DrawDivider(
		window,
		{ m_screenSize.x / CENTER_DIVISOR, cardPos.y + DIVIDER_OFFSET_Y },
		ScreenLayout::GAME_OVER_CARD_SIZE.x - DIVIDER_HORIZONTAL_MARGIN
	);

	const sf::Vector2f bannerSize = {
		ScreenLayout::GAME_OVER_CARD_SIZE.x - BANNER_HORIZONTAL_MARGIN,
		BANNER_HEIGHT
	};
	const sf::Vector2f bannerPos = {
		cardPos.x + BANNER_OFFSET_X,
		cardPos.y + BANNER_OFFSET_Y
	};
	DrawInsetPanel(
		window,
		bannerPos,
		bannerSize,
		UiStyle::PANEL_FILL_COLOR,
		isVictory ? UiStyle::CARD_OUTLINE_COLOR : UiStyle::DEFEAT_COLOR
	);

	DrawCenteredText(
		window,
		m_font,
		GetMessage(m_reason),
		UiStyle::MESSAGE_FONT_SIZE,
		bannerPos + bannerSize / CENTER_DIVISOR,
		isVictory ? UiStyle::TEXT_COLOR : UiStyle::DEFEAT_MESSAGE_COLOR
	);

	m_menu.Render(window);

	DrawCenteredText(
		window,
		m_font,
		GetHint(m_reason),
		UiStyle::HINT_FONT_SIZE,
		{ m_screenSize.x / CENTER_DIVISOR, cardPos.y + ScreenLayout::GAME_OVER_CARD_SIZE.y + HINT_OFFSET_Y },
		UiStyle::MUTED_TEXT_COLOR
	);
}

void GameOverScreen::OnResize(const ViewConfig& viewConfig)
{
	m_screenSize = viewConfig.logicalSize;
	m_overlay.SetSize(m_screenSize);
	m_menu.UpdateLayout(m_screenSize, CalculateGameOverMenuY(m_screenSize));
}

void GameOverScreen::OnEnter()
{
	m_menu.Reset();
	m_audio.StopMusic();
}

bool GameOverScreen::IsOverlay() const
{
	return true;
}
