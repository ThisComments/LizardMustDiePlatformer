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

#include "Domain/Common/Effect.h"
#include "Domain/World/WorldStats.h"
#include "Infrastructure/ResourceManager/ResourceManager.h"

class HUD
{
private:
	class HudIcon
	{
	private:
		std::optional<sf::Sprite> m_sprite;

	public:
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

	class AbilitySlotWidget
	{
	private:
		sf::RectangleShape m_box;
		sf::RectangleShape m_iconSlot;
		HudIcon m_icon;
		sf::Text m_titleText;
		sf::Text m_statusText;

		sf::FloatRect GetIconBounds() const;

	public:
		AbilitySlotWidget(
			const sf::Font& font,
			const std::string& titleLabel,
			const sf::Vector2f& position
		);

		void SetIconFromTexture(const sf::Texture* texture);
		void SetIconFromSpriteSheet(
			const SpriteSheetAsset& sheet,
			std::string_view clipName,
			int frameOffset = 0
		);
		void UpdateCooldown(float cooldown);
		void UpdateCount(int count);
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
	AbilitySlotWidget m_abilityWidget;
	AbilitySlotWidget m_dashWidget;
	AbilitySlotWidget m_healPotionWidget;
	sf::Vector2f m_viewSize;
	sf::Vector2f m_bossPanelPosition;
	sf::Vector2f m_bossPanelSize;
	bool m_bossBarVisible;
	sf::RectangleShape m_bossBarBackground;
	sf::RectangleShape m_bossBarFill;
	sf::RectangleShape m_bossBarHighlight;
	sf::Text m_bossNameText;
	sf::Text m_bossHealthText;

	void InitHealthBar();
	void InitBossBar();
	void UpdateBossBarLayout();
	void InitGoldBox(ResourceManager& resources);
	void InitObjectiveBox(const std::string& levelObjective);
	void InitAbilityIcon(ResourceManager& resources, EffectType abilityType);

public:
	HUD(
		ResourceManager& resources,
		const std::string& levelObjective,
		const sf::Vector2f& viewSize,
		EffectType abilityType = EffectType::DamageBoost
	);

	void SetViewSize(const sf::Vector2f& viewSize);
	void SetObjective(const std::string& levelObjective);
	sf::Vector2f GetObjectiveCenter() const;
	void Update(const WorldStats& stats);
	void Render(sf::RenderTarget& target) const;
};
