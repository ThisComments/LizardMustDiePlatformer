#include "View/Screens/GameOverScreen/GameOverScreen.h"

#include <cstddef>
#include <optional>
#include <vector>

#include <SFML/Window/Mouse.hpp>

#include "View/UI/ScreenLayout.h"
#include "View/UI/TextUtils/TextUtils.h"
#include "View/UI/UiStyle.h"

namespace
{
	constexpr std::size_t ITEM_PRIMARY = 0;
	constexpr std::size_t ITEM_VICTORY_SAVE = 1;
	constexpr std::size_t ITEM_VICTORY_MENU = 2;
	constexpr std::size_t ITEM_DEFAULT_MENU = 1;

	constexpr const char* VICTORY_TITLE = "ЯЩЕРЫ РАЗБИТЫ!";
	constexpr const char* VICTORY_MESSAGE = "Земли Гипербореи очищены\nот окаянной скверны!";
	constexpr const char* FINAL_VICTORY_TITLE = "ВЕЛИКАЯ ПОБЕДА!";
	constexpr const char* FINAL_VICTORY_MESSAGE = "Все ящеры снова разбиты!\nРусь может спать спокойно!";
	constexpr const char* DEFEAT_TITLE = "БОГАТЫРЬ ПАЛ";
	constexpr const char* DEFEAT_MESSAGE = "Ящеры одолели дружину\nв этом бою...";

	constexpr const char* VICTORY_HINT = "Enter — дальше    R — заново    Esc — в избу";
	constexpr const char* FINAL_VICTORY_HINT = "Enter — новый поход    R — заново    Esc — в избу";
	constexpr const char* DEFEAT_HINT = "R — новый поход    Esc — вернуться в избу";

	constexpr const char* SAVE_DIALOG_TITLE = "СОХРАНЕНИЕ ИГРЫ";
	constexpr const char* SAVE_DIALOG_PROMPT = "Введите имя сохранения:";
	constexpr const char* SAVE_OVERWRITE_PROMPT = "Файл уже существует.\nПерезаписать?";
	constexpr const char* SAVE_EMPTY_ERROR = "Введите непустое имя!";
	constexpr const char* SAVE_WRITE_ERROR = "Не удалось записать файл сохранения.";
	constexpr const char* SAVE_DONE_PREFIX = "Сохранено: save/";

	constexpr const char* LABEL_CONFIRM_SAVE = "СОХРАНИТЬ";
	constexpr const char* LABEL_CANCEL = "ОТМЕНА";
	constexpr const char* LABEL_YES = "ДА";
	constexpr const char* LABEL_NO = "НЕТ";
	constexpr const char* LABEL_OK = "ОК";

	constexpr float VICTORY_CARD_HEIGHT = 606.f;
	constexpr float FINAL_VICTORY_CARD_HEIGHT = 606.f;
	constexpr float MENU_OFFSET_Y = 275.f;
	constexpr float FINAL_VICTORY_MENU_OFFSET_Y = 364.f;
	constexpr float CARD_TITLE_OFFSET_Y = 62.f;
	constexpr float DIVIDER_OFFSET_Y = 108.f;
	constexpr float DIVIDER_HORIZONTAL_MARGIN = 80.f;
	constexpr float BANNER_HORIZONTAL_MARGIN = 90.f;
	constexpr float BANNER_HEIGHT = 105.f;
	constexpr float BANNER_OFFSET_X = 45.f;
	constexpr float BANNER_OFFSET_Y = 135.f;
	constexpr float FINAL_STATS_OFFSET_Y = 256.f;
	constexpr float FINAL_STATS_HEIGHT = 86.f;
	constexpr float FINAL_STATS_SCORE_OFFSET_Y = 28.f;
	constexpr float FINAL_STATS_TIME_OFFSET_Y = 60.f;
	constexpr float HINT_OFFSET_Y = 45.f;

	constexpr const char* FINAL_SCORE_PREFIX = "Счёт забега: ";
	constexpr const char* FINAL_TIME_PREFIX = "Время забега: ";

	constexpr sf::Vector2f SAVE_DIALOG_SIZE = { 620.f, 340.f };
	constexpr float SAVE_DIALOG_TITLE_OFFSET_Y = 50.f;
	constexpr float SAVE_DIALOG_DIVIDER_OFFSET_Y = 90.f;
	constexpr float SAVE_DIALOG_PROMPT_OFFSET_Y = 128.f;
	constexpr float SAVE_DIALOG_INPUT_OFFSET_Y = 158.f;
	constexpr sf::Vector2f SAVE_DIALOG_INPUT_SIZE = { 500.f, 50.f };
	constexpr float SAVE_DIALOG_STATUS_OFFSET_Y = 224.f;
	constexpr float SAVE_DIALOG_MESSAGE_OFFSET_Y = 170.f;
	constexpr float SAVE_DIALOG_BUTTON_OFFSET_Y = 250.f;
	constexpr sf::Vector2f SAVE_DIALOG_BUTTON_SIZE = { 236.f, 58.f };
	constexpr float SAVE_DIALOG_BUTTON_GAP = 28.f;
	constexpr char32_t UNICODE_BACKSPACE = 8;
	constexpr char32_t UNICODE_LINE_FEED = 10;
	constexpr char32_t UNICODE_CARRIAGE_RETURN = 13;
	constexpr char32_t UNICODE_ESCAPE = 27;
	constexpr char32_t UNICODE_PRINTABLE_MIN = 32;
	constexpr char32_t UNICODE_DELETE = 127;

	sf::Vector2f GetCardSize(const GameOverReason reason)
	{
		if (reason == GameOverReason::Victory)
		{
			return { ScreenLayout::GAME_OVER_CARD_SIZE.x, VICTORY_CARD_HEIGHT };
		}

		if (reason == GameOverReason::FinalVictory)
		{
			return { ScreenLayout::GAME_OVER_CARD_SIZE.x, FINAL_VICTORY_CARD_HEIGHT };
		}

		return ScreenLayout::GAME_OVER_CARD_SIZE;
	}

	float CalculateGameOverMenuY(const sf::Vector2f& screenSize, const GameOverReason reason)
	{
		const sf::Vector2f cardPos = ScreenLayout::CardPosition(screenSize, GetCardSize(reason));
		const float offsetY =
			reason == GameOverReason::FinalVictory ? FINAL_VICTORY_MENU_OFFSET_Y : MENU_OFFSET_Y;
		return cardPos.y + offsetY;
	}

	std::vector<MenuItemSpec> BuildMenuItems(const GameOverReason reason)
	{
		switch (reason)
		{
			case GameOverReason::Victory:
				return {
					{ "ДАЛЬШЕ", ButtonTheme::Gold },
					{ "СОХРАНИТЬ", ButtonTheme::Alt },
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

	bool IsInvalidFilenameUnicode(const char32_t unicode)
	{
		if (unicode < UNICODE_PRINTABLE_MIN || unicode == UNICODE_DELETE)
		{
			return true;
		}

		switch (unicode)
		{
			case U'<':
			case U'>':
			case U':':
			case U'"':
			case U'/':
			case U'\\':
			case U'|':
			case U'?':
			case U'*':
				return true;

			default:
				return false;
		}
	}

	std::string SfStringToUtf8(const sf::String& value)
	{
		const auto utf8 = value.toUtf8();
		return std::string(utf8.begin(), utf8.end());
	}
}

GameOverScreen::GameOverScreen(
	const sf::Font& font,
	const sf::Vector2f& screenSize,
	const GameOverReason reason,
	AudioManager& audio,
	const ProjectPaths& paths,
	const SaveData& saveData
)
	:	m_font(font),
		m_screenSize(screenSize),
		m_overlay(screenSize),
		m_audio(audio),
		m_paths(paths),
		m_saveData(saveData),
		m_menu(font, BuildMenuItems(reason), screenSize, CalculateGameOverMenuY(screenSize, reason)),
		m_reason(reason),
		m_saveDialogState(SaveDialogState::None),
		m_dialogConfirmButton(font, LABEL_CONFIRM_SAVE, { 0.f, 0.f }, SAVE_DIALOG_BUTTON_SIZE, ButtonTheme::Success),
		m_dialogCancelButton(font, LABEL_CANCEL, { 0.f, 0.f }, SAVE_DIALOG_BUTTON_SIZE, ButtonTheme::Danger),
		m_dialogSelectedButton(DialogButtonId::Confirm)
{
	UpdateDialogLayout();
}

ScreenCommand GameOverScreen::HandleEvent(
	const sf::Event& event,
	const sf::RenderWindow& window,
	const sf::View& uiView
)
{
	if (m_saveDialogState != SaveDialogState::None)
	{
		HandleSaveDialogEvent(event, window, uiView);
		return ScreenCommand::None;
	}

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

	if (m_reason == GameOverReason::Victory)
	{
		if (*activated == ITEM_VICTORY_SAVE)
		{
			OpenSaveDialog();
			return ScreenCommand::None;
		}

		if (*activated == ITEM_VICTORY_MENU)
		{
			return ScreenCommand::ReturnToMenu;
		}
	}
	else if (*activated == ITEM_DEFAULT_MENU)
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
	const sf::Vector2f cardSize = GetCardSize(m_reason);

	m_overlay.Render(window);

	const sf::Vector2f cardPos = ScreenLayout::CardPosition(m_screenSize, cardSize);
	DrawCard(window, cardPos, cardSize);

	DrawCenteredText(
		window,
		m_font,
		GetTitle(m_reason),
		UiStyle::CARD_TITLE_FONT_SIZE,
		{ m_screenSize.x / 2.f, cardPos.y + CARD_TITLE_OFFSET_Y },
		isVictory ? UiStyle::VICTORY_COLOR : UiStyle::DEFEAT_COLOR
	);
	DrawDivider(
		window,
		{ m_screenSize.x / 2.f, cardPos.y + DIVIDER_OFFSET_Y },
		cardSize.x - DIVIDER_HORIZONTAL_MARGIN
	);

	const sf::Vector2f bannerSize = {
		cardSize.x - BANNER_HORIZONTAL_MARGIN,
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
		bannerPos + bannerSize / 2.f,
		isVictory ? UiStyle::TEXT_COLOR : UiStyle::DEFEAT_MESSAGE_COLOR
	);

	if (m_reason == GameOverReason::FinalVictory)
	{
		const sf::Vector2f statsSize = { bannerSize.x, FINAL_STATS_HEIGHT };
		const sf::Vector2f statsPos = { bannerPos.x, cardPos.y + FINAL_STATS_OFFSET_Y };
		DrawInsetPanel(
			window,
			statsPos,
			statsSize,
			UiStyle::PANEL_ALT_FILL_COLOR,
			UiStyle::GOLD_TEXT_COLOR
		);
		DrawCenteredText(
			window,
			m_font,
			FINAL_SCORE_PREFIX + std::to_string(m_saveData.score),
			UiStyle::MESSAGE_FONT_SIZE,
			{ m_screenSize.x / 2.f, statsPos.y + FINAL_STATS_SCORE_OFFSET_Y },
			UiStyle::GOLD_TEXT_COLOR
		);
		DrawCenteredText(
			window,
			m_font,
			FINAL_TIME_PREFIX + FormatRunTime(m_saveData.elapsedTime),
			UiStyle::MESSAGE_FONT_SIZE,
			{ m_screenSize.x / 2.f, statsPos.y + FINAL_STATS_TIME_OFFSET_Y },
			UiStyle::TEXT_COLOR
		);
	}

	m_menu.Render(window);

	DrawCenteredText(
		window,
		m_font,
		GetHint(m_reason),
		UiStyle::HINT_FONT_SIZE,
		{ m_screenSize.x / 2.f, cardPos.y + cardSize.y + HINT_OFFSET_Y },
		UiStyle::MUTED_TEXT_COLOR
	);

	if (m_saveDialogState != SaveDialogState::None)
	{
		RenderSaveDialog(window);
	}
}

void GameOverScreen::OnResize(const ViewConfig& viewConfig)
{
	m_screenSize = viewConfig.logicalSize;
	m_overlay.SetSize(m_screenSize);
	m_menu.UpdateLayout(m_screenSize, CalculateGameOverMenuY(m_screenSize, m_reason));
	UpdateDialogLayout();
}

void GameOverScreen::OnEnter()
{
	m_menu.Reset();
	CloseSaveDialog();
	m_audio.StopMusic();
}

bool GameOverScreen::IsOverlay() const
{
	return true;
}

void GameOverScreen::OpenSaveDialog()
{
	m_saveDialogState = SaveDialogState::InputName;
	m_saveNameInput.clear();
	m_pendingSaveName.clear();
	m_dialogStatusText.clear();
	m_dialogConfirmButton = Button(
		m_font,
		LABEL_CONFIRM_SAVE,
		{ 0.f, 0.f },
		SAVE_DIALOG_BUTTON_SIZE,
		ButtonTheme::Success
	);
	m_dialogCancelButton = Button(
		m_font,
		LABEL_CANCEL,
		{ 0.f, 0.f },
		SAVE_DIALOG_BUTTON_SIZE,
		ButtonTheme::Danger
	);
	ClearDialogPressed();
	SetDialogSelectedButton(DialogButtonId::Confirm);
	UpdateDialogLayout();
}

void GameOverScreen::CloseSaveDialog()
{
	m_saveDialogState = SaveDialogState::None;
	m_pendingSaveName.clear();
	m_dialogStatusText.clear();
	ClearDialogPressed();
}

void GameOverScreen::SubmitSaveName()
{
	const std::string sanitized = SaveSystem::SanitizeSaveName(SfStringToUtf8(m_saveNameInput));
	if (sanitized.empty())
	{
		m_dialogStatusText = SAVE_EMPTY_ERROR;
		return;
	}

	m_pendingSaveName = sanitized;
	if (SaveSystem::SaveExists(m_paths, sanitized))
	{
		m_saveDialogState = SaveDialogState::ConfirmOverwrite;
		m_dialogStatusText.clear();
		m_dialogConfirmButton = Button(
			m_font,
			LABEL_YES,
			{ 0.f, 0.f },
			SAVE_DIALOG_BUTTON_SIZE,
			ButtonTheme::Gold
		);
		m_dialogCancelButton = Button(
			m_font,
			LABEL_NO,
			{ 0.f, 0.f },
			SAVE_DIALOG_BUTTON_SIZE,
			ButtonTheme::Danger
		);
		ClearDialogPressed();
		SetDialogSelectedButton(DialogButtonId::Cancel);
		UpdateDialogLayout();
		return;
	}

	ExecuteWriteSave(sanitized);
}

void GameOverScreen::ExecuteWriteSave(const std::string& sanitizedName)
{
	const SaveResult result = SaveSystem::WriteSave(m_paths, sanitizedName, m_saveData);
	if (result == SaveResult::Saved)
	{
		m_saveDialogState = SaveDialogState::Saved;
		m_dialogStatusText = std::string(SAVE_DONE_PREFIX) + sanitizedName + SaveSystem::SAVE_EXTENSION;
	}
	else if (result == SaveResult::InvalidName)
	{
		m_saveDialogState = SaveDialogState::InputName;
		m_dialogStatusText = SAVE_EMPTY_ERROR;
		UpdateDialogLayout();
		return;
	}
	else
	{
		m_saveDialogState = SaveDialogState::Error;
		m_dialogStatusText = SAVE_WRITE_ERROR;
	}

	m_dialogConfirmButton = Button(
		m_font,
		LABEL_OK,
		{ 0.f, 0.f },
		SAVE_DIALOG_BUTTON_SIZE,
		result == SaveResult::Saved ? ButtonTheme::Success : ButtonTheme::Primary
	);
	ClearDialogPressed();
	SetDialogSelectedButton(DialogButtonId::Confirm);
	UpdateDialogLayout();
}

void GameOverScreen::UpdateDialogLayout()
{
	const sf::Vector2f dialogPos = ScreenLayout::CardPosition(m_screenSize, SAVE_DIALOG_SIZE);
	const float buttonY = dialogPos.y + SAVE_DIALOG_BUTTON_OFFSET_Y;
	const bool isSingleButton =
		m_saveDialogState == SaveDialogState::Saved ||
		m_saveDialogState == SaveDialogState::Error;

	if (isSingleButton)
	{
		m_dialogConfirmButton.SetPosition({
			dialogPos.x + (SAVE_DIALOG_SIZE.x - SAVE_DIALOG_BUTTON_SIZE.x) / 2.f,
			buttonY
		});
		return;
	}

	const float totalWidth = SAVE_DIALOG_BUTTON_SIZE.x * 2.f + SAVE_DIALOG_BUTTON_GAP;
	const float startX = dialogPos.x + (SAVE_DIALOG_SIZE.x - totalWidth) / 2.f;
	m_dialogConfirmButton.SetPosition({ startX, buttonY });
	m_dialogCancelButton.SetPosition({ startX + SAVE_DIALOG_BUTTON_SIZE.x + SAVE_DIALOG_BUTTON_GAP, buttonY });
}

void GameOverScreen::SetDialogSelectedButton(const DialogButtonId buttonId)
{
	m_dialogSelectedButton = buttonId;
	m_dialogConfirmButton.SetSelected(buttonId == DialogButtonId::Confirm);
	m_dialogCancelButton.SetSelected(buttonId == DialogButtonId::Cancel);
}

void GameOverScreen::ClearDialogPressed()
{
	m_dialogPressedButton.reset();
	m_dialogConfirmButton.SetPressed(false);
	m_dialogCancelButton.SetPressed(false);
}

std::optional<GameOverScreen::DialogButtonId> GameOverScreen::FindDialogButtonAt(
	const sf::Vector2f& point
) const
{
	if (m_dialogConfirmButton.Contains(point))
	{
		return DialogButtonId::Confirm;
	}

	const bool hasCancel =
		m_saveDialogState == SaveDialogState::InputName ||
		m_saveDialogState == SaveDialogState::ConfirmOverwrite;
	if (hasCancel && m_dialogCancelButton.Contains(point))
	{
		return DialogButtonId::Cancel;
	}

	return std::nullopt;
}

void GameOverScreen::HandleSaveDialogEvent(
	const sf::Event& event,
	const sf::RenderWindow& window,
	const sf::View& uiView
)
{
	if (const auto* textEntered = event.getIf<sf::Event::TextEntered>())
	{
		HandleDialogTextEntered(textEntered->unicode);
		return;
	}

	if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>())
	{
		HandleDialogKeyPressed(keyPressed->code);
		return;
	}

	if (const auto* mouseMoved = event.getIf<sf::Event::MouseMoved>())
	{
		const std::optional<DialogButtonId> hit =
			FindDialogButtonAt(window.mapPixelToCoords(mouseMoved->position, uiView));
		if (hit)
		{
			SetDialogSelectedButton(*hit);
		}
		return;
	}

	if (const auto* mousePressed = event.getIf<sf::Event::MouseButtonPressed>())
	{
		if (mousePressed->button != sf::Mouse::Button::Left)
		{
			return;
		}

		ClearDialogPressed();
		const std::optional<DialogButtonId> hit =
			FindDialogButtonAt(window.mapPixelToCoords(mousePressed->position, uiView));
		if (hit)
		{
			SetDialogSelectedButton(*hit);
			m_dialogPressedButton = hit;
			if (*hit == DialogButtonId::Confirm)
			{
				m_dialogConfirmButton.SetPressed(true);
			}
			else
			{
				m_dialogCancelButton.SetPressed(true);
			}
		}
		return;
	}

	if (const auto* mouseReleased = event.getIf<sf::Event::MouseButtonReleased>())
	{
		if (mouseReleased->button != sf::Mouse::Button::Left)
		{
			return;
		}

		const std::optional<DialogButtonId> pressed = m_dialogPressedButton;
		ClearDialogPressed();

		const std::optional<DialogButtonId> hit =
			FindDialogButtonAt(window.mapPixelToCoords(mouseReleased->position, uiView));
		if (hit && pressed && *hit == *pressed)
		{
			HandleDialogButtonActivated(*hit);
		}
	}
}

void GameOverScreen::HandleDialogTextEntered(const char32_t unicode)
{
	if (m_saveDialogState != SaveDialogState::InputName)
	{
		return;
	}

	if (unicode == UNICODE_BACKSPACE ||
		unicode == UNICODE_LINE_FEED ||
		unicode == UNICODE_CARRIAGE_RETURN ||
		unicode == UNICODE_ESCAPE)
	{
		return;
	}

	if (IsInvalidFilenameUnicode(unicode))
	{
		return;
	}

	if (m_saveNameInput.getSize() < SaveSystem::MAX_SAVE_NAME_LENGTH)
	{
		m_saveNameInput += unicode;
		m_dialogStatusText.clear();
	}
}

void GameOverScreen::HandleDialogKeyPressed(const sf::Keyboard::Key key)
{
	switch (m_saveDialogState)
	{
		case SaveDialogState::None:
			break;

		case SaveDialogState::InputName:
			if (key == sf::Keyboard::Key::Backspace)
			{
				if (m_saveNameInput.getSize() > 0)
				{
					m_saveNameInput.erase(m_saveNameInput.getSize() - 1, 1);
					m_dialogStatusText.clear();
				}
			}
			else if (key == sf::Keyboard::Key::Enter)
			{
				SubmitSaveName();
			}
			else if (key == sf::Keyboard::Key::Escape)
			{
				CloseSaveDialog();
			}
			break;

		case SaveDialogState::ConfirmOverwrite:
			if (key == sf::Keyboard::Key::Left || key == sf::Keyboard::Key::A)
			{
				SetDialogSelectedButton(DialogButtonId::Confirm);
			}
			else if (key == sf::Keyboard::Key::Right || key == sf::Keyboard::Key::D)
			{
				SetDialogSelectedButton(DialogButtonId::Cancel);
			}
			else if (key == sf::Keyboard::Key::Enter)
			{
				HandleDialogButtonActivated(m_dialogSelectedButton);
			}
			else if (key == sf::Keyboard::Key::Escape)
			{
				HandleDialogButtonActivated(DialogButtonId::Cancel);
			}
			break;

		case SaveDialogState::Saved:
		case SaveDialogState::Error:
			if (key == sf::Keyboard::Key::Enter || key == sf::Keyboard::Key::Escape)
			{
				CloseSaveDialog();
			}
			break;
	}
}

void GameOverScreen::HandleDialogButtonActivated(const DialogButtonId buttonId)
{
	switch (m_saveDialogState)
	{
		case SaveDialogState::None:
			break;

		case SaveDialogState::InputName:
			if (buttonId == DialogButtonId::Confirm)
			{
				SubmitSaveName();
			}
			else
			{
				CloseSaveDialog();
			}
			break;

		case SaveDialogState::ConfirmOverwrite:
			if (buttonId == DialogButtonId::Confirm)
			{
				ExecuteWriteSave(m_pendingSaveName);
			}
			else
			{
				m_saveDialogState = SaveDialogState::InputName;
				m_dialogConfirmButton = Button(
					m_font,
					LABEL_CONFIRM_SAVE,
					{ 0.f, 0.f },
					SAVE_DIALOG_BUTTON_SIZE,
					ButtonTheme::Success
				);
				m_dialogCancelButton = Button(
					m_font,
					LABEL_CANCEL,
					{ 0.f, 0.f },
					SAVE_DIALOG_BUTTON_SIZE,
					ButtonTheme::Danger
				);
				ClearDialogPressed();
				SetDialogSelectedButton(DialogButtonId::Confirm);
				UpdateDialogLayout();
			}
			break;

		case SaveDialogState::Saved:
		case SaveDialogState::Error:
			CloseSaveDialog();
			break;
	}
}

void GameOverScreen::RenderSaveDialog(sf::RenderWindow& window) const
{
	m_overlay.Render(window);

	const sf::Vector2f dialogPos = ScreenLayout::CardPosition(m_screenSize, SAVE_DIALOG_SIZE);
	DrawCard(window, dialogPos, SAVE_DIALOG_SIZE);

	DrawCenteredText(
		window,
		m_font,
		SAVE_DIALOG_TITLE,
		UiStyle::CARD_TITLE_FONT_SIZE,
		{ m_screenSize.x / 2.f, dialogPos.y + SAVE_DIALOG_TITLE_OFFSET_Y },
		UiStyle::GOLD_TEXT_COLOR
	);
	DrawDivider(
		window,
		{ m_screenSize.x / 2.f, dialogPos.y + SAVE_DIALOG_DIVIDER_OFFSET_Y },
		SAVE_DIALOG_SIZE.x - DIVIDER_HORIZONTAL_MARGIN
	);

	switch (m_saveDialogState)
	{
		case SaveDialogState::None:
			break;

		case SaveDialogState::InputName:
		{
			DrawCenteredText(
				window,
				m_font,
				SAVE_DIALOG_PROMPT,
				UiStyle::HINT_FONT_SIZE,
				{ m_screenSize.x / 2.f, dialogPos.y + SAVE_DIALOG_PROMPT_OFFSET_Y },
				UiStyle::TEXT_COLOR
			);

			const sf::Vector2f inputPos = {
				dialogPos.x + (SAVE_DIALOG_SIZE.x - SAVE_DIALOG_INPUT_SIZE.x) / 2.f,
				dialogPos.y + SAVE_DIALOG_INPUT_OFFSET_Y
			};
			DrawInsetPanel(
				window,
				inputPos,
				SAVE_DIALOG_INPUT_SIZE,
				UiStyle::PANEL_FILL_COLOR,
				UiStyle::GOLD_TEXT_COLOR
			);

			const std::string displayValue = SfStringToUtf8(m_saveNameInput) + "_";
			DrawCenteredText(
				window,
				m_font,
				displayValue,
				UiStyle::MESSAGE_FONT_SIZE,
				inputPos + SAVE_DIALOG_INPUT_SIZE / 2.f,
				UiStyle::TEXT_COLOR
			);

			if (!m_dialogStatusText.empty())
			{
				DrawCenteredText(
					window,
					m_font,
					m_dialogStatusText,
					UiStyle::HUD_SMALL_FONT_SIZE,
					{ m_screenSize.x / 2.f, dialogPos.y + SAVE_DIALOG_STATUS_OFFSET_Y },
					UiStyle::DEFEAT_MESSAGE_COLOR
				);
			}

			m_dialogConfirmButton.Render(window);
			m_dialogCancelButton.Render(window);
			break;
		}

		case SaveDialogState::ConfirmOverwrite:
			DrawCenteredText(
				window,
				m_font,
				SAVE_OVERWRITE_PROMPT,
				UiStyle::MESSAGE_FONT_SIZE,
				{ m_screenSize.x / 2.f, dialogPos.y + SAVE_DIALOG_INPUT_OFFSET_Y },
				UiStyle::TEXT_COLOR
			);
			DrawCenteredText(
				window,
				m_font,
				m_pendingSaveName + SaveSystem::SAVE_EXTENSION,
				UiStyle::HINT_FONT_SIZE,
				{ m_screenSize.x / 2.f, dialogPos.y + SAVE_DIALOG_STATUS_OFFSET_Y },
				UiStyle::GOLD_TEXT_COLOR
			);
			m_dialogConfirmButton.Render(window);
			m_dialogCancelButton.Render(window);
			break;

		case SaveDialogState::Saved:
		case SaveDialogState::Error:
			DrawCenteredText(
				window,
				m_font,
				m_dialogStatusText,
				UiStyle::MESSAGE_FONT_SIZE,
				{ m_screenSize.x / 2.f, dialogPos.y + SAVE_DIALOG_MESSAGE_OFFSET_Y },
				m_saveDialogState == SaveDialogState::Saved
					? UiStyle::VICTORY_COLOR
					: UiStyle::DEFEAT_MESSAGE_COLOR
			);
			m_dialogConfirmButton.Render(window);
			break;
	}
}
