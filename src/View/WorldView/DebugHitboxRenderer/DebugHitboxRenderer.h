#pragma once

#include <memory>
#include <vector>

#include <SFML/Graphics/RenderTarget.hpp>

#include "Domain/Model/Entity/Entity.h"

namespace DebugHitboxConfig
{
	inline constexpr float OUTLINE_THICKNESS = -2.f; // DEBUG
	inline constexpr sf::Color ACTIVE_FILL_COLOR(255, 50, 50, 95); // DEBUG
	inline constexpr sf::Color ACTIVE_OUTLINE_COLOR(255, 50, 50, 235); // DEBUG
}

class DebugHitboxRenderer
{
public:
	void Render(
		sf::RenderTarget& target,
		const std::vector<std::unique_ptr<Entity>>& entities
	) const;
};
