#include "Model/LizardSpearman/LizardSpearman.h"

#include <cmath>

#include "World/EntityContext.h"

namespace
{
	constexpr sf::Vector2f SPEARMAN_HITBOX_SIZE = { 42.f, 76.f };
	constexpr int SPEARMAN_MAX_HEALTH = 70;
	constexpr float SPEARMAN_PATROL_SPEED = 115.f;
	constexpr float SPEARMAN_CHASE_SPEED = 205.f;
	constexpr float SPEARMAN_ACCELERATION = 1400.f;
	constexpr float SPEARMAN_AGGRO_RANGE = 340.f;
	constexpr float SPEARMAN_VERTICAL_TOLERANCE = 85.f;
	constexpr float SPEARMAN_ATTACK_TRIGGER_RANGE = 104.f;
	constexpr float SPEARMAN_STOP_CHASE_RANGE = 76.f;
	constexpr float SPEARMAN_DEATH_DURATION = 0.6f;
	constexpr float WALK_SPEED_THRESHOLD = 10.f;
	constexpr float PATROL_SPAN_THRESHOLD = 8.f;
	constexpr float GRAVITY_RELEASE_MULTIPLIER = 1.f;

	constexpr int SPEAR_DAMAGE = 20;
	constexpr float SPEAR_RANGE = 96.f;
	constexpr sf::Vector2f SPEAR_HITBOX_SIZE = { 78.f, 28.f };
	constexpr sf::Vector2f SPEAR_ANCHOR_OFFSET = { 14.f, 2.f };
	constexpr sf::Vector2f SPEAR_KNOCKBACK = { 260.f, -160.f };
	constexpr float SPEAR_COOLDOWN = 1.35f;
	constexpr float SPEAR_ATTACK_DURATION = 0.44f;
	constexpr float SPEAR_ACTIVE_START = 0.14f;
	constexpr float SPEAR_ACTIVE_END = 0.32f;

	EnemyConfig BuildSpearmanConfig()
	{
		EnemyConfig config;
		config.hitboxSize = SPEARMAN_HITBOX_SIZE;
		config.maxHealth = SPEARMAN_MAX_HEALTH;
		config.aggroRange = SPEARMAN_AGGRO_RANGE;
		config.verticalAggroTolerance = SPEARMAN_VERTICAL_TOLERANCE;
		config.deathDuration = SPEARMAN_DEATH_DURATION;
		config.initialVisualId = VISUAL_SPEARMAN_IDLE;

		config.weaponSpec.damage.amount = SPEAR_DAMAGE;
		config.weaponSpec.geometry.range = SPEAR_RANGE;
		config.weaponSpec.geometry.hitboxSize = SPEAR_HITBOX_SIZE;
		config.weaponSpec.geometry.anchorOffset = SPEAR_ANCHOR_OFFSET;
		config.weaponSpec.damage.knockback = SPEAR_KNOCKBACK;
		config.weaponSpec.timing.cooldown = SPEAR_COOLDOWN;
		config.weaponSpec.timing.duration = SPEAR_ATTACK_DURATION;
		config.weaponSpec.timing.activeStart = SPEAR_ACTIVE_START;
		config.weaponSpec.timing.activeEnd = SPEAR_ACTIVE_END;
		config.weaponSpec.visuals.idle = VISUAL_SPEAR_IDLE;
		config.weaponSpec.visuals.attack = VISUAL_SPEAR_ATTACK;
		return config;
	}
}

LizardSpearman::LizardSpearman(
	const sf::Vector2f startPosition,
	const float minPatrolX,
	const float maxPatrolX
)
	: 	Enemy(startPosition, minPatrolX, maxPatrolX, BuildSpearmanConfig())
{
}

float LizardSpearman::GetCollisionHeight()
{
	return SPEARMAN_HITBOX_SIZE.y;
}

void LizardSpearman::UpdateAI(const float dt, EntityContext& context)
{
	float moveDirection = 0.f;
	float maxSpeed = SPEARMAN_PATROL_SPEED;

	if (weapon.IsAttacking())
	{
		enemyState = ES_ATTACK;
	}
	else if (CanSeePlayer(context))
	{
		TryEmitAlert(context);
		FaceTarget(context.playerPosition);

		const float horizontalDistance = std::abs(context.playerPosition.x - position.x);
		if (horizontalDistance <= SPEARMAN_ATTACK_TRIGGER_RANGE && weapon.CanAttack())
		{
			weapon.TryStartAttack();
			enemyState = ES_ATTACK;
			context.events.push_back({ EVENT_SPEARMAN_ATTACK, 0 });
		}
		else
		{
			enemyState = ES_CHASE;
			maxSpeed = SPEARMAN_CHASE_SPEED;
			if (horizontalDistance > SPEARMAN_STOP_CHASE_RANGE &&
				(!environment.isGrounded || HasGroundAhead(context.map, facingDirection)))
			{
				moveDirection = facingDirection;
			}
		}
	}
	else if (patrolMaxX - patrolMinX > PATROL_SPAN_THRESHOLD)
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

	ApplyHorizontalMovement(
		moveDirection,
		environment.movementModifiers.movementSpeedScale,
		maxSpeed,
		SPEARMAN_ACCELERATION,
		environment.groundFriction,
		environment.isGrounded,
		dt
	);
	ApplyGravity(
		environment.gravity,
		environment.movementModifiers.gravityScale,
		GRAVITY_RELEASE_MULTIPLIER,
		false,
		environment.isGrounded,
		dt
	);
}

void LizardSpearman::UpdateVisualState()
{
	if (enemyState == ES_DEAD)
	{
		visualId = VISUAL_SPEARMAN_DEATH;
		return;
	}

	visualId = std::abs(velocity.x) > WALK_SPEED_THRESHOLD
		? VISUAL_SPEARMAN_WALK
		: VISUAL_SPEARMAN_IDLE;
}

WorldEventType LizardSpearman::GetAlertEventType() const
{
	return EVENT_SPEARMAN_ALERT;
}

WorldEventType LizardSpearman::GetDeathEventType() const
{
	return EVENT_SPEARMAN_DIED;
}
