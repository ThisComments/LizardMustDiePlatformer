#include "View/WorldView/WorldRenderer/WorldRenderer.h"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/View.hpp>

#include "Infrastructure/ResourceManager/AssetPaths.h"
#include "View/UI/TextUtils/TextUtils.h"
#include "View/UI/UiStyle.h"
#include "Domain/Model/Actor/Actor.h" // DEBUG
#include "Domain/Model/Interactable/Interactable.h" // DEBUG

namespace
{
	constexpr sf::Vector2f INTERACT_PROMPT_BOX_SIZE = { 42.f, 26.f };
	constexpr float INTERACT_PROMPT_OFFSET_Y = 22.f;
	constexpr float INTERACT_PROMPT_OUTLINE_THICKNESS = -2.f;
	constexpr sf::Vector2f INTERACT_PROMPT_SHADOW_OFFSET = { 1.f, 1.f };
	constexpr const char* INTERACT_PROMPT_LABEL = "[F]";
	constexpr sf::Color DEBUG_BODY_FILL_COLOR(60, 220, 90, 55); // DEBUG
	constexpr sf::Color DEBUG_BODY_OUTLINE_COLOR(60, 220, 90, 220); // DEBUG
	constexpr sf::Color DEBUG_ATTACK_FILL_COLOR(255, 50, 50, 95); // DEBUG
	constexpr sf::Color DEBUG_ATTACK_OUTLINE_COLOR(255, 50, 50, 235); // DEBUG
	constexpr sf::Color DEBUG_INTERACT_FILL_COLOR(0, 0, 0, 0); // DEBUG
	constexpr sf::Color DEBUG_INTERACT_OUTLINE_COLOR(60, 220, 255, 220); // DEBUG
	constexpr float DEBUG_OUTLINE_THICKNESS = -2.f; // DEBUG
}

WorldRenderer::WorldRenderer(
	const World& world,
	const CameraController& camera,
	ResourceManager& resourceManager,
	const LevelBackgroundConfig& backgroundConfig
)
	:	m_world(world),
		m_camera(camera),
		m_skyColor(backgroundConfig.skyColor),
		m_background(resourceManager, world.GetBounds().size, backgroundConfig),
		m_mapRenderer(resourceManager),
		m_entityRenderer(resourceManager),
		m_interactPromptText(
			resourceManager.GetFont(AssetPaths::UI_FONT),
			ToSfString(INTERACT_PROMPT_LABEL),
			UiStyle::SLOT_KEY_FONT_SIZE
		),
		m_showDebugHitboxes(true)
{
	m_interactPromptText.setFillColor(UiStyle::GOLD_TEXT_COLOR);
	Update(0.f);
}

void WorldRenderer::Update(const float dt)
{
	m_entityRenderer.Update(m_world.GetEntities(), dt);
}

void WorldRenderer::SpawnEffect(const VisualId visualId, const sf::Vector2f& position)
{
	m_entityRenderer.SpawnEffect(visualId, position);
}

void WorldRenderer::SetInteractPrompt(const std::optional<sf::Vector2f>& position)
{
	m_interactPromptPosition = position;
}

void WorldRenderer::SetDebugHitboxesEnabled(const bool enabled)
{
	m_showDebugHitboxes = enabled;
}

void WorldRenderer::Render(sf::RenderTarget& target) const
{
	const sf::View& cameraView = m_camera.GetView();
	target.setView(cameraView);

	sf::RectangleShape skyBackdrop(cameraView.getSize());
	skyBackdrop.setPosition(cameraView.getCenter() - cameraView.getSize() / 2.f);
	skyBackdrop.setFillColor(m_skyColor);
	target.draw(skyBackdrop);

	m_background.Draw(target, cameraView);
	m_mapRenderer.DrawBackground(target, m_world.GetMap(), cameraView);
	m_mapRenderer.DrawSolids(target, m_world.GetMap(), cameraView);

	m_entityRenderer.Render(target);

	m_mapRenderer.DrawLiquids(target, m_world.GetMap(), cameraView);
	RenderInteractPrompt(target);

	if (m_showDebugHitboxes)
	{
		// DEBUG
		const auto drawDebugRect = [&target](
			const sf::FloatRect& bounds,
			const sf::Color fillColor,
			const sf::Color outlineColor
		)
		{
			sf::RectangleShape rect(bounds.size);
			rect.setPosition(bounds.position);
			rect.setFillColor(fillColor);
			rect.setOutlineThickness(DEBUG_OUTLINE_THICKNESS);
			rect.setOutlineColor(outlineColor);
			target.draw(rect);
		};

		for (const std::unique_ptr<Entity>& entity : m_world.GetEntities())
		{
			drawDebugRect(
				entity->GetBounds(),
				DEBUG_BODY_FILL_COLOR,
				DEBUG_BODY_OUTLINE_COLOR
			);

			if (const Actor* actor = entity->AsActor())
			{
				if (const std::optional<sf::FloatRect> attackHitbox = actor->GetAttackHitbox())
				{
					drawDebugRect(
						*attackHitbox,
						DEBUG_ATTACK_FILL_COLOR,
						DEBUG_ATTACK_OUTLINE_COLOR
					);
				}
			}

			if (const Interactable* interactable = entity->AsInteractable())
			{
				drawDebugRect(
					interactable->GetInteractionBounds(),
					DEBUG_INTERACT_FILL_COLOR,
					DEBUG_INTERACT_OUTLINE_COLOR
				);
			}
		}

		m_debugHitboxRenderer.Render(target, m_world.GetEntities());
	}
}

void WorldRenderer::RenderInteractPrompt(sf::RenderTarget& target) const
{
	if (!m_interactPromptPosition)
	{
		return;
	}

	const sf::Vector2f boxCenter = {
		m_interactPromptPosition->x,
		m_interactPromptPosition->y - INTERACT_PROMPT_OFFSET_Y
	};

	sf::RectangleShape box(INTERACT_PROMPT_BOX_SIZE);
	box.setOrigin(INTERACT_PROMPT_BOX_SIZE / 2.f);
	box.setPosition(boxCenter);
	box.setFillColor(UiStyle::PANEL_FILL_COLOR);
	box.setOutlineThickness(INTERACT_PROMPT_OUTLINE_THICKNESS);
	box.setOutlineColor(UiStyle::GOLD_TEXT_COLOR);
	target.draw(box);

	sf::Text text = m_interactPromptText;
	CenterTextAt(text, boxCenter);
	DrawTextWithShadow(target, text, UiStyle::TEXT_SHADOW_COLOR, INTERACT_PROMPT_SHADOW_OFFSET);
}
