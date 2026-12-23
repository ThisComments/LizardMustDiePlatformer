#include "View/WorldView/DebugHitboxRenderer/DebugHitboxRenderer.h"

#include <optional>

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Actor/Actor.h"
#include "Domain/Model/Weapon/Weapon.h"

namespace
{
	constexpr sf::Color WEAPON_IDLE_FILL_COLOR(60, 210, 255, 25);
	constexpr sf::Color WEAPON_IDLE_OUTLINE_COLOR(60, 210, 255, 140);
	constexpr sf::Color WEAPON_WINDUP_FILL_COLOR(255, 200, 40, 55);
	constexpr sf::Color WEAPON_WINDUP_OUTLINE_COLOR(255, 200, 40, 200);
	constexpr sf::Color WEAPON_ACTIVE_FILL_COLOR(255, 50, 50, 95);
	constexpr sf::Color WEAPON_ACTIVE_OUTLINE_COLOR(255, 50, 50, 235);
	constexpr sf::Color WEAPON_ANCHOR_COLOR(255, 255, 255, 220);
	constexpr float DEBUG_HITBOX_OUTLINE_THICKNESS = -2.f;
	constexpr float WEAPON_ANCHOR_MARKER_SIZE = 6.f;
}

void DebugHitboxRenderer::Render(
	sf::RenderTarget& target,
	const std::vector<std::unique_ptr<Entity>>& entities
) const
{
	for (const std::unique_ptr<Entity>& entityPtr : entities)
	{
		const Actor* actor = entityPtr->AsActor();
		if (actor == nullptr || !actor->IsAlive())
		{
			continue;
		}

		const Weapon& weapon = actor->GetWeapon();
		const std::optional<sf::FloatRect> geometryHitbox = weapon.GetGeometryHitbox(
			actor->GetPosition(),
			actor->GetFacingDirection()
		);
		if (geometryHitbox)
		{
			sf::Color fillColor = WEAPON_IDLE_FILL_COLOR;
			sf::Color outlineColor = WEAPON_IDLE_OUTLINE_COLOR;

			if (weapon.IsHitboxActive())
			{
				fillColor = WEAPON_ACTIVE_FILL_COLOR;
				outlineColor = WEAPON_ACTIVE_OUTLINE_COLOR;
			}
			else if (weapon.IsAttacking())
			{
				fillColor = WEAPON_WINDUP_FILL_COLOR;
				outlineColor = WEAPON_WINDUP_OUTLINE_COLOR;
			}

			sf::RectangleShape rect(geometryHitbox->size);
			rect.setPosition(geometryHitbox->position);
			rect.setFillColor(fillColor);
			rect.setOutlineThickness(DEBUG_HITBOX_OUTLINE_THICKNESS);
			rect.setOutlineColor(outlineColor);
			target.draw(rect);
		}

		const sf::Vector2f anchor = actor->GetWeaponVisualPosition();
		sf::RectangleShape anchorMarker({ WEAPON_ANCHOR_MARKER_SIZE, WEAPON_ANCHOR_MARKER_SIZE });
		anchorMarker.setOrigin({
			WEAPON_ANCHOR_MARKER_SIZE / 2.f,
			WEAPON_ANCHOR_MARKER_SIZE / 2.f
		});
		anchorMarker.setPosition(anchor);
		anchorMarker.setFillColor(WEAPON_ANCHOR_COLOR);
		target.draw(anchorMarker);
	}
}
