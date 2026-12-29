#include "Domain/Model/LizardSpitter/LizardSpitter.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "Domain/Model/Projectile/ProjectileHelpers.h"
#include "Domain/World/EntityContext.h"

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
	const sf::Vector2f direction = ProjectileHelpers::NormalizeOrFallback(
		context.playerPosition - spawnPos,
		m_facingDirection
	);

	ProjectileHelpers::SpawnFromWeapon(context, m_weapon, m_team, spawnPos, direction);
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
