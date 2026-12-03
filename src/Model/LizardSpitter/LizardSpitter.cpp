#include "Model/LizardSpitter/LizardSpitter.h"

#include <cmath>
#include <memory>

#include "Model/Projectile/Projectile.h"
#include "World/EntityContext.h"

namespace
{
	constexpr sf::Vector2f SPITTER_HITBOX_SIZE = { 42.f, 74.f };
	constexpr int SPITTER_MAX_HEALTH = 55;
	constexpr float SPITTER_PATROL_SPEED = 85.f;
	constexpr float SPITTER_RETREAT_SPEED = 135.f;
	constexpr float SPITTER_ACCELERATION = 1200.f;
	constexpr float SPITTER_AGGRO_RANGE = 560.f;
	constexpr float SPITTER_VERTICAL_TOLERANCE = 240.f;
	constexpr float SPITTER_MIN_DISTANCE = 200.f;
	constexpr float SPITTER_DEATH_DURATION = 0.6f;
	constexpr float WALK_SPEED_THRESHOLD = 10.f;
	constexpr float PATROL_SPAN_THRESHOLD = 8.f;
	constexpr float GRAVITY_RELEASE_MULTIPLIER = 1.f;

	constexpr int ACID_DAMAGE = 15;
	constexpr float ACID_PROJECTILE_SPEED = 420.f;
	constexpr sf::Vector2f ACID_PROJECTILE_SIZE = { 22.f, 16.f };
	constexpr sf::Vector2f SPITTER_WEAPON_ANCHOR_OFFSET = { 18.f, -10.f };
	constexpr sf::Vector2f ACID_KNOCKBACK = { 170.f, -100.f };
	constexpr float SPITTER_COOLDOWN = 2.15f;
	constexpr float SPITTER_ATTACK_DURATION = 0.56f;
	constexpr float SPITTER_PROJECTILE_SPAWN_TIME = 0.26f;

	EnemyConfig BuildSpitterConfig()
	{
		EnemyConfig config;
		config.hitboxSize = SPITTER_HITBOX_SIZE;
		config.maxHealth = SPITTER_MAX_HEALTH;
		config.aggroRange = SPITTER_AGGRO_RANGE;
		config.verticalAggroTolerance = SPITTER_VERTICAL_TOLERANCE;
		config.deathDuration = SPITTER_DEATH_DURATION;
		config.initialVisualId = VISUAL_SPITTER_IDLE;

		config.weaponSpec.damage.amount = ACID_DAMAGE;
		config.weaponSpec.geometry.range = SPITTER_AGGRO_RANGE;
		config.weaponSpec.geometry.hitboxSize = { 0.f, 0.f };
		config.weaponSpec.geometry.anchorOffset = SPITTER_WEAPON_ANCHOR_OFFSET;
		config.weaponSpec.damage.knockback = ACID_KNOCKBACK;
		config.weaponSpec.timing.cooldown = SPITTER_COOLDOWN;
		config.weaponSpec.timing.duration = SPITTER_ATTACK_DURATION;
		config.weaponSpec.timing.activeStart = 0.f;
		config.weaponSpec.timing.activeEnd = 0.f;
		config.weaponSpec.projectile.spawnTime = SPITTER_PROJECTILE_SPAWN_TIME;
		config.weaponSpec.visuals.idle = VISUAL_SPITTER_WEAPON_IDLE;
		config.weaponSpec.visuals.attack = VISUAL_SPITTER_WEAPON_ATTACK;
		return config;
	}
}

LizardSpitter::LizardSpitter(
	const sf::Vector2f startPosition,
	const float minPatrolX,
	const float maxPatrolX
)
	: 	Enemy(startPosition, minPatrolX, maxPatrolX, BuildSpitterConfig())
{
}

float LizardSpitter::GetCollisionHeight()
{
	return SPITTER_HITBOX_SIZE.y;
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

	context.spawnQueue.push_back(
		std::make_unique<Projectile>(
			spawnPos,
			direction * ACID_PROJECTILE_SPEED,
			ACID_PROJECTILE_SIZE,
			ACID_DAMAGE,
			ACID_KNOCKBACK,
			AT_ENEMY,
			VISUAL_ACID_PROJECTILE
		)
	);
	context.events.push_back({ EVENT_SPITTER_ATTACK, 0 });
}

void LizardSpitter::UpdateAI(const float dt, EntityContext& context)
{
	if (weapon.ConsumeProjectileTrigger())
	{
		SpawnAcidProjectile(context);
	}

	float moveDirection = 0.f;
	float maxSpeed = SPITTER_PATROL_SPEED;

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
		else if (horizontalDistance < SPITTER_MIN_DISTANCE)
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
				maxSpeed = SPITTER_RETREAT_SPEED;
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
		SPITTER_ACCELERATION,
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

void LizardSpitter::UpdateVisualState()
{
	if (enemyState == ES_DEAD)
	{
		visualId = VISUAL_SPITTER_DEATH;
		return;
	}

	visualId = std::abs(velocity.x) > WALK_SPEED_THRESHOLD
		? VISUAL_SPITTER_WALK
		: VISUAL_SPITTER_IDLE;
}

WorldEventType LizardSpitter::GetAlertEventType() const
{
	return EVENT_SPITTER_ALERT;
}

WorldEventType LizardSpitter::GetDeathEventType() const
{
	return EVENT_SPITTER_DIED;
}
