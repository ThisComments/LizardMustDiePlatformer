#include "Model/Enemy/Enemy.h"

#include <algorithm>
#include <cmath>

#include "Model/Map/Map.h"
#include "World/EntityContext.h"

namespace
{
	constexpr float ENEMY_INVULNERABILITY_DURATION = 0.22f;
	constexpr float ALERT_REPEAT_COOLDOWN = 6.f;
	constexpr float LEDGE_PROBE_FORWARD_OFFSET = 6.f;
	constexpr float LEDGE_PROBE_DOWN_OFFSET = 10.f;
	constexpr float LINE_OF_SIGHT_STEP = 16.f;
	constexpr float DEATH_FRICTION = 1600.f;
	constexpr float DEFAULT_JUMP_RELEASE_MULTIPLIER = 1.f;
}

Enemy::Enemy(
	const sf::Vector2f startPosition,
	const float minPatrolX,
	const float maxPatrolX,
	const EnemyConfig& config
)
	: 	Actor(
			startPosition,
			config.hitboxSize,
			config.maxHealth,
			AT_ENEMY,
			config.initialVisualId,
			ENEMY_INVULNERABILITY_DURATION
		),
		enemyState(ES_PATROL),
		patrolMinX(std::min(minPatrolX, maxPatrolX)),
		patrolMaxX(std::max(minPatrolX, maxPatrolX)),
		patrolDirection(1.f),
		aggroRange(config.aggroRange),
		verticalAggroTolerance(config.verticalAggroTolerance),
		deathDuration(config.deathDuration),
		deathTimer(0.f),
		alertCooldown(0.f)
{
	weapon = Weapon(config.weaponSpec);
}

void Enemy::Update(const float dt, EntityContext& context)
{
	UpdateStatusTimers(dt);
	weapon.Update(dt);
	alertCooldown = std::max(0.f, alertCooldown - dt);
	environment.gravity = context.gravity;

	if (!IsAlive())
	{
		HandleDeath(context.events);
	}

	if (enemyState == ES_DEAD)
	{
		deathTimer = std::max(0.f, deathTimer - dt);
		ApplyHorizontalMovement(
			0.f,
			1.f,
			0.f,
			0.f,
			DEATH_FRICTION,
			environment.isGrounded,
			dt
		);
		ApplyGravity(
			environment.gravity,
			environment.movementModifiers.gravityScale,
			DEFAULT_JUMP_RELEASE_MULTIPLIER,
			false,
			environment.isGrounded,
			dt
		);
		ApplyPhysicsStep(dt, context);
		UpdateVisualState();
		return;
	}

	UpdateAI(dt, context);
	ApplyPhysicsStep(dt, context);

	if (!IsAlive())
	{
		HandleDeath(context.events);
	}

	UpdateVisualState();
}

bool Enemy::IsPendingRemoval() const
{
	return enemyState == ES_DEAD && deathTimer <= 0.f;
}

bool Enemy::IsHurtboxActive() const
{
	return enemyState != ES_DEAD && IsAlive();
}

bool Enemy::HandleDeath(std::vector<WorldEvent>& events)
{
	if (IsAlive() || enemyState == ES_DEAD)
	{
		return false;
	}

	enemyState = ES_DEAD;
	deathTimer = deathDuration;
	weapon.CancelAttack();
	velocity.x = 0.f;
	UpdateVisualState();
	events.push_back({ GetDeathEventType(), 0 });
	return true;
}

EnemyState Enemy::GetEnemyState() const
{
	return enemyState;
}

bool Enemy::CanSeePlayer(const EntityContext& context) const
{
	if (!context.isPlayerAlive)
	{
		return false;
	}

	const float dx = std::abs(context.playerPosition.x - position.x);
	const float dy = std::abs(context.playerPosition.y - position.y);
	if (dx > aggroRange || dy > verticalAggroTolerance)
	{
		return false;
	}

	return HasLineOfSight(context.map, context.playerPosition);
}

bool Enemy::HasLineOfSight(const Map& map, const sf::Vector2f targetPosition) const
{
	const sf::Vector2f delta = targetPosition - position;
	const float distance = std::hypot(delta.x, delta.y);
	if (distance <= LINE_OF_SIGHT_STEP)
	{
		return true;
	}

	const int steps = static_cast<int>(distance / LINE_OF_SIGHT_STEP);
	for (int step = 1; step < steps; ++step)
	{
		const float t = static_cast<float>(step) / static_cast<float>(steps);
		const sf::Vector2f sample = position + delta * t;
		if (map.IsSolid(sample.x, sample.y))
		{
			return false;
		}
	}

	return true;
}

bool Enemy::HasGroundAhead(const Map& map, const float direction) const
{
	const float dir = direction >= 0.f ? 1.f : -1.f;
	const float probeX = position.x + dir * (collisionSize.x / 2.f + LEDGE_PROBE_FORWARD_OFFSET);
	const float probeY = position.y + collisionSize.y / 2.f + LEDGE_PROBE_DOWN_OFFSET;
	return map.IsSolid(probeX, probeY);
}

void Enemy::FaceTarget(const sf::Vector2f targetPosition)
{
	facingDirection = targetPosition.x >= position.x ? 1.f : -1.f;
}

void Enemy::TryEmitAlert(EntityContext& context)
{
	if (alertCooldown > 0.f)
	{
		return;
	}

	alertCooldown = ALERT_REPEAT_COOLDOWN;
	context.events.push_back({ GetAlertEventType(), 0 });
}

void Enemy::UpdatePatrolDirection(const Map& map)
{
	if (hitWallThisStep || (environment.isGrounded && !HasGroundAhead(map, patrolDirection)))
	{
		patrolDirection = -patrolDirection;
		return;
	}

	if (position.x <= patrolMinX && patrolDirection < 0.f)
	{
		patrolDirection = 1.f;
	}
	else if (position.x >= patrolMaxX && patrolDirection > 0.f)
	{
		patrolDirection = -1.f;
	}
}

void Enemy::OnLiquidDamage(const int, EntityContext& context)
{
	if (!IsAlive())
	{
		HandleDeath(context.events);
	}
}
