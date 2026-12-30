#include "Domain/Model/Actor/Actor.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "Domain/Systems/CollisionSystem/CollisionSystem.h"
#include "Domain/Systems/LiquidSystem/LiquidSystem.h"
#include "Domain/Systems/TileContactSystem/TileContactSystem.h"
#include "Domain/World/EntityContext.h"

namespace
{
	constexpr float DEFAULT_HEAL_FLASH_DURATION = 0.45f;
	constexpr float MAX_FALL_SPEED = 1500.f;
	constexpr float PIT_KILL_MARGIN = 100.f;
	constexpr float AIR_ACCELERATION_SCALE = 0.85f;
	constexpr float AIR_OVERSPEED_DRAG = 900.f;
	constexpr float AIR_OVERSPEED_FRICTION_SCALE = 0.5f;
}

Actor::Actor(
	const sf::Vector2f& startPosition,
	const ActorBodyTuning& body,
	const ActorTeam initialTeam,
	Weapon initialWeapon,
	const VisualId initialVisualId
)
	:	Entity(initialVisualId),
		m_position(startPosition),
		m_collisionSize(body.collisionSize),
		m_velocity({ 0.f, 0.f }),
		m_facingDirection(1.f),
		m_team(initialTeam),
		m_weapon(std::move(initialWeapon)),
		m_health(std::max(1, body.maxHealth)),
		m_maxHealth(std::max(1, body.maxHealth)),
		m_invulnerabilityDuration(std::max(0.f, body.invulnerabilityDuration)),
		m_invulnerabilityTimer(0.f),
		m_healFlashTimer(0.f),
		m_hitWallThisStep(false),
		m_environmentInitialized(false)
{
	SyncWeaponModifiers(m_activeEffects.ComputeModifiers());
}

sf::Vector2f Actor::GetPosition() const
{
	return m_position;
}

sf::Vector2f Actor::GetVisualPosition() const
{
	return { m_position.x, m_position.y + m_collisionSize.y / 2.f };
}

sf::FloatRect Actor::GetBounds() const
{
	return sf::FloatRect(
		{ m_position.x - m_collisionSize.x / 2.f, m_position.y - m_collisionSize.y / 2.f },
		m_collisionSize
	);
}

bool Actor::IsFacingRight() const
{
	return m_facingDirection >= 0.f;
}

float Actor::GetDamageTimer() const
{
	return m_invulnerabilityTimer;
}

float Actor::GetHealTimer() const
{
	return m_healFlashTimer;
}

VisualId Actor::GetWeaponVisualId() const
{
	if (!IsAlive())
	{
		return VisualId::None;
	}

	return m_weapon.GetCurrentVisualId();
}

sf::Vector2f Actor::GetWeaponVisualPosition() const
{
	return m_weapon.GetVisualPosition(m_position, m_facingDirection);
}

std::uint64_t Actor::GetWeaponAttackId() const
{
	return m_weapon.GetAttackId();
}

bool Actor::IsPendingRemoval() const
{
	return !IsAlive();
}

ActorTeam Actor::GetTeam() const
{
	return m_team;
}

bool Actor::IsGrounded() const
{
	return m_environment.isGrounded;
}


float Actor::GetFacingDirection() const
{
	return m_facingDirection;
}

Weapon& Actor::GetWeapon()
{
	return m_weapon;
}

// DEBUG
const Weapon& Actor::GetWeapon() const
{
	return m_weapon;
}

std::optional<sf::FloatRect> Actor::GetAttackHitbox() const
{
	if (!IsAlive())
	{
		return std::nullopt;
	}

	return m_weapon.GetAttackHitbox(m_position, m_facingDirection);
}

bool Actor::HasHitTarget(const Entity* target) const
{
	return m_weapon.HasHitTarget(target);
}

void Actor::MarkTargetHit(const Entity* target)
{
	m_weapon.MarkTargetHit(target);
}

bool Actor::TakeDamage(const int amount, std::vector<WorldEvent>& events)
{
	if (amount <= 0 || !IsAlive() || m_invulnerabilityTimer > 0.f)
	{
		return false;
	}

	m_health = std::max(0, m_health - amount);
	m_invulnerabilityTimer = m_invulnerabilityDuration;
	if (!IsAlive())
	{
		ClearActiveEffects();
	}
	OnDamaged(amount, events);
	return true;
}

bool Actor::Heal(const int amount)
{
	if (amount <= 0 || !IsAlive() || m_health >= m_maxHealth)
	{
		return false;
	}

	m_health = std::min(m_maxHealth, m_health + amount);
	m_healFlashTimer = DEFAULT_HEAL_FLASH_DURATION;
	return true;
}

bool Actor::ApplyEffect(const EffectSpec& effect)
{
	if (!IsAlive())
	{
		return false;
	}

	switch (effect.type)
	{
		case EffectType::None:
		case EffectType::Score:
			return false;

		case EffectType::Heal:
			return Heal(static_cast<int>(std::round(effect.value)));

		case EffectType::SpeedBoost:
		case EffectType::DamageBoost:
			if (!m_activeEffects.Apply(effect))
			{
				return false;
			}
			SyncWeaponModifiers(m_activeEffects.ComputeModifiers());
			return true;
	}

	return false;
}

const ActiveEffects& Actor::GetActiveEffects() const
{
	return m_activeEffects;
}

void Actor::ApplyKnockback(const sf::Vector2f& impulse)
{
	m_velocity.x = impulse.x;
	m_velocity.y = impulse.y > 0.f
		? std::max(m_velocity.y, impulse.y)
		: std::min(m_velocity.y, impulse.y);
}

int Actor::GetHealth() const
{
	return m_health;
}

int Actor::GetMaxHealth() const
{
	return m_maxHealth;
}

bool Actor::IsAlive() const
{
	return m_health > 0;
}

bool Actor::IsDroppingThroughPlatforms() const
{
	return false;
}

void Actor::UpdateStatusTimers(const float dt)
{
	if (dt <= 0.f)
	{
		return;
	}

	m_invulnerabilityTimer = std::max(0.f, m_invulnerabilityTimer - dt);
	m_healFlashTimer = std::max(0.f, m_healFlashTimer - dt);
}


void Actor::ClearActiveEffects()
{
	m_activeEffects.Clear();
	SyncWeaponModifiers(m_activeEffects.ComputeModifiers());
}


void Actor::SyncWeaponModifiers(const EffectModifiers& effectModifiers)
{
	m_weapon.SetModifiers({ effectModifiers.damageScale, 1.f, 1.f, 1.f });
}

void Actor::RefreshEnvironment(const EntityContext& context)
{
	const AxisCollisionResult groundProbe = CollisionSystem::ResolveVertical(
		GetBounds(),
		context.map,
		0.f,
		IsDroppingThroughPlatforms()
	);
	if (!m_environmentInitialized)
	{
		const LiquidResult liquidResult = LiquidSystem::Resolve(GetBounds(), context.map);
		m_environment = BuildEnvironmentState(groundProbe, liquidResult, context.gravity);
		m_environmentInitialized = true;
		return;
	}

	m_environment.gravity = context.gravity;
	m_environment.isGrounded = groundProbe.isGrounded;
	m_environment.groundFriction = groundProbe.groundFriction;
	m_environment.groundAccelerationScale = groundProbe.groundAccelerationScale;
}

void Actor::ApplyPhysicsStep(const float dt, EntityContext& context)
{
	m_hitWallThisStep = false;
	MoveHorizontally(dt, context);
	const AxisCollisionResult verticalResult = MoveVertically(dt, context);
	const LiquidResult liquidResult = LiquidSystem::Resolve(GetBounds(), context.map);
	const TileContactEffect contactEffect = TileContactSystem::Resolve(GetBounds(), context.map);

	m_environment = BuildEnvironmentState(verticalResult, liquidResult, context.gravity);
	m_environmentInitialized = true;

	if (IsAlive() && m_position.y > context.worldBottom + PIT_KILL_MARGIN)
	{
		Kill();
		return;
	}

	if (TakeDamage(contactEffect.damage, context.events) &&
		IsAlive() &&
		(contactEffect.knockback.x != 0.f || contactEffect.knockback.y != 0.f))
	{
		ApplyKnockback(contactEffect.knockback);
	}
}

void Actor::ApplyHorizontalMovement(
	const float moveDirection,
	const float movementSpeedScale,
	const float maxSpeed,
	const float acceleration,
	const float friction,
	const bool isGrounded,
	const float dt
)
{
	if (dt <= 0.f)
	{
		return;
	}

	const float currentMaxSpeed = maxSpeed * movementSpeedScale;
	if (moveDirection != 0.f)
	{
		ApplyMovingHorizontalVelocity(
			moveDirection,
			currentMaxSpeed,
			acceleration,
			friction,
			isGrounded,
			dt
		);
		return;
	}

	ApplyIdleHorizontalDeceleration(currentMaxSpeed, friction, isGrounded, dt);
}

void Actor::ApplyMovingHorizontalVelocity(
	const float moveDirection,
	const float currentMaxSpeed,
	const float acceleration,
	const float friction,
	const bool isGrounded,
	const float dt
)
{
	const float surfaceAccelerationScale = isGrounded
		? m_environment.groundAccelerationScale
		: AIR_ACCELERATION_SCALE;
	const float effectiveAcceleration = acceleration * surfaceAccelerationScale;
	const bool sameDirection = m_velocity.x * moveDirection > 0.f;
	const float currentSpeed = std::abs(m_velocity.x);

	if (sameDirection && currentSpeed > currentMaxSpeed)
	{
		const float overspeedDrag = isGrounded
			? friction
			: std::max(AIR_OVERSPEED_DRAG, friction * AIR_OVERSPEED_FRICTION_SCALE);
		const float reducedSpeed = std::max(currentMaxSpeed, currentSpeed - overspeedDrag * dt);
		m_velocity.x = moveDirection * reducedSpeed;
		return;
	}

	m_velocity.x += moveDirection * effectiveAcceleration * dt;
	if (sameDirection && std::abs(m_velocity.x) > currentMaxSpeed)
	{
		m_velocity.x = moveDirection * currentMaxSpeed;
	}
}

void Actor::ApplyIdleHorizontalDeceleration(
	const float currentMaxSpeed,
	const float friction,
	const bool isGrounded,
	const float dt
)
{
	if (isGrounded)
	{
		if (m_velocity.x > 0.f)
		{
			m_velocity.x = std::max(0.f, m_velocity.x - friction * dt);
		}
		else if (m_velocity.x < 0.f)
		{
			m_velocity.x = std::min(0.f, m_velocity.x + friction * dt);
		}
		return;
	}

	if (std::abs(m_velocity.x) > currentMaxSpeed)
	{
		const float overspeedDrag = std::max(AIR_OVERSPEED_DRAG, friction * AIR_OVERSPEED_FRICTION_SCALE);
		if (m_velocity.x > 0.f)
		{
			m_velocity.x = std::max(currentMaxSpeed, m_velocity.x - overspeedDrag * dt);
		}
		else
		{
			m_velocity.x = std::min(-currentMaxSpeed, m_velocity.x + overspeedDrag * dt);
		}
	}
}

void Actor::ApplyGravity(
	const float gravity,
	const float gravityScale,
	const float jumpReleaseMultiplier,
	const bool isJumpHeld,
	const bool isGrounded,
	const float dt
)
{
	if (isGrounded || dt <= 0.f)
	{
		return;
	}

	float currentGravity = gravity * gravityScale;
	if (m_velocity.y < 0.f && !isJumpHeld)
	{
		currentGravity *= jumpReleaseMultiplier;
	}

	m_velocity.y += currentGravity * dt;
	m_velocity.y = std::min(m_velocity.y, MAX_FALL_SPEED);
}

void Actor::UpdateFacingFromVelocity()
{
	if (m_velocity.x > ActorConfig::MOVE_THRESHOLD)
	{
		m_facingDirection = 1.f;
	}
	else if (m_velocity.x < -ActorConfig::MOVE_THRESHOLD)
	{
		m_facingDirection = -1.f;
	}
}

void Actor::OnHorizontalCollision(const float surfaceNormalX)
{
	if (m_velocity.x * surfaceNormalX < 0.f)
	{
		m_velocity.x = 0.f;
	}
}

void Actor::OnVerticalCollision(const float surfaceNormalY)
{
	if (m_velocity.y * surfaceNormalY < 0.f)
	{
		m_velocity.y = 0.f;
	}
}

void Actor::OnDamaged(const int amount, std::vector<WorldEvent>& events)
{
	if (m_team == ActorTeam::Player)
	{
		events.push_back({ WorldEventType::PlayerDamaged, amount });
	}
	else if (m_team == ActorTeam::Enemy)
	{
		events.push_back({ WorldEventType::LizardDamaged, amount });
	}
}

void Actor::Kill()
{
	if (!IsAlive())
	{
		return;
	}

	m_health = 0;
	m_invulnerabilityTimer = 0.f;
	ClearActiveEffects();
}

void Actor::MoveHorizontally(const float dt, const EntityContext& context)
{
	const AxisCollisionResult result = CollisionSystem::ResolveHorizontal(
		GetBounds(),
		context.map,
		m_velocity.x * dt
	);
	m_position.x += result.allowedMovement;
	if (result.collided)
	{
		m_hitWallThisStep = true;
		OnHorizontalCollision(result.normal);
	}
}

AxisCollisionResult Actor::MoveVertically(const float dt, const EntityContext& context)
{
	const AxisCollisionResult result = CollisionSystem::ResolveVertical(
		GetBounds(),
		context.map,
		m_velocity.y * dt,
		IsDroppingThroughPlatforms()
	);
	m_position.y += result.allowedMovement;
	if (result.collided)
	{
		OnVerticalCollision(result.normal);
	}
	return result;
}

EnvironmentState Actor::BuildEnvironmentState(
	const AxisCollisionResult& verticalResult,
	const LiquidResult& liquidResult,
	const float gravity
) const
{
	EnvironmentState state;
	state.gravity = gravity;
	state.isGrounded = verticalResult.isGrounded;
	state.groundFriction = verticalResult.groundFriction;
	state.groundAccelerationScale = verticalResult.groundAccelerationScale;
	state.movementModifiers = PhysicsConfig::DEFAULT_MOVEMENT_MODIFIERS;

	if (liquidResult.isInLiquid)
	{
		state.movementModifiers = liquidResult.modifiers;
	}

	return state;
}
