#include "Model/LizardSpearman/LizardSpearman.h"

#include <cmath>
#include <utility>

#include "World/EntityContext.h"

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
		enemyState = ES_ATTACK;
	}
	else if (CanSeePlayer(context))
	{
		TryEmitAlert(context);
		FaceTarget(context.playerPosition);

		const float horizontalDistance = std::abs(context.playerPosition.x - position.x);
		if (horizontalDistance <= m_tuning.attackTriggerRange && weapon.CanAttack())
		{
			weapon.TryStartAttack();
			enemyState = ES_ATTACK;
			context.events.push_back({ EVENT_WEAPON_SOUND, 0, weapon.GetSoundEffect() });
		}
		else
		{
			enemyState = ES_CHASE;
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
