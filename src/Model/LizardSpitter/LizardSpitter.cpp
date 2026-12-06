#include "Model/LizardSpitter/LizardSpitter.h"

#include <cmath>
#include <memory>
#include <utility>

#include "Model/Projectile/Projectile.h"
#include "World/EntityContext.h"

LizardSpitter::LizardSpitter(
	const sf::Vector2f startPosition,
	const float minPatrolX,
	const float maxPatrolX,
	const SpitterTuning& tuning,
	Weapon initialWeapon
)
	: 	Enemy(startPosition, minPatrolX, maxPatrolX, tuning.base, std::move(initialWeapon)),
		m_tuning(tuning)
{
}

void LizardSpitter::SpawnAcidProjectile(EntityContext& context)
{
	const sf::Vector2f spawnPos = weapon.GetVisualPosition(position, facingDirection);
	sf::Vector2f direction = context.playerPosition - spawnPos;
	const float length = std::hypot(direction.x, direction.y);

	if (length > 0.001f)
	{
		direction /= length;
	}
	else
	{
		direction = { facingDirection, 0.f };
	}

	const ProjectileSpec projectileSpec = {
		weapon.GetProjectileSize(),
		weapon.GetDamage(),
		weapon.GetKnockback(),
		weapon.GetProjectileLifetime(),
		AT_ENEMY,
		weapon.GetProjectileVisualId()
	};

	context.spawnQueue.push_back(
		std::make_unique<Projectile>(
			spawnPos,
			direction * weapon.GetProjectileSpeed(),
			projectileSpec
		)
	);
	context.events.push_back({ EVENT_WEAPON_SOUND, 0, weapon.GetSoundEffect() });
}

void LizardSpitter::UpdateAI(const float dt, EntityContext& context)
{
	if (weapon.ConsumeProjectileTrigger())
	{
		SpawnAcidProjectile(context);
	}

	float moveDirection = 0.f;
	float maxSpeed = m_tuning.base.movement.maxSpeed;

	if (weapon.IsAttacking())
	{
		enemyState = ES_ATTACK;
	}
	else if (CanSeePlayer(context))
	{
		TryEmitAlert(context);
		FaceTarget(context.playerPosition);

		const float horizontalDistance = std::abs(context.playerPosition.x - position.x);
		if (weapon.CanAttack())
		{
			weapon.TryStartAttack();
			enemyState = ES_ATTACK;
		}
		else if (horizontalDistance < m_tuning.minDistance)
		{
			const float retreatDirection = -facingDirection;
			const bool withinBounds =
				(retreatDirection < 0.f && position.x > patrolMinX) ||
				(retreatDirection > 0.f && position.x < patrolMaxX);

			if (withinBounds &&
				!hitWallThisStep &&
				(!environment.isGrounded || HasGroundAhead(context.map, retreatDirection)))
			{
				enemyState = ES_PATROL;
				moveDirection = retreatDirection;
				maxSpeed = m_tuning.retreatSpeed;
			}
			else
			{
				enemyState = ES_IDLE;
			}
		}
		else
		{
			enemyState = ES_IDLE;
		}
	}
	else if (HasPatrolSpan())
	{
		enemyState = ES_PATROL;
		UpdatePatrolDirection(context.map);
		facingDirection = patrolDirection;
		moveDirection = patrolDirection;
	}
	else
	{
		enemyState = ES_IDLE;
	}

	ApplyMovementPhysics(moveDirection, maxSpeed, dt);
}
