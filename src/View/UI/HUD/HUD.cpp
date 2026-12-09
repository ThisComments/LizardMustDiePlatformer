#include "View/UI/HUD/HUD.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

#include "Infrastructure/ResourceManager/AssetPaths.h"
#include "View/UI/ScreenLayout.h"
#include "View/UI/TextUtils/TextUtils.h"
#include "View/UI/UiStyle.h"

namespace
{
	constexpr float PANEL_INNER_PADDING = 16.f;
	constexpr float ELEMENT_GAP = 12.f;
	constexpr float ROW_ONE_OFFSET_Y = 16.f;
	constexpr float ROW_TWO_OFFSET_Y = 60.f;
	constexpr float ROW_THREE_OFFSET_Y = 122.f;
	constexpr float HEALTH_HIGHLIGHT_HEIGHT = 6.f;
	constexpr float SLOT_INSET = 6.f;
	constexpr float SLOT_TEXT_GAP = 10.f;
	constexpr float TITLE_OFFSET_Y = 16.f;
	constexpr float STATUS_OFFSET_Y = 36.f;
	constexpr float WIDGET_OUTLINE_THICKNESS = 2.f;
	constexpr float GOLD_ICON_OFFSET_X = 9.f;
	constexpr float GOLD_VALUE_OFFSET_X = 42.f;
	constexpr sf::Vector2f WIDGET_TEXT_SHADOW_OFFSET = { 1.f, 1.f };
	constexpr sf::Vector2f HUD_TEXT_SHADOW_OFFSET = { 2.f, 2.f };
	constexpr const char* IDLE_CLIP = "idle";
	constexpr const char* HEAL_ABILITY_TITLE = "ВОДИЦА";
	constexpr const char* SPEED_ABILITY_TITLE = "ЗЕЛЬЕ";
	constexpr const char* DEFAULT_ABILITY_TITLE = "НАВЫК";
	constexpr const char* DASH_ABILITY_TITLE = "РЫВОК";

	void FitSpriteToBounds(
		sf::Sprite& sprite,
		const sf::IntRect& textureRect,
		const sf::FloatRect& targetBounds
	)
	{
		const float rectWidth = static_cast<float>(textureRect.size.x);
		const float rectHeight = static_cast<float>(textureRect.size.y);
		if (rectWidth <= 0.f || rectHeight <= 0.f)
		{
			return;
		}

		const float scale = std::min(
			targetBounds.size.x / rectWidth,
			targetBounds.size.y / rectHeight
		);

		sprite.setTextureRect(textureRect);
		sprite.setOrigin({ rectWidth / 2.f, rectHeight / 2.f });
		sprite.setScale({ scale, scale });
		sprite.setPosition(targetBounds.position + targetBounds.size / 2.f);
	}

	const char* ResolveAbilityTitle(const PlayerEffectType abilityType)
	{
		switch (abilityType)
		{
			case PlayerEffectType::Heal:
				return HEAL_ABILITY_TITLE;

			case PlayerEffectType::SpeedBoost:
				return SPEED_ABILITY_TITLE;

			case PlayerEffectType::None:
				return DEFAULT_ABILITY_TITLE;
		}

		return DEFAULT_ABILITY_TITLE;
	}
}

void HUD::HudIcon::SetFromTexture(
	const sf::Texture* texture,
	const sf::FloatRect& targetBounds
)
{
	if (texture == nullptr)
	{
		m_sprite.reset();
		return;
	}

	const sf::Vector2i textureSize(texture->getSize());
	const sf::IntRect fullRect({ 0, 0 }, textureSize);
	m_sprite.emplace(*texture);
	FitSpriteToBounds(*m_sprite, fullRect, targetBounds);
}

void HUD::HudIcon::SetFromSpriteSheet(
	const SpriteSheetAsset& sheet,
	const std::string_view clipName,
	const int frameOffset,
	const sf::FloatRect& targetBounds
)
{
	const sf::IntRect frameRect = sheet.GetClipFrameRect(clipName, frameOffset);
	m_sprite.emplace(sheet.GetTexture());
	FitSpriteToBounds(*m_sprite, frameRect, targetBounds);
}

void HUD::HudIcon::SetColor(const sf::Color color)
{
	if (m_sprite)
	{
		m_sprite->setColor(color);
	}
}

void HUD::HudIcon::Render(sf::RenderTarget& target) const
{
	if (m_sprite)
	{
		target.draw(*m_sprite);
	}
}

HUD::AbilitySlotWidget::AbilitySlotWidget(
	const sf::Font& font,
	const std::string& titleLabel,
	const sf::Vector2f& position
)
	:	m_box(UiStyle::HUD_ABILITY_BOX_SIZE),
		m_iconSlot(UiStyle::HUD_SLOT_SIZE),
		m_titleText(font, ToSfString(titleLabel), UiStyle::SLOT_KEY_FONT_SIZE),
		m_statusText(font, "", UiStyle::HUD_SMALL_FONT_SIZE)
{
	m_box.setPosition(position);
	m_box.setFillColor(UiStyle::PANEL_FILL_COLOR);
	m_box.setOutlineThickness(-WIDGET_OUTLINE_THICKNESS);
	m_box.setOutlineColor(UiStyle::PANEL_OUTLINE_COLOR);

	const sf::Vector2f slotPos = { position.x + SLOT_INSET, position.y + SLOT_INSET };
	m_iconSlot.setPosition(slotPos);
	m_iconSlot.setOutlineThickness(-WIDGET_OUTLINE_THICKNESS);

	m_titleText.setFillColor(UiStyle::MUTED_TEXT_COLOR);
	AlignTextLeftCenter(
		m_titleText,
		{
			position.x + SLOT_INSET + UiStyle::HUD_SLOT_SIZE.x + SLOT_TEXT_GAP,
			position.y + TITLE_OFFSET_Y
		}
	);
}

sf::FloatRect HUD::AbilitySlotWidget::GetIconBounds() const
{
	const sf::Vector2f slotPos = m_iconSlot.getPosition();
	const float padding = UiStyle::HUD_SLOT_ICON_PADDING;
	return sf::FloatRect(
		{ slotPos.x + padding, slotPos.y + padding },
		{
			UiStyle::HUD_SLOT_SIZE.x - padding * 2.f,
			UiStyle::HUD_SLOT_SIZE.y - padding * 2.f
		}
	);
}

void HUD::AbilitySlotWidget::SetIconFromTexture(const sf::Texture* texture)
{
	m_icon.SetFromTexture(texture, GetIconBounds());
}

void HUD::AbilitySlotWidget::SetIconFromSpriteSheet(
	const SpriteSheetAsset& sheet,
	const std::string_view clipName,
	const int frameOffset
)
{
	m_icon.SetFromSpriteSheet(sheet, clipName, frameOffset, GetIconBounds());
}

void HUD::AbilitySlotWidget::UpdateCooldown(const float cooldown)
{
	const sf::Vector2f boxPos = m_box.getPosition();
	const sf::Vector2f statusPos = {
		boxPos.x + SLOT_INSET + UiStyle::HUD_SLOT_SIZE.x + SLOT_TEXT_GAP,
		boxPos.y + STATUS_OFFSET_Y
	};

	if (cooldown <= 0.f)
	{
		m_iconSlot.setFillColor(UiStyle::HUD_SLOT_ACTIVE_FILL_COLOR);
		m_iconSlot.setOutlineColor(UiStyle::HUD_SLOT_ACTIVE_OUTLINE_COLOR);
		m_icon.SetColor(UiStyle::HUD_ICON_READY_COLOR);
		m_statusText.setString(ToSfString("ГОТОВО"));
		m_statusText.setFillColor(UiStyle::ABILITY_READY_COLOR);
	}
	else
	{
		std::ostringstream stream;
		stream << std::fixed << std::setprecision(1) << cooldown << " с";
		m_iconSlot.setFillColor(UiStyle::HUD_SLOT_FILL_COLOR);
		m_iconSlot.setOutlineColor(UiStyle::HUD_SLOT_OUTLINE_COLOR);
		m_icon.SetColor(UiStyle::HUD_ICON_COOLDOWN_COLOR);
		m_statusText.setString(ToSfString(stream.str()));
		m_statusText.setFillColor(UiStyle::ABILITY_COOLDOWN_COLOR);
	}

	AlignTextLeftCenter(m_statusText, statusPos);
}

void HUD::AbilitySlotWidget::Render(sf::RenderTarget& target) const
{
	target.draw(m_box);
	target.draw(m_iconSlot);
	m_icon.Render(target);
	DrawTextWithShadow(target, m_titleText, UiStyle::TEXT_SHADOW_COLOR, WIDGET_TEXT_SHADOW_OFFSET);
	DrawTextWithShadow(target, m_statusText, UiStyle::TEXT_SHADOW_COLOR, WIDGET_TEXT_SHADOW_OFFSET);
}

HUD::HUD(
	ResourceManager& resources,
	const std::string& levelObjective,
	const PlayerEffectType abilityType
)
	:	m_panelPosition(ScreenLayout::HudPosition()),
		m_healthBarBackground(UiStyle::HEALTH_BAR_SIZE),
		m_healthBarFill(UiStyle::HEALTH_BAR_SIZE),
		m_healthBarHighlight({ UiStyle::HEALTH_BAR_SIZE.x, HEALTH_HIGHLIGHT_HEIGHT }),
		m_goldBox(UiStyle::HUD_GOLD_BOX_SIZE),
		m_objectiveBox(UiStyle::HUD_OBJECTIVE_BOX_SIZE),
		m_healthText(resources.GetFont(AssetPaths::UI_FONT), "", UiStyle::HUD_SMALL_FONT_SIZE),
		m_goldValueText(resources.GetFont(AssetPaths::UI_FONT), "0", UiStyle::HUD_FONT_SIZE),
		m_objectiveText(resources.GetFont(AssetPaths::UI_FONT), "", UiStyle::SLOT_KEY_FONT_SIZE),
		m_abilityWidget(
			resources.GetFont(AssetPaths::UI_FONT),
			ResolveAbilityTitle(abilityType),
			{ m_panelPosition.x + PANEL_INNER_PADDING, m_panelPosition.y + ROW_TWO_OFFSET_Y }
		),
		m_dashWidget(
			resources.GetFont(AssetPaths::UI_FONT),
			DASH_ABILITY_TITLE,
			{
				m_panelPosition.x + PANEL_INNER_PADDING + UiStyle::HUD_ABILITY_BOX_SIZE.x + ELEMENT_GAP,
				m_panelPosition.y + ROW_TWO_OFFSET_Y
			}
		)
{
	InitHealthBar();
	InitGoldBox(resources);
	InitObjectiveBox(levelObjective);
	InitAbilityIcon(resources, abilityType);
	m_dashWidget.SetIconFromTexture(resources.TryGetTexture(AssetPaths::DASH_ICON_TEXTURE));
	Update(WorldStats{});
}

void HUD::InitHealthBar()
{
	const sf::Vector2f healthBarPos = {
		m_panelPosition.x + PANEL_INNER_PADDING,
		m_panelPosition.y + ROW_ONE_OFFSET_Y
	};

	m_healthBarBackground.setPosition(healthBarPos);
	m_healthBarBackground.setFillColor(UiStyle::HEALTH_BAR_BACKGROUND_COLOR);
	m_healthBarBackground.setOutlineThickness(-UiStyle::HEALTH_BAR_OUTLINE_THICKNESS);
	m_healthBarBackground.setOutlineColor(UiStyle::HEALTH_BAR_OUTLINE_COLOR);

	m_healthBarFill.setPosition(healthBarPos);
	m_healthBarFill.setFillColor(UiStyle::HEALTH_BAR_FILL_COLOR);

	m_healthBarHighlight.setPosition(healthBarPos);
	m_healthBarHighlight.setFillColor(UiStyle::HEALTH_BAR_HIGHLIGHT_COLOR);

	m_healthText.setFillColor(UiStyle::TEXT_COLOR);
}

void HUD::InitGoldBox(ResourceManager& resources)
{
	const sf::Vector2f goldBoxPos = {
		m_panelPosition.x + PANEL_INNER_PADDING + UiStyle::HEALTH_BAR_SIZE.x + ELEMENT_GAP,
		m_panelPosition.y + ROW_ONE_OFFSET_Y
	};
	m_goldBox.setPosition(goldBoxPos);
	m_goldBox.setFillColor(UiStyle::PANEL_FILL_COLOR);
	m_goldBox.setOutlineThickness(-WIDGET_OUTLINE_THICKNESS);
	m_goldBox.setOutlineColor(UiStyle::PANEL_OUTLINE_COLOR);

	const sf::FloatRect coinBounds(
		{
			goldBoxPos.x + GOLD_ICON_OFFSET_X,
			goldBoxPos.y + (UiStyle::HUD_GOLD_BOX_SIZE.y - UiStyle::HUD_COIN_ICON_SIZE.y) / 2.f
		},
		UiStyle::HUD_COIN_ICON_SIZE
	);
	m_coinIcon.SetFromSpriteSheet(
		resources.GetSpriteSheet(AssetPaths::COIN_SHEET),
		IDLE_CLIP,
		0,
		coinBounds
	);

	m_goldValueText.setFillColor(UiStyle::GOLD_TEXT_COLOR);
}

void HUD::InitObjectiveBox(const std::string& levelObjective)
{
	const sf::Vector2f objectiveBoxPos = {
		m_panelPosition.x + PANEL_INNER_PADDING,
		m_panelPosition.y + ROW_THREE_OFFSET_Y
	};
	m_objectiveBox.setPosition(objectiveBoxPos);
	m_objectiveBox.setFillColor(UiStyle::PANEL_FILL_COLOR);
	m_objectiveBox.setOutlineThickness(-WIDGET_OUTLINE_THICKNESS);
	m_objectiveBox.setOutlineColor(UiStyle::PANEL_OUTLINE_COLOR);

	m_objectiveText.setFillColor(UiStyle::TEXT_COLOR);
	SetObjective(levelObjective);
}

void HUD::InitAbilityIcon(ResourceManager& resources, const PlayerEffectType abilityType)
{
	switch (abilityType)
	{
		case PlayerEffectType::Heal:
			m_abilityWidget.SetIconFromTexture(
				resources.TryGetTexture(AssetPaths::HEAL_ICON_TEXTURE)
			);
			break;

		case PlayerEffectType::SpeedBoost:
			m_abilityWidget.SetIconFromSpriteSheet(
				resources.GetSpriteSheet(AssetPaths::SPEED_POTION),
				IDLE_CLIP
			);
			break;

		case PlayerEffectType::None:
			break;
	}
}

void HUD::SetObjective(const std::string& levelObjective)
{
	m_objectiveText.setString(ToSfString(levelObjective));
	CenterTextAt(m_objectiveText, GetObjectiveCenter());
}

sf::Vector2f HUD::GetObjectiveCenter() const
{
	return m_objectiveBox.getPosition() + UiStyle::HUD_OBJECTIVE_BOX_SIZE / 2.f;
}

void HUD::Update(const WorldStats& stats)
{
	const int maxHealth = std::max(1, stats.playerMaxHealth);
	const int currentHealth = std::clamp(stats.playerHealth, 0, maxHealth);
	const float healthRatio = static_cast<float>(currentHealth) / static_cast<float>(maxHealth);
	const float fillWidth = UiStyle::HEALTH_BAR_SIZE.x * healthRatio;

	m_healthBarFill.setSize({ fillWidth, UiStyle::HEALTH_BAR_SIZE.y });
	m_healthBarHighlight.setSize({ fillWidth, HEALTH_HIGHLIGHT_HEIGHT });

	m_healthText.setString(
		ToSfString("ХП: " + std::to_string(currentHealth) + " / " + std::to_string(maxHealth))
	);
	CenterTextAt(m_healthText, m_healthBarBackground.getPosition() + UiStyle::HEALTH_BAR_SIZE / 2.f);

	m_goldValueText.setString(ToSfString(std::to_string(stats.score)));
	AlignTextLeftCenter(
		m_goldValueText,
		{
			m_goldBox.getPosition().x + GOLD_VALUE_OFFSET_X,
			m_goldBox.getPosition().y + UiStyle::HUD_GOLD_BOX_SIZE.y / 2.f
		}
	);

	m_abilityWidget.UpdateCooldown(stats.abilityCooldown);
	m_dashWidget.UpdateCooldown(stats.dashCooldown);
}

void HUD::Render(sf::RenderTarget& target) const
{
	DrawCard(target, m_panelPosition, UiStyle::HUD_PANEL_SIZE);

	target.draw(m_healthBarBackground);
	target.draw(m_healthBarFill);
	target.draw(m_healthBarHighlight);
	DrawTextWithShadow(target, m_healthText, UiStyle::TEXT_SHADOW_COLOR, HUD_TEXT_SHADOW_OFFSET);

	target.draw(m_goldBox);
	m_coinIcon.Render(target);
	DrawTextWithShadow(target, m_goldValueText, UiStyle::TEXT_SHADOW_COLOR, HUD_TEXT_SHADOW_OFFSET);

	m_abilityWidget.Render(target);
	m_dashWidget.Render(target);

	target.draw(m_objectiveBox);
	DrawTextWithShadow(target, m_objectiveText, UiStyle::TEXT_SHADOW_COLOR, WIDGET_TEXT_SHADOW_OFFSET);
}
