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
	constexpr float DIRECTION_SPEED_THRESHOLD = 10.f;
	constexpr float PIT_KILL_MARGIN = 100.f;
	constexpr float AIR_ACCELERATION_SCALE = 0.85f;
	constexpr float AIR_OVERSPEED_DRAG = 900.f;
}

Actor::Actor(
	const sf::Vector2f& startPosition,
	const ActorBodyTuning& body,
	const ActorTeam initialTeam,
	Weapon initialWeapon,
	const VisualId initialVisualId
)
	:	Entity(initialVisualId),
		position(startPosition),
		collisionSize(body.collisionSize),
		velocity({ 0.f, 0.f }),
		facingDirection(1.f),
		team(initialTeam),
		weapon(std::move(initialWeapon)),
		health(std::max(1, body.maxHealth)),
		maxHealth(std::max(1, body.maxHealth)),
		invulnerabilityDuration(std::max(0.f, body.invulnerabilityDuration)),
		invulnerabilityTimer(0.f),
		healFlashTimer(0.f),
		hitWallThisStep(false)
{
}

sf::Vector2f Actor::GetPosition() const
{
	return position;
}

sf::Vector2f Actor::GetVisualPosition() const
{
	return GetFeetPosition();
}

sf::FloatRect Actor::GetBounds() const
{
	return sf::FloatRect(
		{ position.x - collisionSize.x / 2.f, position.y - collisionSize.y / 2.f },
		collisionSize
	);
}

float Actor::GetRenderDepth() const
{
	return GetFeetPosition().y;
}

bool Actor::IsFacingRight() const
{
	return facingDirection >= 0.f;
}

float Actor::GetDamageTimer() const
{
	return invulnerabilityTimer;
}

float Actor::GetHealTimer() const
{
	return healFlashTimer;
}

VisualId Actor::GetWeaponVisualId() const
{
	if (!IsAlive())
	{
		return VisualId::None;
	}

	return weapon.GetCurrentVisualId();
}

sf::Vector2f Actor::GetWeaponVisualPosition() const
{
	return weapon.GetVisualPosition(position, facingDirection);
}

std::uint64_t Actor::GetWeaponAttackId() const
{
	return weapon.GetAttackId();
}

bool Actor::IsPendingRemoval() const
{
	return !IsAlive();
}

sf::FloatRect Actor::GetHurtbox() const
{
	return GetBounds();
}

bool Actor::IsHurtboxActive() const
{
	return IsAlive();
}

ActorTeam Actor::GetTeam() const
{
	return team;
}

float Actor::GetFacingDirection() const
{
	return facingDirection;
}

Weapon& Actor::GetWeapon()
{
	return weapon;
}

std::optional<sf::FloatRect> Actor::GetAttackHitbox() const
{
	if (!IsAlive())
	{
		return std::nullopt;
	}

	return weapon.GetAttackHitbox(position, facingDirection);
}

bool Actor::TakeDamage(const int amount)
{
	if (amount <= 0 || !IsAlive() || invulnerabilityTimer > 0.f)
	{
		return false;
	}

	health = std::max(0, health - amount);
	invulnerabilityTimer = invulnerabilityDuration;
	return true;
}

bool Actor::Heal(const int amount)
{
	if (amount <= 0 || !IsAlive() || health >= maxHealth)
	{
		return false;
	}

	health = std::min(maxHealth, health + amount);
	healFlashTimer = DEFAULT_HEAL_FLASH_DURATION;
	return true;
}

void Actor::ApplyKnockback(const sf::Vector2f& impulse)
{
	velocity.x = impulse.x;
	velocity.y = std::min(velocity.y, impulse.y);
}

int Actor::GetHealth() const
{
	return health;
}

int Actor::GetMaxHealth() const
{
	return maxHealth;
}

bool Actor::IsAlive() const
{
	return health > 0;
}

bool Actor::IsInvulnerable() const
{
	return invulnerabilityTimer > 0.f;
}

void Actor::UpdateStatusTimers(const float dt)
{
	if (dt <= 0.f)
	{
		return;
	}

	invulnerabilityTimer = std::max(0.f, invulnerabilityTimer - dt);
	healFlashTimer = std::max(0.f, healFlashTimer - dt);
}

void Actor::RefreshEnvironment(const EntityContext& context)
{
	const AxisCollisionResult groundProbe = CollisionSystem::ResolveVertical(
		GetBounds(),
		context.map,
		0.f
	);
	const LiquidResult liquidResult = LiquidSystem::Resolve(GetBounds(), context.map);
	environment = BuildEnvironmentState(groundProbe, liquidResult, context.gravity);
}

void Actor::ApplyPhysicsStep(const float dt, EntityContext& context)
{
	hitWallThisStep = false;
	MoveHorizontally(dt, context);
	const AxisCollisionResult verticalResult = MoveVertically(dt, context);
	const LiquidResult liquidResult = LiquidSystem::Resolve(GetBounds(), context.map);
	const TileContactEffect contactEffect = TileContactSystem::Resolve(GetBounds(), context.map);

	environment = BuildEnvironmentState(verticalResult, liquidResult, context.gravity);

	if (IsAlive() && position.y > context.worldBottom + PIT_KILL_MARGIN)
	{
		Kill();
		return;
	}

	if (contactEffect.damage > 0 && TakeDamage(contactEffect.damage))
	{
		ApplyKnockback(contactEffect.knockback);
		OnTileDamage(contactEffect.damage, context);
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
		? environment.groundAccelerationScale
		: AIR_ACCELERATION_SCALE;
	const float effectiveAcceleration = acceleration * surfaceAccelerationScale;
	const bool sameDirection = velocity.x * moveDirection > 0.f;
	const float currentSpeed = std::abs(velocity.x);

	if (sameDirection && currentSpeed > currentMaxSpeed)
	{
		const float overspeedDrag = isGrounded
			? friction
			: std::max(AIR_OVERSPEED_DRAG, friction * 0.5f); // TODO: MAGIC_NUMBER
		const float reducedSpeed = std::max(currentMaxSpeed, currentSpeed - overspeedDrag * dt);
		velocity.x = moveDirection * reducedSpeed;
		return;
	}

	velocity.x += moveDirection * effectiveAcceleration * dt;
	if (sameDirection && std::abs(velocity.x) > currentMaxSpeed)
	{
		velocity.x = moveDirection * currentMaxSpeed;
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
		if (velocity.x > 0.f)
		{
			velocity.x = std::max(0.f, velocity.x - friction * dt);
		}
		else if (velocity.x < 0.f)
		{
			velocity.x = std::min(0.f, velocity.x + friction * dt);
		}
		return;
	}

	if (std::abs(velocity.x) > currentMaxSpeed)
	{
		if (velocity.x > 0.f)
		{
			velocity.x = std::max(currentMaxSpeed, velocity.x - AIR_OVERSPEED_DRAG * dt);
		}
		else
		{
			velocity.x = std::min(-currentMaxSpeed, velocity.x + AIR_OVERSPEED_DRAG * dt);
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
	if (isGrounded)
	{
		return;
	}

	float currentGravity = gravity * gravityScale;
	if (velocity.y < 0.f && !isJumpHeld)
	{
		currentGravity *= jumpReleaseMultiplier;
	}

	velocity.y += currentGravity * dt;
	velocity.y = std::min(velocity.y, MAX_FALL_SPEED);
}

void Actor::UpdateFacingFromVelocity()
{
	if (velocity.x > DIRECTION_SPEED_THRESHOLD)
	{
		facingDirection = 1.f;
	}
	else if (velocity.x < -DIRECTION_SPEED_THRESHOLD)
	{
		facingDirection = -1.f;
	}
}

sf::Vector2f Actor::GetFeetPosition() const
{
	return { position.x, position.y + collisionSize.y / 2.f };
}

void Actor::OnHorizontalCollision(const float surfaceNormalX)
{
	if (velocity.x * surfaceNormalX < 0.f)
	{
		velocity.x = 0.f;
	}
}

void Actor::OnVerticalCollision(const float surfaceNormalY)
{
	if (velocity.y * surfaceNormalY < 0.f)
	{
		velocity.y = 0.f;
	}
}

void Actor::OnTileDamage(const int amount, EntityContext& context)
{
	if (team == ActorTeam::Player)
	{
		context.events.push_back({ WorldEventType::PlayerDamaged, amount });
	}
	else if (team == ActorTeam::Enemy)
	{
		context.events.push_back({ WorldEventType::LizardDamaged, amount });
	}
}

void Actor::Kill()
{
	if (!IsAlive())
	{
		return;
	}

	health = 0;
	invulnerabilityTimer = 0.f;
}

void Actor::MoveHorizontally(const float dt, const EntityContext& context)
{
	const AxisCollisionResult result = CollisionSystem::ResolveHorizontal(
		GetBounds(),
		context.map,
		velocity.x * dt
	);
	position.x += result.allowedMovement;
	if (result.collided)
	{
		hitWallThisStep = true;
		OnHorizontalCollision(result.normal);
	}
}

AxisCollisionResult Actor::MoveVertically(const float dt, const EntityContext& context)
{
	const AxisCollisionResult result = CollisionSystem::ResolveVertical(
		GetBounds(),
		context.map,
		velocity.y * dt
	);
	position.y += result.allowedMovement;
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
	state.movementModifiers = DEFAULT_MOVEMENT_MODIFIERS;

	if (liquidResult.isInLiquid)
	{
		state.movementModifiers = liquidResult.modifiers;
	}

	return state;
}
