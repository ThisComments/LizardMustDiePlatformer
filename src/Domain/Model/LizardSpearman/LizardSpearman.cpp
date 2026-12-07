#include "Domain/Model/LizardSpearman/LizardSpearman.h"

#include <cmath>
#include <utility>

#include "Domain/World/EntityContext.h"

LizardSpearman::LizardSpearman(
	const sf::Vector2f startPosition,
	const float minPatrolX,
	const float maxPatrolX,
	const SpearmanTuning& tuning,
	Weapon initialWeapon
)
	: 	Enemy(startPosition, minPatrolX, maxPatrolX, tuning.base, std::move(initialWeapon)),
		m_tuning(tuning)
{
}

void LizardSpearman::UpdateAI(const float dt, EntityContext& context)
{
	float moveDirection = 0.f;
	float maxSpeed = m_tuning.base.movement.maxSpeed;

	if (weapon.IsAttacking())
	{
		enemyState = EnemyState::Attack;
	}
	else if (CanSeePlayer(context))
	{
		TryEmitAlert(context);
		FaceTarget(context.playerPosition);

		const float horizontalDistance = std::abs(context.playerPosition.x - position.x);
		if (horizontalDistance <= m_tuning.attackTriggerRange && weapon.CanAttack())
		{
			weapon.TryStartAttack();
			enemyState = EnemyState::Attack;
			context.events.push_back({ WorldEventType::WeaponSound, 0, weapon.GetSoundEffect() });
		}
		else
		{
			enemyState = EnemyState::Chase;
			maxSpeed = m_tuning.chaseSpeed;
			if (horizontalDistance > m_tuning.stopChaseRange &&
				(!environment.isGrounded || HasGroundAhead(context.map, facingDirection)))
			{
				moveDirection = facingDirection;
			}
		}
	}
	else if (HasPatrolSpan())
	{
		enemyState = EnemyState::Patrol;
		UpdatePatrolDirection(context.map);
		facingDirection = patrolDirection;
		moveDirection = patrolDirection;
	}
	else
	{
		enemyState = EnemyState::Idle;
	}

	ApplyMovementPhysics(moveDirection, maxSpeed, dt);
}
