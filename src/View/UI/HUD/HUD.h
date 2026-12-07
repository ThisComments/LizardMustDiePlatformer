#pragma once

#include <optional>
#include <string>
#include <string_view>

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>

#include "Infrastructure/ResourceManager/ResourceManager.h"
#include "Domain/World/WorldStats.h"

class HUD
{
private:
	struct HudIcon
	{
		std::optional<sf::Sprite> sprite;

		void SetFromTexture(const sf::Texture* texture, const sf::FloatRect& targetBounds);
		void SetFromSpriteSheet(
			const SpriteSheetAsset& sheet,
			std::string_view clipName,
			int frameOffset,
			const sf::FloatRect& targetBounds
		);
		void SetColor(sf::Color color);
		void Render(sf::RenderTarget& target) const;
	};

	struct AbilitySlotWidget
	{
		sf::RectangleShape box;
		sf::RectangleShape iconSlot;
		HudIcon icon;
		sf::Text titleText;
		sf::Text statusText;

		AbilitySlotWidget(
			const sf::Font& font,
			const sf::Texture* iconTexture,
			const std::string& titleLabel,
			sf::Vector2f position
		);

		void UpdateCooldown(float cooldown);
		void Render(sf::RenderTarget& target) const;
	};

	sf::Vector2f m_panelPosition;
	sf::RectangleShape m_healthBarBackground;
	sf::RectangleShape m_healthBarFill;
	sf::RectangleShape m_healthBarHighlight;
	sf::RectangleShape m_goldBox;
	sf::RectangleShape m_objectiveBox;
	HudIcon m_coinIcon;
	sf::Text m_healthText;
	sf::Text m_goldValueText;
	sf::Text m_objectiveText;
	AbilitySlotWidget m_healWidget;
	AbilitySlotWidget m_dashWidget;

public:
	HUD(ResourceManager& resources, const std::string& levelObjective);

	void SetObjective(const std::string& levelObjective);
	sf::Vector2f GetObjectiveCenter() const;
	void Update(const WorldStats& stats);
	void Render(sf::RenderTarget& target) const;
};
