#include "Domain/Model/Enemy/Enemy.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "Domain/Model/Map/Map.h"
#include "Domain/World/EntityContext.h"

namespace
{
	constexpr float LEDGE_PROBE_FORWARD_OFFSET = 6.f;
	constexpr float LEDGE_PROBE_DOWN_OFFSET = 10.f;
	constexpr float LINE_OF_SIGHT_STEP = 16.f;
	constexpr float PATROL_SPAN_THRESHOLD = 8.f;
	constexpr float DEATH_FRICTION = 1600.f;
	constexpr float DEFAULT_JUMP_RELEASE_MULTIPLIER = 1.f;
}

Enemy::Enemy(
	const sf::Vector2f& startPosition,
	const float minPatrolX,
	const float maxPatrolX,
	const EnemyTuning& tuning,
	Weapon initialWeapon
)
	:	Actor(
			startPosition,
			tuning.body,
			ActorTeam::Enemy,
			std::move(initialWeapon),
			tuning.visuals.idle
		),
		enemyTuning(tuning),
		enemyState(EnemyState::Patrol),
		patrolMinX(std::min(minPatrolX, maxPatrolX)),
		patrolMaxX(std::max(minPatrolX, maxPatrolX)),
		patrolDirection(1.f),
		deathTimer(0.f),
		alertCooldown(0.f)
{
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

	if (enemyState == EnemyState::Dead)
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
	return enemyState == EnemyState::Dead && deathTimer <= 0.f;
}

bool Enemy::IsHurtboxActive() const
{
	return enemyState != EnemyState::Dead && IsAlive();
}

bool Enemy::HandleDeath(std::vector<WorldEvent>& events)
{
	if (IsAlive() || enemyState == EnemyState::Dead)
	{
		return false;
	}

	enemyState = EnemyState::Dead;
	deathTimer = enemyTuning.deathDuration;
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
	if (dx > enemyTuning.perception.aggroRange || dy > enemyTuning.perception.verticalAggroTolerance)
	{
		return false;
	}

	return HasLineOfSight(context.map, context.playerPosition);
}

bool Enemy::HasLineOfSight(const Map& map, const sf::Vector2f& targetPosition) const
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

bool Enemy::HasPatrolSpan() const
{
	return patrolMaxX - patrolMinX > PATROL_SPAN_THRESHOLD;
}

void Enemy::FaceTarget(const sf::Vector2f& targetPosition)
{
	facingDirection = targetPosition.x >= position.x ? 1.f : -1.f;
}

void Enemy::TryEmitAlert(EntityContext& context)
{
	if (alertCooldown > 0.f)
	{
		return;
	}

	alertCooldown = enemyTuning.perception.alertRepeatCooldown;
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

void Enemy::ApplyMovementPhysics(const float moveDirection, const float maxSpeed, const float dt)
{
	ApplyHorizontalMovement(
		moveDirection,
		environment.movementModifiers.movementSpeedScale,
		maxSpeed,
		enemyTuning.movement.acceleration,
		environment.groundFriction,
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
}

void Enemy::OnTileDamage(const int, EntityContext& context)
{
	if (!IsAlive())
	{
		HandleDeath(context.events);
	}
}

void Enemy::UpdateVisualState()
{
	if (enemyState == EnemyState::Dead)
	{
		visualId = enemyTuning.visuals.death;
		return;
	}

	visualId = std::abs(velocity.x) > enemyTuning.movement.moveAnimationThreshold
		? enemyTuning.visuals.walk
		: enemyTuning.visuals.idle;
}

WorldEventType Enemy::GetAlertEventType() const
{
	return WorldEventType::LizardAlert;
}

WorldEventType Enemy::GetDeathEventType() const
{
	return WorldEventType::LizardDied;
}
