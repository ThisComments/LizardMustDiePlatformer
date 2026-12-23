#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include "Infrastructure/ProjectPaths/ProjectPaths.h"
#include "Infrastructure/SaveSystem/SaveSystem.h"
#include "View/Screens/Screen.h"
#include "View/UI/Button/Button.h"
#include "View/UI/Menu/Menu.h"
#include "View/UI/ScreenOverlay/ScreenOverlay.h"

class MainMenuScreen final : public Screen
{
private:
	enum class LoadDialogButtonId : std::uint8_t
	{
		Load = 0,
		Cancel = 1
	};

	const sf::Font& m_font;
	const ProjectPaths& m_paths;
	sf::Vector2f m_screenSize;
	ScreenOverlay m_overlay;
	Menu m_menu;

	bool m_loadDialogOpen;
	std::vector<SaveEntry> m_saves;
	std::size_t m_selectedSaveIndex;
	std::size_t m_scrollOffset;
	std::optional<SaveData> m_selectedSaveData;
	Button m_loadButton;
	Button m_cancelButton;
	std::optional<LoadDialogButtonId> m_pressedDialogButton;
	LoadDialogButtonId m_selectedDialogButton;

	void OpenLoadDialog();
	void CloseLoadDialog();
	void UpdateLoadDialogLayout();
	void EnsureSelectionVisible();
	void SelectSave(std::size_t index);
	void SetDialogSelectedButton(LoadDialogButtonId buttonId);
	void ClearDialogPressed();
	sf::FloatRect GetSaveRowBounds(std::size_t visibleIndex) const;
	std::optional<std::size_t> FindSaveRowAt(const sf::Vector2f& point) const;
	std::optional<LoadDialogButtonId> FindDialogButtonAt(const sf::Vector2f& point) const;
	ScreenCommand ActivateSelectedSave();
	ScreenCommand HandleLoadDialogEvent(
		const sf::Event& event,
		const sf::RenderWindow& window,
		const sf::View& uiView
	);
	ScreenCommand HandleLoadDialogKey(sf::Keyboard::Key key);
	void RenderLoadDialog(sf::RenderWindow& window) const;

public:
	MainMenuScreen(
		const sf::Font& font,
		const sf::Vector2f& screenSize,
		const ProjectPaths& paths
	);

	std::optional<SaveData> GetSelectedSave() const;

	ScreenCommand HandleEvent(
		const sf::Event& event,
		const sf::RenderWindow& window,
		const sf::View& uiView
	) override;
	ScreenCommand Update(float dt) override;
	void Render(sf::RenderWindow& window) const override;
	void OnResize(const ViewConfig& viewConfig) override;
	void OnEnter() override;
};
