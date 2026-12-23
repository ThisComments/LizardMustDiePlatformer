#include "Domain/Model/Enemy/Enemy.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "Domain/Model/Map/Map.h"
#include "Domain/Model/Map/TileProperties.h"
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
		m_enemyTuning(tuning),
		m_enemyState(EnemyState::Patrol),
		m_patrolMinX(std::min(minPatrolX, maxPatrolX)),
		m_patrolMaxX(std::max(minPatrolX, maxPatrolX)),
		m_patrolDirection(1.f),
		m_deathTimer(0.f),
		m_alertCooldown(0.f)
{
}

void Enemy::Update(const float dt, EntityContext& context)
{
	UpdateStatusTimers(dt);
	m_activeEffects.Update(dt);
	if (!IsAlive())
	{
		ClearActiveEffects();
	}

	const EffectModifiers effectModifiers = m_activeEffects.ComputeModifiers();
	SyncWeaponModifiers(effectModifiers);
	m_weapon.Update(dt);
	m_alertCooldown = std::max(0.f, m_alertCooldown - dt);
	m_environment.gravity = context.gravity;

	if (!IsAlive())
	{
		HandleDeath(context.events);
	}

	if (m_enemyState == EnemyState::Dead)
	{
		m_deathTimer = std::max(0.f, m_deathTimer - dt);
		ApplyHorizontalMovement(
			0.f,
			1.f,
			0.f,
			0.f,
			DEATH_FRICTION,
			m_environment.isGrounded,
			dt
		);
		ApplyGravity(
			m_environment.gravity,
			m_environment.movementModifiers.gravityScale,
			DEFAULT_JUMP_RELEASE_MULTIPLIER,
			false,
			m_environment.isGrounded,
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
	return m_enemyState == EnemyState::Dead && m_deathTimer <= 0.f;
}

bool Enemy::HandleDeath(std::vector<WorldEvent>& events)
{
	if (m_enemyState == EnemyState::Dead)
	{
		return false;
	}

	m_enemyState = EnemyState::Dead;
	m_deathTimer = m_enemyTuning.deathDuration;
	ClearActiveEffects();
	m_weapon.CancelAttack();
	UpdateVisualState();
	events.push_back({ WorldEventType::LizardDied, 0 });
	return true;
}

EnemyState Enemy::GetEnemyState() const
{
	return m_enemyState;
}

float Enemy::GetEffectiveAggroRange() const
{
	return std::max(m_enemyTuning.perception.baseAggroRange, m_weapon.GetAttackRange());
}

float Enemy::GetEffectiveVerticalAggroTolerance() const
{
	if (m_weapon.GetProjectileSpeed() > 0.f)
	{
		return std::max(
			m_enemyTuning.perception.verticalAggroTolerance,
			m_weapon.GetAttackRange()
		);
	}

	return m_enemyTuning.perception.verticalAggroTolerance;
}

bool Enemy::CanSeePlayer(const EntityContext& context) const
{
	if (!context.isPlayerAlive)
	{
		return false;
	}

	const float dx = std::abs(context.playerPosition.x - m_position.x);
	const float dy = std::abs(context.playerPosition.y - m_position.y);
	if (dx > GetEffectiveAggroRange() || dy > GetEffectiveVerticalAggroTolerance())
	{
		return false;
	}

	return HasLineOfSight(context.map, context.playerPosition);
}

bool Enemy::HasLineOfSight(const Map& map, const sf::Vector2f& targetPosition) const
{
	const sf::Vector2f delta = targetPosition - m_position;
	const float distance = std::hypot(delta.x, delta.y);
	if (distance <= LINE_OF_SIGHT_STEP)
	{
		return true;
	}

	const int steps = static_cast<int>(distance / LINE_OF_SIGHT_STEP);
	for (int step = 1; step < steps; ++step)
	{
		const float t = static_cast<float>(step) / static_cast<float>(steps);
		const sf::Vector2f sample = m_position + delta * t;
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
	const float probeX = m_position.x + dir * (m_collisionSize.x / 2.f + LEDGE_PROBE_FORWARD_OFFSET);
	const float probeY = m_position.y + m_collisionSize.y / 2.f + LEDGE_PROBE_DOWN_OFFSET;
	const TileCollisionType collisionType = GetTileProperties(map.GetTile(probeX, probeY)).collision.type;
	return collisionType == TileCollisionType::Solid || collisionType == TileCollisionType::OneWay;
}

bool Enemy::HasPatrolSpan() const
{
	return m_patrolMaxX - m_patrolMinX > PATROL_SPAN_THRESHOLD;
}

void Enemy::FaceTarget(const sf::Vector2f& targetPosition)
{
	m_facingDirection = targetPosition.x >= m_position.x ? 1.f : -1.f;
}

void Enemy::TryEmitAlert(EntityContext& context)
{
	if (m_alertCooldown > 0.f)
	{
		return;
	}

	m_alertCooldown = m_enemyTuning.perception.alertRepeatCooldown;
	context.events.push_back({ WorldEventType::LizardAlert, 0 });
}

void Enemy::UpdatePatrolDirection(const Map& map)
{
	if (m_hitWallThisStep || (m_environment.isGrounded && !HasGroundAhead(map, m_patrolDirection)))
	{
		m_patrolDirection = -m_patrolDirection;
		return;
	}

	if (m_position.x <= m_patrolMinX && m_patrolDirection < 0.f)
	{
		m_patrolDirection = 1.f;
	}
	else if (m_position.x >= m_patrolMaxX && m_patrolDirection > 0.f)
	{
		m_patrolDirection = -1.f;
	}
}

void Enemy::TryRetreat(
	const EntityContext& context,
	const float retreatSpeed,
	float& moveDirection,
	float& maxSpeed
)
{
	const float retreatDirection = -m_facingDirection;
	const bool withinBounds =
		(retreatDirection < 0.f && m_position.x > m_patrolMinX) ||
		(retreatDirection > 0.f && m_position.x < m_patrolMaxX);

	if (withinBounds &&
		!m_hitWallThisStep &&
		(!m_environment.isGrounded || HasGroundAhead(context.map, retreatDirection)))
	{
		m_enemyState = EnemyState::Patrol;
		moveDirection = retreatDirection;
		maxSpeed = retreatSpeed;
		return;
	}

	m_enemyState = EnemyState::Idle;
}

void Enemy::ApplyMovementPhysics(const float moveDirection, const float maxSpeed, const float dt)
{
	ApplyHorizontalMovement(
		moveDirection,
		m_environment.movementModifiers.movementSpeedScale *
			m_activeEffects.ComputeModifiers().movementSpeedScale,
		maxSpeed,
		m_enemyTuning.movement.acceleration,
		m_environment.groundFriction,
		m_environment.isGrounded,
		dt
	);
	ApplyGravity(
		m_environment.gravity,
		m_environment.movementModifiers.gravityScale,
		DEFAULT_JUMP_RELEASE_MULTIPLIER,
		false,
		m_environment.isGrounded,
		dt
	);
}

void Enemy::OnTileDamage(const int amount, EntityContext& context)
{
	Actor::OnTileDamage(amount, context);
	if (!IsAlive())
	{
		HandleDeath(context.events);
	}
}

void Enemy::UpdateVisualState()
{
	if (m_enemyState == EnemyState::Dead)
	{
		m_visualId = m_enemyTuning.visuals.death;
		return;
	}

	m_visualId = std::abs(m_velocity.x) > m_enemyTuning.movement.moveAnimationThreshold
		? m_enemyTuning.visuals.walk
		: m_enemyTuning.visuals.idle;
}
