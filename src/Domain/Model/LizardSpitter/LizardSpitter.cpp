#include "Domain/Model/LizardSpitter/LizardSpitter.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <utility>

#include "Domain/Model/Projectile/Projectile.h"
#include "Domain/World/EntityContext.h"

namespace
{
	constexpr float MIN_DIRECTION_LENGTH = 0.001f;
}

LizardSpitter::LizardSpitter(
	const sf::Vector2f& startPosition,
	const float minPatrolX,
	const float maxPatrolX,
	const SpitterTuning& tuning,
	Weapon initialWeapon
)
	:	Enemy(startPosition, minPatrolX, maxPatrolX, tuning.base, std::move(initialWeapon)),
		m_tuning(tuning)
{
}

void LizardSpitter::SpawnAcidProjectile(EntityContext& context)
{
	const sf::Vector2f spawnPos = m_weapon.GetVisualPosition(m_position, m_facingDirection);
	sf::Vector2f direction = context.playerPosition - spawnPos;
	const float length = std::hypot(direction.x, direction.y);

	if (length > MIN_DIRECTION_LENGTH)
	{
		direction /= length;
	}
	else
	{
		direction = { m_facingDirection, 0.f };
	}

	const ProjectileSpec projectileSpec = {
		m_weapon.GetProjectileSize(),
		m_weapon.GetDamage(),
		m_weapon.GetKnockback(),
		m_weapon.GetProjectileLifetime(),
		ActorTeam::Enemy,
		m_weapon.GetProjectileVisualId()
	};

	context.spawnQueue.push_back(
		std::make_unique<Projectile>(
			spawnPos,
			direction * m_weapon.GetProjectileSpeed(),
			projectileSpec
		)
	);
	context.events.push_back({ WorldEventType::WeaponSound, 0, m_weapon.GetSoundEffect() });
}

void LizardSpitter::UpdateAI(const float dt, EntityContext& context)
{
	if (m_weapon.ConsumeProjectileTrigger())
	{
		SpawnAcidProjectile(context);
	}

	float moveDirection = 0.f;
	float maxSpeed = m_tuning.base.movement.maxSpeed;
	const float weaponRange = m_weapon.GetAttackRange();
	const float minDistance = std::max(0.f, weaponRange * m_tuning.minDistanceScale);

	if (m_weapon.IsAttacking())
	{
		m_enemyState = EnemyState::Attack;
	}
	else if (CanSeePlayer(context))
	{
		TryEmitAlert(context);
		FaceTarget(context.playerPosition);

		const float horizontalDistance = std::abs(context.playerPosition.x - m_position.x);
		if (horizontalDistance <= weaponRange && m_weapon.CanAttack())
		{
			m_weapon.TryStartAttack();
			m_enemyState = EnemyState::Attack;
		}
		else if (horizontalDistance < minDistance)
		{
			TryRetreat(context, m_tuning.retreatSpeed, moveDirection, maxSpeed);
		}
		else if (horizontalDistance > weaponRange &&
			(!m_environment.isGrounded || HasGroundAhead(context.map, m_facingDirection)))
		{
			m_enemyState = EnemyState::Chase;
			moveDirection = m_facingDirection;
		}
		else
		{
			m_enemyState = EnemyState::Idle;
		}
	}
	else if (HasPatrolSpan())
	{
		m_enemyState = EnemyState::Patrol;
		UpdatePatrolDirection(context.map);
		m_facingDirection = m_patrolDirection;
		moveDirection = m_patrolDirection;
	}
	else
	{
		m_enemyState = EnemyState::Idle;
	}

	ApplyMovementPhysics(moveDirection, maxSpeed, dt);
}
