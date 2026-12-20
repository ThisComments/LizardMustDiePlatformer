#include "Domain/Systems/CombatSystem/CombatSystem.h"

#include <optional>

#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Actor/Actor.h"
#include "Domain/Model/Enemy/Enemy.h"
#include "Domain/Model/Projectile/Projectile.h"

namespace
{
	bool ApplyHit(
		Actor& target,
		const int damage,
		const sf::Vector2f& knockbackImpulse,
		std::vector<WorldEvent>& events
	)
	{
		if (!target.TakeDamage(damage))
		{
			return false;
		}

		target.ApplyKnockback(knockbackImpulse);

		if (target.GetTeam() == ActorTeam::Player)
		{
			events.push_back({ WorldEventType::PlayerDamaged, damage });
			return true;
		}

		events.push_back({ WorldEventType::LizardDamaged, damage });

		if (!target.IsAlive())
		{
			if (Enemy* enemy = target.AsEnemy())
			{
				enemy->HandleDeath(events);
			}
		}

		return true;
	}

	void ResolveMeleeAttacks(
		const std::vector<Actor*>& actors,
		std::vector<WorldEvent>& events
	)
	{
		for (Actor* attacker : actors)
		{
			if (!attacker->IsAlive())
			{
				continue;
			}

			const std::optional<sf::FloatRect> attackHitbox = attacker->GetAttackHitbox();
			if (!attackHitbox)
			{
				continue;
			}

			Weapon& weapon = attacker->GetWeapon();
			const float direction = attacker->GetFacingDirection() >= 0.f ? 1.f : -1.f;
			const sf::Vector2f baseKnockback = weapon.GetKnockback();
			const sf::Vector2f knockbackImpulse = { baseKnockback.x * direction, baseKnockback.y };

			for (Actor* target : actors)
			{
				if (target == attacker || target->GetTeam() == attacker->GetTeam())
				{
					continue;
				}

				if (!target->IsAlive() || attacker->HasHitTarget(target))
				{
					continue;
				}

				if (!attackHitbox->findIntersection(target->GetBounds()))
				{
					continue;
				}

				if (ApplyHit(*target, weapon.GetDamage(), knockbackImpulse, events))
				{
					attacker->MarkTargetHit(target);
				}
			}
		}
	}

	void ResolveProjectiles(
		const std::vector<Projectile*>& projectiles,
		const std::vector<Actor*>& actors,
		std::vector<WorldEvent>& events
	)
	{
		for (Projectile* projectile : projectiles)
		{
			if (projectile->IsPendingRemoval())
			{
				continue;
			}

			const sf::FloatRect projectileBounds = projectile->GetBounds();
			const float direction = projectile->GetVelocity().x >= 0.f ? 1.f : -1.f;
			const sf::Vector2f baseKnockback = projectile->GetKnockback();
			const sf::Vector2f knockbackImpulse = { baseKnockback.x * direction, baseKnockback.y };

			for (Actor* target : actors)
			{
				if (target->GetTeam() == projectile->GetOwnerTeam() || !target->IsAlive())
				{
					continue;
				}

				if (!projectileBounds.findIntersection(target->GetBounds()))
				{
					continue;
				}

				ApplyHit(*target, projectile->GetDamage(), knockbackImpulse, events);
				projectile->MarkDestroyed();
				break;
			}
		}
	}
}

namespace CombatSystem
{
	void Resolve(
		std::vector<std::unique_ptr<Entity>>& entities,
		std::vector<WorldEvent>& events
	)
	{
		std::vector<Actor*> actors;
		std::vector<Projectile*> projectiles;

		for (const std::unique_ptr<Entity>& entity : entities)
		{
			if (entity->IsPendingRemoval())
			{
				continue;
			}

			if (Actor* actor = entity->AsActor())
			{
				actors.push_back(actor);
			}
			else if (Projectile* projectile = entity->AsProjectile())
			{
				projectiles.push_back(projectile);
			}
		}

		ResolveMeleeAttacks(actors, events);
		ResolveProjectiles(projectiles, actors, events);
	}
}
