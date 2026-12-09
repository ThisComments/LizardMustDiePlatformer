#include "View/Screens/PauseScreen/PauseScreen.h"

#include <cstddef>
#include <optional>

#include "View/UI/ScreenLayout.h"
#include "View/UI/TextUtils/TextUtils.h"
#include "View/UI/UiStyle.h"

namespace
{
	constexpr std::size_t ITEM_RESUME = 0;
	constexpr std::size_t ITEM_MENU = 1;
	constexpr const char* TITLE = "ПЕРЕДЫШКА";
	constexpr const char* NOW_PLAYING_LABEL = "СЕЙЧАС ИГРАЕТ ГУСЛЯР";
	constexpr const char* NO_MUSIC_LABEL = "ТИШИНА В ПОХОДЕ";

	constexpr float MENU_OFFSET_Y = 320.f;
	constexpr float CARD_TITLE_OFFSET_Y = 60.f;
	constexpr float DIVIDER_OFFSET_Y = 106.f;
	constexpr float DIVIDER_HORIZONTAL_MARGIN = 80.f;
	constexpr float TRACK_PANEL_HORIZONTAL_MARGIN = 90.f;
	constexpr float TRACK_PANEL_HEIGHT = 150.f;
	constexpr float TRACK_PANEL_OFFSET_X = 45.f;
	constexpr float TRACK_PANEL_OFFSET_Y = 132.f;
	constexpr float NOW_PLAYING_OFFSET_Y = 34.f;
	constexpr float TRACK_TITLE_OFFSET_Y = 78.f;
	constexpr float TRACK_ARTIST_OFFSET_Y = 118.f;
	constexpr float CENTER_DIVISOR = 2.f;

	float CalculatePauseMenuY(const sf::Vector2f& screenSize)
	{
		const sf::Vector2f cardPos = ScreenLayout::CardPosition(
			screenSize,
			ScreenLayout::PAUSE_CARD_SIZE
		);
		return cardPos.y + MENU_OFFSET_Y;
	}
}

PauseScreen::PauseScreen(
	const sf::Font& font,
	const sf::Vector2f& screenSize,
	AudioManager& audio
)
	:	m_font(font),
		m_screenSize(screenSize),
		m_audio(audio),
		m_overlay(screenSize),
		m_menu(
			font,
			{
				{ "ПРОДОЛЖИТЬ СЕЧУ", ButtonTheme::Success },
				{ "ВЕРНУТЬСЯ В ИЗБУ", ButtonTheme::Danger }
			},
			screenSize,
			CalculatePauseMenuY(screenSize)
		)
{
}

ScreenCommand PauseScreen::HandleEvent(
	const sf::Event& event,
	const sf::RenderWindow& window,
	const sf::View& uiView
)
{
	const auto* keyPressed = event.getIf<sf::Event::KeyPressed>();
	if (keyPressed && keyPressed->code == sf::Keyboard::Key::Escape)
	{
		return ScreenCommand::Resume;
	}

	const std::optional<std::size_t> activated = m_menu.HandleEvent(event, window, uiView);
	if (!activated)
	{
		return ScreenCommand::None;
	}

	if (*activated == ITEM_RESUME)
	{
		return ScreenCommand::Resume;
	}

	if (*activated == ITEM_MENU)
	{
		return ScreenCommand::ReturnToMenu;
	}

	return ScreenCommand::None;
}

ScreenCommand PauseScreen::Update(const float)
{
	return ScreenCommand::None;
}

void PauseScreen::Render(sf::RenderWindow& window) const
{
	m_overlay.Render(window);

	const sf::Vector2f cardPos = ScreenLayout::CardPosition(
		m_screenSize,
		ScreenLayout::PAUSE_CARD_SIZE
	);
	DrawCard(window, cardPos, ScreenLayout::PAUSE_CARD_SIZE);

	DrawCenteredText(
		window,
		m_font,
		TITLE,
		UiStyle::CARD_TITLE_FONT_SIZE,
		{ m_screenSize.x / CENTER_DIVISOR, cardPos.y + CARD_TITLE_OFFSET_Y },
		UiStyle::GOLD_TEXT_COLOR
	);
	DrawDivider(
		window,
		{ m_screenSize.x / CENTER_DIVISOR, cardPos.y + DIVIDER_OFFSET_Y },
		ScreenLayout::PAUSE_CARD_SIZE.x - DIVIDER_HORIZONTAL_MARGIN
	);

	DrawTrackPanel(window, cardPos);
	m_menu.Render(window);
}

void PauseScreen::OnResize(const ViewConfig& viewConfig)
{
	m_screenSize = viewConfig.logicalSize;
	m_overlay.SetSize(m_screenSize);
	m_menu.UpdateLayout(m_screenSize, CalculatePauseMenuY(m_screenSize));
}

void PauseScreen::DrawTrackPanel(
	sf::RenderWindow& window,
	const sf::Vector2f& cardPos
) const
{
	const sf::Vector2f trackPanelSize = {
		ScreenLayout::PAUSE_CARD_SIZE.x - TRACK_PANEL_HORIZONTAL_MARGIN,
		TRACK_PANEL_HEIGHT
	};
	const sf::Vector2f trackPanelPos = {
		cardPos.x + TRACK_PANEL_OFFSET_X,
		cardPos.y + TRACK_PANEL_OFFSET_Y
	};
	DrawInsetPanel(
		window,
		trackPanelPos,
		trackPanelSize,
		UiStyle::PANEL_FILL_COLOR,
		UiStyle::PANEL_OUTLINE_COLOR
	);

	if (!m_trackTitle.empty())
	{
		DrawCenteredText(
			window,
			m_font,
			NOW_PLAYING_LABEL,
			UiStyle::HUD_SMALL_FONT_SIZE,
			{ m_screenSize.x / CENTER_DIVISOR, trackPanelPos.y + NOW_PLAYING_OFFSET_Y },
			UiStyle::MUTED_TEXT_COLOR
		);
		DrawCenteredText(
			window,
			m_font,
			m_trackTitle,
			UiStyle::MESSAGE_FONT_SIZE,
			{ m_screenSize.x / CENTER_DIVISOR, trackPanelPos.y + TRACK_TITLE_OFFSET_Y },
			UiStyle::GOLD_TEXT_COLOR
		);
		if (!m_trackArtist.empty())
		{
			DrawCenteredText(
				window,
				m_font,
				m_trackArtist,
				UiStyle::HUD_SMALL_FONT_SIZE,
				{ m_screenSize.x / CENTER_DIVISOR, trackPanelPos.y + TRACK_ARTIST_OFFSET_Y },
				UiStyle::TEXT_COLOR
			);
		}
		return;
	}

	DrawCenteredText(
		window,
		m_font,
		NO_MUSIC_LABEL,
		UiStyle::MESSAGE_FONT_SIZE,
		trackPanelPos + trackPanelSize / CENTER_DIVISOR,
		UiStyle::MUTED_TEXT_COLOR
	);
}

void PauseScreen::OnEnter()
{
	m_menu.Reset();

	m_audio.PauseMusic();
	m_audio.PauseLoopedSfx();
	m_trackTitle = m_audio.GetCurrentTrackTitle();
	m_trackArtist = m_audio.GetCurrentArtist();
}

void PauseScreen::OnExit()
{
	m_audio.ResumeMusic();
	m_audio.ResumeLoopedSfx();
}

bool PauseScreen::IsOverlay() const
{
	return true;
}
