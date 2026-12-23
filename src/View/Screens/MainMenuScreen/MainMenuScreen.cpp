#include "View/Screens/MainMenuScreen/MainMenuScreen.h"

#include <algorithm>
#include <string>

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Window/Mouse.hpp>

#include "View/UI/ScreenLayout.h"
#include "View/UI/TextUtils/TextUtils.h"
#include "View/UI/UiStyle.h"

namespace
{
	constexpr std::size_t ITEM_START = 0;
	constexpr std::size_t ITEM_LOAD_SAVE = 1;
	constexpr std::size_t ITEM_HOW_TO_PLAY = 2;
	constexpr std::size_t ITEM_EXIT = 3;

	constexpr const char* LOGO_TITLE = "РУСЫ ПРОТИВ ЯЩЕРОВ";
	constexpr const char* SUBTITLE = "СЛАВЯНСКИЙ ПЛАТФОРМЕР";
	constexpr const char* CARD_HEADER = "КНЯЖЕСКАЯ ИЗБА";
	constexpr const char* FOOTER_HINT = "W / S / Стрелки - выбор    Enter - подтвердить";

	constexpr const char* LOAD_DIALOG_TITLE = "ЗАГРУЗКА СОХРАНЕНИЯ";
	constexpr const char* LOAD_DIALOG_EMPTY = "Сохранений пока нет.";
	constexpr const char* LOAD_DIALOG_HINT = "W / S / Стрелки - выбор    Enter - загрузить    Esc - назад";
	constexpr const char* LABEL_LOAD = "ЗАГРУЗИТЬ";
	constexpr const char* LABEL_BACK = "НАЗАД";

	constexpr float MENU_START_OFFSET_Y = 150.f;
	constexpr float CARD_HEADER_OFFSET_Y = 62.f;
	constexpr float DIVIDER_OFFSET_Y = 108.f;
	constexpr float DIVIDER_HORIZONTAL_MARGIN = 80.f;
	constexpr float FOOTER_HINT_OFFSET_Y = 52.f;

	constexpr sf::Vector2f LOAD_DIALOG_SIZE = { 760.f, 520.f };
	constexpr float LOAD_DIALOG_TITLE_OFFSET_Y = 52.f;
	constexpr float LOAD_DIALOG_DIVIDER_OFFSET_Y = 94.f;
	constexpr float LOAD_LIST_OFFSET_X = 50.f;
	constexpr float LOAD_LIST_OFFSET_Y = 122.f;
	constexpr float LOAD_LIST_WIDTH = 660.f;
	constexpr float LOAD_ROW_HEIGHT = 48.f;
	constexpr float LOAD_ROW_GAP = 8.f;
	constexpr float LOAD_ROW_OUTLINE_THICKNESS = 2.f;
	constexpr std::size_t MAX_VISIBLE_SAVES = 5;
	constexpr float LOAD_EMPTY_OFFSET_Y = 230.f;
	constexpr float LOAD_DIALOG_BUTTON_OFFSET_Y = 428.f;
	constexpr sf::Vector2f LOAD_DIALOG_BUTTON_SIZE = { 260.f, 58.f };
	constexpr float LOAD_DIALOG_BUTTON_GAP = 36.f;

	float CalculateMenuStartY(const sf::Vector2f& screenSize)
	{
		const sf::Vector2f cardPos = ScreenLayout::CardPosition(
			screenSize,
			ScreenLayout::MAIN_MENU_CARD_SIZE
		);
		return cardPos.y + MENU_START_OFFSET_Y;
	}

	std::string FormatSaveEntryLabel(const SaveEntry& entry)
	{
		return entry.name
			+ "   Ур. " + std::to_string(entry.data.nextLevel)
			+ "   Счёт: " + std::to_string(entry.data.score)
			+ "   " + FormatRunTime(entry.data.elapsedTime);
	}
}

MainMenuScreen::MainMenuScreen(
	const sf::Font& font,
	const sf::Vector2f& screenSize,
	const ProjectPaths& paths
)
	:	m_font(font),
		m_paths(paths),
		m_screenSize(screenSize),
		m_overlay(screenSize),
		m_menu(
			font,
			{
				{ "В БОЙ! РУБИТЬ ЯЩЕРОВ", ButtonTheme::Success },
				{ "ЗАГРУЗИТЬ ИГРУ", ButtonTheme::Gold },
				{ "КАК ИГРАТЬ", ButtonTheme::Alt },
				{ "ВЫЙТИ ИЗ ИГРЫ", ButtonTheme::Danger }
			},
			screenSize,
			CalculateMenuStartY(screenSize)
		),
		m_loadDialogOpen(false),
		m_selectedSaveIndex(0),
		m_scrollOffset(0),
		m_loadButton(font, LABEL_LOAD, { 0.f, 0.f }, LOAD_DIALOG_BUTTON_SIZE, ButtonTheme::Success),
		m_cancelButton(font, LABEL_BACK, { 0.f, 0.f }, LOAD_DIALOG_BUTTON_SIZE, ButtonTheme::Danger),
		m_selectedDialogButton(LoadDialogButtonId::Load)
{
	UpdateLoadDialogLayout();
}

std::optional<SaveData> MainMenuScreen::GetSelectedSave() const
{
	return m_selectedSaveData;
}

ScreenCommand MainMenuScreen::HandleEvent(
	const sf::Event& event,
	const sf::RenderWindow& window,
	const sf::View& uiView
)
{
	if (m_loadDialogOpen)
	{
		return HandleLoadDialogEvent(event, window, uiView);
	}

	const std::optional<std::size_t> activated = m_menu.HandleEvent(event, window, uiView);
	if (!activated)
	{
		return ScreenCommand::None;
	}

	if (*activated == ITEM_START)
	{
		return ScreenCommand::StartGame;
	}

	if (*activated == ITEM_LOAD_SAVE)
	{
		OpenLoadDialog();
		return ScreenCommand::None;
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
		{ m_screenSize.x / 2.f, cardPos.y + CARD_HEADER_OFFSET_Y },
		UiStyle::GOLD_TEXT_COLOR
	);
	DrawDivider(
		window,
		{ m_screenSize.x / 2.f, cardPos.y + DIVIDER_OFFSET_Y },
		ScreenLayout::MAIN_MENU_CARD_SIZE.x - DIVIDER_HORIZONTAL_MARGIN
	);

	m_menu.Render(window);

	DrawCenteredText(
		window,
		m_font,
		FOOTER_HINT,
		UiStyle::HINT_FONT_SIZE,
		{ m_screenSize.x / 2.f, cardPos.y + ScreenLayout::MAIN_MENU_CARD_SIZE.y + FOOTER_HINT_OFFSET_Y },
		UiStyle::MUTED_TEXT_COLOR
	);

	if (m_loadDialogOpen)
	{
		RenderLoadDialog(window);
	}
}

void MainMenuScreen::OnResize(const ViewConfig& viewConfig)
{
	m_screenSize = viewConfig.logicalSize;
	m_overlay.SetSize(m_screenSize);
	m_menu.UpdateLayout(m_screenSize, CalculateMenuStartY(m_screenSize));
	UpdateLoadDialogLayout();
}

void MainMenuScreen::OnEnter()
{
	m_menu.Reset();
	CloseLoadDialog();
}

void MainMenuScreen::OpenLoadDialog()
{
	m_saves = SaveSystem::ListSaves(m_paths);
	m_selectedSaveIndex = 0;
	m_scrollOffset = 0;
	m_selectedSaveData.reset();
	m_loadDialogOpen = true;
	ClearDialogPressed();
	SetDialogSelectedButton(m_saves.empty() ? LoadDialogButtonId::Cancel : LoadDialogButtonId::Load);
	UpdateLoadDialogLayout();
}

void MainMenuScreen::CloseLoadDialog()
{
	m_loadDialogOpen = false;
	m_saves.clear();
	m_selectedSaveIndex = 0;
	m_scrollOffset = 0;
	ClearDialogPressed();
}

void MainMenuScreen::UpdateLoadDialogLayout()
{
	const sf::Vector2f dialogPos = ScreenLayout::CardPosition(m_screenSize, LOAD_DIALOG_SIZE);
	const float buttonY = dialogPos.y + LOAD_DIALOG_BUTTON_OFFSET_Y;

	if (m_saves.empty())
	{
		m_cancelButton.SetPosition({
			dialogPos.x + (LOAD_DIALOG_SIZE.x - LOAD_DIALOG_BUTTON_SIZE.x) / 2.f,
			buttonY
		});
		return;
	}

	const float totalWidth = LOAD_DIALOG_BUTTON_SIZE.x * 2.f + LOAD_DIALOG_BUTTON_GAP;
	const float startX = dialogPos.x + (LOAD_DIALOG_SIZE.x - totalWidth) / 2.f;
	m_loadButton.SetPosition({ startX, buttonY });
	m_cancelButton.SetPosition({ startX + LOAD_DIALOG_BUTTON_SIZE.x + LOAD_DIALOG_BUTTON_GAP, buttonY });
}

void MainMenuScreen::EnsureSelectionVisible()
{
	if (m_saves.empty())
	{
		m_scrollOffset = 0;
		return;
	}

	if (m_selectedSaveIndex < m_scrollOffset)
	{
		m_scrollOffset = m_selectedSaveIndex;
	}
	else if (m_selectedSaveIndex >= m_scrollOffset + MAX_VISIBLE_SAVES)
	{
		m_scrollOffset = m_selectedSaveIndex - MAX_VISIBLE_SAVES + 1;
	}
}

void MainMenuScreen::SelectSave(const std::size_t index)
{
	if (m_saves.empty() || index >= m_saves.size())
	{
		return;
	}

	m_selectedSaveIndex = index;
	EnsureSelectionVisible();
}

void MainMenuScreen::SetDialogSelectedButton(const LoadDialogButtonId buttonId)
{
	m_selectedDialogButton = buttonId;
	m_loadButton.SetSelected(buttonId == LoadDialogButtonId::Load);
	m_cancelButton.SetSelected(buttonId == LoadDialogButtonId::Cancel);
}

void MainMenuScreen::ClearDialogPressed()
{
	m_pressedDialogButton.reset();
	m_loadButton.SetPressed(false);
	m_cancelButton.SetPressed(false);
}

sf::FloatRect MainMenuScreen::GetSaveRowBounds(const std::size_t visibleIndex) const
{
	const sf::Vector2f dialogPos = ScreenLayout::CardPosition(m_screenSize, LOAD_DIALOG_SIZE);
	const float rowY = dialogPos.y + LOAD_LIST_OFFSET_Y
		+ static_cast<float>(visibleIndex) * (LOAD_ROW_HEIGHT + LOAD_ROW_GAP);
	return sf::FloatRect(
		{ dialogPos.x + LOAD_LIST_OFFSET_X, rowY },
		{ LOAD_LIST_WIDTH, LOAD_ROW_HEIGHT }
	);
}

std::optional<std::size_t> MainMenuScreen::FindSaveRowAt(const sf::Vector2f& point) const
{
	const std::size_t visibleCount = std::min(MAX_VISIBLE_SAVES, m_saves.size() - m_scrollOffset);
	for (std::size_t i = 0; i < visibleCount; ++i)
	{
		if (GetSaveRowBounds(i).contains(point))
		{
			return m_scrollOffset + i;
		}
	}

	return std::nullopt;
}

std::optional<MainMenuScreen::LoadDialogButtonId> MainMenuScreen::FindDialogButtonAt(
	const sf::Vector2f& point
) const
{
	if (!m_saves.empty() && m_loadButton.Contains(point))
	{
		return LoadDialogButtonId::Load;
	}

	if (m_cancelButton.Contains(point))
	{
		return LoadDialogButtonId::Cancel;
	}

	return std::nullopt;
}

ScreenCommand MainMenuScreen::ActivateSelectedSave()
{
	if (m_saves.empty() || m_selectedSaveIndex >= m_saves.size())
	{
		return ScreenCommand::None;
	}

	m_selectedSaveData = m_saves[m_selectedSaveIndex].data;
	return ScreenCommand::LoadSave;
}

ScreenCommand MainMenuScreen::HandleLoadDialogEvent(
	const sf::Event& event,
	const sf::RenderWindow& window,
	const sf::View& uiView
)
{
	if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>())
	{
		return HandleLoadDialogKey(keyPressed->code);
	}

	if (const auto* mouseMoved = event.getIf<sf::Event::MouseMoved>())
	{
		const sf::Vector2f point = window.mapPixelToCoords(mouseMoved->position, uiView);
		if (const std::optional<std::size_t> row = FindSaveRowAt(point))
		{
			SelectSave(*row);
		}
		else if (const std::optional<LoadDialogButtonId> hit = FindDialogButtonAt(point))
		{
			SetDialogSelectedButton(*hit);
		}
		return ScreenCommand::None;
	}

	if (const auto* mousePressed = event.getIf<sf::Event::MouseButtonPressed>())
	{
		if (mousePressed->button != sf::Mouse::Button::Left)
		{
			return ScreenCommand::None;
		}

		ClearDialogPressed();
		const sf::Vector2f point = window.mapPixelToCoords(mousePressed->position, uiView);
		if (const std::optional<std::size_t> row = FindSaveRowAt(point))
		{
			SelectSave(*row);
			SetDialogSelectedButton(LoadDialogButtonId::Load);
			return ScreenCommand::None;
		}

		if (const std::optional<LoadDialogButtonId> hit = FindDialogButtonAt(point))
		{
			SetDialogSelectedButton(*hit);
			m_pressedDialogButton = hit;
			if (*hit == LoadDialogButtonId::Load)
			{
				m_loadButton.SetPressed(true);
			}
			else
			{
				m_cancelButton.SetPressed(true);
			}
		}
		return ScreenCommand::None;
	}

	if (const auto* mouseReleased = event.getIf<sf::Event::MouseButtonReleased>())
	{
		if (mouseReleased->button != sf::Mouse::Button::Left)
		{
			return ScreenCommand::None;
		}

		const std::optional<LoadDialogButtonId> pressed = m_pressedDialogButton;
		ClearDialogPressed();

		const sf::Vector2f point = window.mapPixelToCoords(mouseReleased->position, uiView);
		if (const std::optional<LoadDialogButtonId> hit = FindDialogButtonAt(point))
		{
			if (pressed && *hit == *pressed)
			{
				if (*hit == LoadDialogButtonId::Load)
				{
					return ActivateSelectedSave();
				}

				CloseLoadDialog();
			}
		}
	}

	return ScreenCommand::None;
}

ScreenCommand MainMenuScreen::HandleLoadDialogKey(const sf::Keyboard::Key key)
{
	if (key == sf::Keyboard::Key::Escape)
	{
		CloseLoadDialog();
		return ScreenCommand::None;
	}

	if (m_saves.empty())
	{
		if (key == sf::Keyboard::Key::Enter || key == sf::Keyboard::Key::Space)
		{
			CloseLoadDialog();
		}
		return ScreenCommand::None;
	}

	if (key == sf::Keyboard::Key::Up || key == sf::Keyboard::Key::W)
	{
		SelectSave((m_selectedSaveIndex + m_saves.size() - 1) % m_saves.size());
	}
	else if (key == sf::Keyboard::Key::Down || key == sf::Keyboard::Key::S)
	{
		SelectSave((m_selectedSaveIndex + 1) % m_saves.size());
	}
	else if (key == sf::Keyboard::Key::Left || key == sf::Keyboard::Key::A)
	{
		SetDialogSelectedButton(LoadDialogButtonId::Load);
	}
	else if (key == sf::Keyboard::Key::Right || key == sf::Keyboard::Key::D)
	{
		SetDialogSelectedButton(LoadDialogButtonId::Cancel);
	}
	else if (key == sf::Keyboard::Key::Enter || key == sf::Keyboard::Key::Space)
	{
		if (m_selectedDialogButton == LoadDialogButtonId::Load)
		{
			return ActivateSelectedSave();
		}
		CloseLoadDialog();
	}

	return ScreenCommand::None;
}

void MainMenuScreen::RenderLoadDialog(sf::RenderWindow& window) const
{
	m_overlay.Render(window);

	const sf::Vector2f dialogPos = ScreenLayout::CardPosition(m_screenSize, LOAD_DIALOG_SIZE);
	DrawCard(window, dialogPos, LOAD_DIALOG_SIZE);

	DrawCenteredText(
		window,
		m_font,
		LOAD_DIALOG_TITLE,
		UiStyle::CARD_TITLE_FONT_SIZE,
		{ m_screenSize.x / 2.f, dialogPos.y + LOAD_DIALOG_TITLE_OFFSET_Y },
		UiStyle::GOLD_TEXT_COLOR
	);
	DrawDivider(
		window,
		{ m_screenSize.x / 2.f, dialogPos.y + LOAD_DIALOG_DIVIDER_OFFSET_Y },
		LOAD_DIALOG_SIZE.x - DIVIDER_HORIZONTAL_MARGIN
	);

	if (m_saves.empty())
	{
		DrawCenteredText(
			window,
			m_font,
			LOAD_DIALOG_EMPTY,
			UiStyle::MESSAGE_FONT_SIZE,
			{ m_screenSize.x / 2.f, dialogPos.y + LOAD_EMPTY_OFFSET_Y },
			UiStyle::MUTED_TEXT_COLOR
		);
		m_cancelButton.Render(window);
	}
	else
	{
		const std::size_t visibleCount = std::min(MAX_VISIBLE_SAVES, m_saves.size() - m_scrollOffset);
		for (std::size_t i = 0; i < visibleCount; ++i)
		{
			const std::size_t saveIndex = m_scrollOffset + i;
			const bool isSelected = saveIndex == m_selectedSaveIndex;
			const sf::FloatRect bounds = GetSaveRowBounds(i);

			sf::RectangleShape row(bounds.size);
			row.setPosition(bounds.position);
			row.setFillColor(isSelected ? UiStyle::HUD_SLOT_ACTIVE_FILL_COLOR : UiStyle::PANEL_FILL_COLOR);
			row.setOutlineThickness(-LOAD_ROW_OUTLINE_THICKNESS);
			row.setOutlineColor(isSelected ? UiStyle::GOLD_TEXT_COLOR : UiStyle::PANEL_OUTLINE_COLOR);
			window.draw(row);

			DrawCenteredText(
				window,
				m_font,
				FormatSaveEntryLabel(m_saves[saveIndex]),
				UiStyle::HINT_FONT_SIZE,
				bounds.position + bounds.size / 2.f,
				isSelected ? UiStyle::SELECTED_TEXT_COLOR : UiStyle::TEXT_COLOR
			);
		}

		m_loadButton.Render(window);
		m_cancelButton.Render(window);
	}

	DrawCenteredText(
		window,
		m_font,
		LOAD_DIALOG_HINT,
		UiStyle::HINT_FONT_SIZE,
		{ m_screenSize.x / 2.f, dialogPos.y + LOAD_DIALOG_SIZE.y + FOOTER_HINT_OFFSET_Y },
		UiStyle::MUTED_TEXT_COLOR
	);
}
