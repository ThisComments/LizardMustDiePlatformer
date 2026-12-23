#include "Domain/Model/LizardSpearman/LizardSpearman.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "Domain/World/EntityContext.h"

LizardSpearman::LizardSpearman(
	const sf::Vector2f& startPosition,
	const float minPatrolX,
	const float maxPatrolX,
	const SpearmanTuning& tuning,
	Weapon initialWeapon
)
	:	Enemy(startPosition, minPatrolX, maxPatrolX, tuning.base, std::move(initialWeapon)),
		m_tuning(tuning)
{
}

void LizardSpearman::UpdateAI(const float dt, EntityContext& context)
{
	float moveDirection = 0.f;
	float maxSpeed = m_tuning.base.movement.maxSpeed;
	const float weaponRange = m_weapon.GetAttackRange();
	const float attackTriggerRange = std::max(0.f, weaponRange * m_tuning.attackTriggerRangeScale);
	const float stopChaseRange = std::max(0.f, weaponRange * m_tuning.stopChaseRangeScale);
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
		if (horizontalDistance <= attackTriggerRange && m_weapon.CanAttack())
		{
			m_weapon.TryStartAttack();
			m_enemyState = EnemyState::Attack;
			context.events.push_back({ WorldEventType::WeaponSound, 0, m_weapon.GetSoundEffect() });
		}
		else if (horizontalDistance < minDistance)
		{
			TryRetreat(context, m_tuning.retreatSpeed, moveDirection, maxSpeed);
		}
		else if (horizontalDistance > stopChaseRange &&
			(!m_environment.isGrounded || HasGroundAhead(context.map, m_facingDirection)))
		{
			m_enemyState = EnemyState::Chase;
			maxSpeed = m_tuning.chaseSpeed;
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
