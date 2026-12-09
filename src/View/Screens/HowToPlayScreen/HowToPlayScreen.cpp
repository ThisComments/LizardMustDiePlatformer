#include "View/Screens/HowToPlayScreen/HowToPlayScreen.h"

#include <array>
#include <cstddef>
#include <optional>

#include "View/UI/ScreenLayout.h"
#include "View/UI/TextUtils/TextUtils.h"
#include "View/UI/UiStyle.h"

namespace
{
	constexpr std::size_t ITEM_RETURN_TO_MENU = 0;
	constexpr std::size_t CONTROL_ROW_COUNT = 5;
	constexpr const char* CARD_TITLE = "УСТАВ РАТНИКА";
	constexpr const char* SUBTITLE = "ПАМЯТКА ПЕРЕД ПОХОДОМ НА ГИПЕРБОРЕЮ";

	constexpr float BUTTON_BOTTOM_MARGIN = 42.f;
	constexpr float CARD_TITLE_OFFSET_Y = 56.f;
	constexpr float SUBTITLE_OFFSET_Y = 98.f;
	constexpr float DIVIDER_OFFSET_Y = 128.f;
	constexpr float DIVIDER_HORIZONTAL_MARGIN = 80.f;
	constexpr float ROW_HORIZONTAL_MARGIN = 90.f;
	constexpr float ROW_HEIGHT = 68.f;
	constexpr float ROW_SPACING = 12.f;
	constexpr float FIRST_ROW_OFFSET_Y = 150.f;
	constexpr float ROW_LEFT_OFFSET = 45.f;
	constexpr float ROW_TEXT_OFFSET_X = 24.f;
	constexpr float KEY_TEXT_OFFSET_Y = 24.f;
	constexpr float DESC_TEXT_OFFSET_Y = 50.f;
	constexpr float CENTER_DIVISOR = 2.f;
	constexpr sf::Vector2f ROW_TEXT_SHADOW_OFFSET = { 2.f, 2.f };

	struct ControlRow
	{
		const char* keys;
		const char* description;
	};

	constexpr std::array<ControlRow, CONTROL_ROW_COUNT> CONTROL_ROWS = { {
		{ "A / D  или  Стрелки", "Движение богатыря влево и вправо" },
		{ "W / Space / Вверх", "Богатырский прыжок и двойной прыжок" },
		{ "ЛКМ", "Взмах бердышом (рубить ящеров в ближнем бою)" },
		{ "Left Shift", "Славянский прорыв (стремительный рывок)" },
		{ "Q", "Байкальская водица (исцеление ран)" }
	} };

	float CalculateButtonY(const sf::Vector2f& screenSize)
	{
		const sf::Vector2f cardPos = ScreenLayout::CardPosition(
			screenSize,
			ScreenLayout::HOW_TO_PLAY_CARD_SIZE
		);
		return cardPos.y + ScreenLayout::HOW_TO_PLAY_CARD_SIZE.y - UiStyle::BUTTON_SIZE.y - BUTTON_BOTTOM_MARGIN;
	}
}

HowToPlayScreen::HowToPlayScreen(const sf::Font& font, const sf::Vector2f& screenSize)
	:	m_font(font),
		m_screenSize(screenSize),
		m_menu(
			font,
			{ { "ВЕРНУТЬСЯ В ИЗБУ", ButtonTheme::Primary } },
			screenSize,
			CalculateButtonY(screenSize)
		)
{
}

ScreenCommand HowToPlayScreen::HandleEvent(
	const sf::Event& event,
	const sf::RenderWindow& window,
	const sf::View& uiView
)
{
	if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>())
	{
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

	if (*activated == ITEM_RETURN_TO_MENU)
	{
		return ScreenCommand::ReturnToMenu;
	}

	return ScreenCommand::None;
}

ScreenCommand HowToPlayScreen::Update(const float)
{
	return ScreenCommand::None;
}

void HowToPlayScreen::Render(sf::RenderWindow& window) const
{
	DrawPatternedBackground(window, m_screenSize);

	const sf::Vector2f cardPos = ScreenLayout::CardPosition(
		m_screenSize,
		ScreenLayout::HOW_TO_PLAY_CARD_SIZE
	);
	DrawCard(window, cardPos, ScreenLayout::HOW_TO_PLAY_CARD_SIZE);

	DrawCenteredText(
		window,
		m_font,
		CARD_TITLE,
		UiStyle::CARD_TITLE_FONT_SIZE,
		{ m_screenSize.x / CENTER_DIVISOR, cardPos.y + CARD_TITLE_OFFSET_Y },
		UiStyle::GOLD_TEXT_COLOR
	);
	DrawCenteredText(
		window,
		m_font,
		SUBTITLE,
		UiStyle::HUD_SMALL_FONT_SIZE,
		{ m_screenSize.x / CENTER_DIVISOR, cardPos.y + SUBTITLE_OFFSET_Y },
		UiStyle::MUTED_TEXT_COLOR
	);
	DrawDivider(
		window,
		{ m_screenSize.x / CENTER_DIVISOR, cardPos.y + DIVIDER_OFFSET_Y },
		ScreenLayout::HOW_TO_PLAY_CARD_SIZE.x - DIVIDER_HORIZONTAL_MARGIN
	);

	DrawControlRows(window, cardPos);
	m_menu.Render(window);
}

void HowToPlayScreen::OnResize(const ViewConfig& viewConfig)
{
	m_screenSize = viewConfig.logicalSize;
	m_menu.UpdateLayout(m_screenSize, CalculateButtonY(m_screenSize));
}

void HowToPlayScreen::DrawControlRows(
	sf::RenderWindow& window,
	const sf::Vector2f& cardPos
) const
{
	const float rowWidth = ScreenLayout::HOW_TO_PLAY_CARD_SIZE.x - ROW_HORIZONTAL_MARGIN;
	const float firstRowY = cardPos.y + FIRST_ROW_OFFSET_Y;
	const float rowLeft = cardPos.x + ROW_LEFT_OFFSET;

	for (std::size_t i = 0; i < CONTROL_ROWS.size(); ++i)
	{
		const float rowY = firstRowY + static_cast<float>(i) * (ROW_HEIGHT + ROW_SPACING);
		DrawInsetPanel(
			window,
			{ rowLeft, rowY },
			{ rowWidth, ROW_HEIGHT },
			UiStyle::PANEL_FILL_COLOR,
			UiStyle::PANEL_OUTLINE_COLOR
		);

		sf::Text keyText(m_font, ToSfString(CONTROL_ROWS[i].keys), UiStyle::MESSAGE_FONT_SIZE);
		keyText.setFillColor(UiStyle::GOLD_TEXT_COLOR);
		AlignTextLeftCenter(keyText, { rowLeft + ROW_TEXT_OFFSET_X, rowY + KEY_TEXT_OFFSET_Y });
		DrawTextWithShadow(window, keyText, UiStyle::TEXT_SHADOW_COLOR, ROW_TEXT_SHADOW_OFFSET);

		sf::Text descText(m_font, ToSfString(CONTROL_ROWS[i].description), UiStyle::HUD_SMALL_FONT_SIZE);
		descText.setFillColor(UiStyle::TEXT_COLOR);
		AlignTextLeftCenter(descText, { rowLeft + ROW_TEXT_OFFSET_X, rowY + DESC_TEXT_OFFSET_Y });
		DrawTextWithShadow(window, descText, UiStyle::TEXT_SHADOW_COLOR, ROW_TEXT_SHADOW_OFFSET);
	}
}

void HowToPlayScreen::OnEnter()
{
	m_menu.Reset();
}
