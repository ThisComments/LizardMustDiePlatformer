#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include <SFML/Graphics/Font.hpp>
#include <SFML/System/String.hpp>
#include <SFML/System/Vector2.hpp>

#include "Infrastructure/AudioManager/AudioManager.h"
#include "Infrastructure/ProjectPaths/ProjectPaths.h"
#include "Infrastructure/SaveSystem/SaveSystem.h"
#include "View/Screens/Screen.h"
#include "View/UI/Button/Button.h"
#include "View/UI/Menu/Menu.h"
#include "View/UI/ScreenOverlay/ScreenOverlay.h"

enum class GameOverReason : std::uint8_t
{
	Victory = 0,
	FinalVictory,
	Defeat
};

class GameOverScreen final : public Screen
{
private:
	enum class SaveDialogState : std::uint8_t
	{
		None = 0,
		InputName,
		ConfirmOverwrite,
		Saved,
		Error
	};

	enum class DialogButtonId : std::uint8_t
	{
		Confirm = 0,
		Cancel = 1
	};

	const sf::Font& m_font;
	sf::Vector2f m_screenSize;
	ScreenOverlay m_overlay;
	AudioManager& m_audio;
	const ProjectPaths& m_paths;
	SaveData m_saveData;
	Menu m_menu;
	GameOverReason m_reason;
	SaveDialogState m_saveDialogState;
	sf::String m_saveNameInput;
	std::string m_pendingSaveName;
	std::string m_dialogStatusText;
	Button m_dialogConfirmButton;
	Button m_dialogCancelButton;
	std::optional<DialogButtonId> m_dialogPressedButton;
	DialogButtonId m_dialogSelectedButton;

	void OpenSaveDialog();
	void CloseSaveDialog();
	void SubmitSaveName();
	void ExecuteWriteSave(const std::string& sanitizedName);
	void UpdateDialogLayout();
	void SetDialogSelectedButton(DialogButtonId buttonId);
	void ClearDialogPressed();
	std::optional<DialogButtonId> FindDialogButtonAt(const sf::Vector2f& point) const;
	void HandleSaveDialogEvent(
		const sf::Event& event,
		const sf::RenderWindow& window,
		const sf::View& uiView
	);
	void HandleDialogKeyPressed(sf::Keyboard::Key key);
	void HandleDialogTextEntered(char32_t unicode);
	void HandleDialogButtonActivated(DialogButtonId buttonId);
	void RenderSaveDialog(sf::RenderWindow& window) const;
	void ResetSaveDialogInputButtons();

public:
	GameOverScreen(
		const sf::Font& font,
		const sf::Vector2f& screenSize,
		GameOverReason reason,
		AudioManager& audio,
		const ProjectPaths& paths,
		const SaveData& saveData
	);

	ScreenCommand HandleEvent(
		const sf::Event& event,
		const sf::RenderWindow& window,
		const sf::View& uiView
	) override;
	ScreenCommand Update(float dt) override;
	void Render(sf::RenderWindow& window) const override;
	void OnResize(const ViewConfig& viewConfig) override;
	void OnEnter() override;
	bool IsOverlay() const override;
};
