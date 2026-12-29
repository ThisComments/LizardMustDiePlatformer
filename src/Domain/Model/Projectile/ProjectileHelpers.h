#pragma once

#include <cmath>
#include <memory>

#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Actor/Actor.h"
#include "Domain/Model/Projectile/Projectile.h"
#include "Domain/Model/Weapon/Weapon.h"
#include "Domain/World/EntityContext.h"

namespace ProjectileHelpers
{
	inline constexpr float MIN_DIRECTION_LENGTH = 0.001f;

	inline sf::Vector2f NormalizeOrFallback(
		const sf::Vector2f& delta,
		const float fallbackX
	)
	{
		const float length = std::hypot(delta.x, delta.y);
		if (length > MIN_DIRECTION_LENGTH)
		{
			return delta / length;
		}

		return { fallbackX >= 0.f ? 1.f : -1.f, 0.f };
	}

	inline void SpawnFromWeapon(
		EntityContext& context,
		const Weapon& weapon,
		const ActorTeam ownerTeam,
		const sf::Vector2f& spawnPos,
		const sf::Vector2f& direction
	)
	{
		const ProjectileSpec projectileSpec = {
			weapon.GetProjectileSize(),
			weapon.GetDamage(),
			weapon.GetKnockback(),
			weapon.GetProjectileLifetime(),
			ownerTeam,
			weapon.GetProjectileVisualId()
		};

		context.spawnQueue.push_back(
			std::make_unique<Projectile>(
				spawnPos,
				direction * weapon.GetProjectileSpeed(),
				projectileSpec
			)
		);
	}
}
