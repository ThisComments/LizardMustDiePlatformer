#pragma once

#include <memory>
#include <vector>

#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Entity/Entity.h"
#include "Domain/World/WorldEvent.h"

class Actor;
class Projectile;

class CombatSystem
{
private:
	void ResolveMeleeAttacks(
		const std::vector<Actor*>& actors,
		std::vector<WorldEvent>& events
	) const;
	void ResolveProjectiles(
		const std::vector<Projectile*>& projectiles,
		const std::vector<Actor*>& actors,
		std::vector<WorldEvent>& events
	) const;
	void ApplyHit(
		Actor& target,
		int damage,
		sf::Vector2f knockbackImpulse,
		std::vector<WorldEvent>& events
	) const;

public:
	void Resolve(
		std::vector<std::unique_ptr<Entity>>& entities,
		std::vector<WorldEvent>& events
	) const;
};
