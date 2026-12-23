#pragma once

#include <memory>
#include <vector>

#include <SFML/Graphics/RenderTarget.hpp>

#include "Domain/Model/Entity/Entity.h"

class DebugHitboxRenderer
{
public:
	void Render(
		sf::RenderTarget& target,
		const std::vector<std::unique_ptr<Entity>>& entities
	) const;
};
