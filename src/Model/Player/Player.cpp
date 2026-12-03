#include "Model/Player/Player.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "Model/Player/PlayerConstants.h"
#include "World/EntityContext.h"

Player::Player(const sf::Vector2f startPosition)
	: 	Actor(
			startPosition,
			PlayerConstants::DEFAULTS.body.collisionSize,
			PlayerConstants::DEFAULTS.body.maxHealth,
			AT_PLAYER,
			VISUAL_HERO_IDLE,
			PlayerConstants::DEFAULTS.body.invulnerabilityDuration
		)
{
	SetModifiers(m_modifiers);
}

void Player::PushInput(const PlayerInputEvent& event)
{
	m_stateManager.PushInput(event);
}

void Player::Update(const float dt, EntityContext& context)
{
	UpdateStatusTimers(dt);
	UpdateSpeedBoost(dt);
	weapon.Update(dt);
	RefreshEnvironment(context);
	m_stateManager.ApplyPhysicsResult(environment.isGrounded, velocity.y);

	const PlayerStateActions actions = UpdateVelocity(dt);
	if (actions.movement.jumpStarted)
	{
		context.events.push_back({ EVENT_PLAYER_JUMPED, 0 });
	}
	if (actions.movement.dashStarted)
	{
		weapon.CancelAttack();
	}
	if (actions.combat.attackStarted && IsAlive() && weapon.TryStartAttack())
	{
		context.events.push_back({ EVENT_PLAYER_ATTACK, 0 });
	}
	if (actions.abilities.healStarted &&
		Heal(PlayerConstants::DEFAULTS.abilities.healAmount))
	{
		context.events.push_back({
			EVENT_PLAYER_HEALED,
			PlayerConstants::DEFAULTS.abilities.healAmount
		});
	}

	ApplyPhysicsStep(dt, context);
	m_stateManager.ApplyPhysicsResult(environment.isGrounded, velocity.y);
	UpdateVisualState();
}

bool Player::IsPendingRemoval() const
{
	return false;
}

void Player::ApplySpeedBoost(const float multiplier, const float duration)
{
	if (multiplier <= 0.f || duration <= 0.f)
	{
		return;
	}

	m_temporaryEffects.speedBoostScale = multiplier;
	m_temporaryEffects.speedBoostRemaining = duration;
}

void Player::SetModifiers(const PlayerModifiers& modifiers)
{
	const WeaponModifiers& attack = modifiers.attack;
	if (!std::isfinite(modifiers.movement.speedScale) ||
		modifiers.movement.speedScale <= 0.f ||
		!std::isfinite(attack.damageScale) ||
		attack.damageScale < 0.f ||
		!std::isfinite(attack.attackSpeedScale) ||
		attack.attackSpeedScale <= 0.f ||
		!std::isfinite(attack.rangeScale) ||
		attack.rangeScale < 0.f ||
		!std::isfinite(attack.knockbackScale) ||
		attack.knockbackScale < 0.f)
	{
		throw std::invalid_argument("Player modifier scales must be finite and greater than zero");
	}

	m_modifiers = modifiers;
	WeaponSpec weaponSpec = PlayerConstants::DEFAULTS.weapon;
	weaponSpec.modifiers = m_modifiers.attack;
	weapon.SetSpec(weaponSpec);
}

const PlayerModifiers& Player::GetModifiers() const
{
	return m_modifiers;
}

float Player::GetHealCooldown() const
{
	return m_stateManager.GetState().abilities.healCooldownRemaining;
}

float Player::GetDashCooldown() const
{
	return m_stateManager.GetState().dash.cooldownRemaining;
}

void Player::OnHorizontalCollision(const float surfaceNormalX)
{
	if (m_stateManager.GetState().IsDashing())
	{
		StopDash();
		return;
	}

	Actor::OnHorizontalCollision(surfaceNormalX);
}

PlayerStateActions Player::UpdateVelocity(const float dt)
{
	const bool wasGrounded = m_stateManager.GetState().IsGrounded();
	const bool canHeal = IsAlive() && health < maxHealth;

	const PlayerStateActions actions = m_stateManager.ProcessInputQueue(
		environment.movementModifiers.allowsJump,
		environment.movementModifiers.allowsDash,
		canHeal
	);
	const PlayerState& state = m_stateManager.GetState();

	if (state.IsDashing())
	{
		velocity.x = state.dash.direction * PlayerConstants::DEFAULTS.movement.dashSpeed;
		velocity.y = 0.f;
		facingDirection = state.dash.direction;
	}
	else
	{
		const float moveDirection = state.MoveDirection();
		if (moveDirection != 0.f)
		{
			facingDirection = moveDirection;
		}

		ApplyHorizontalMovement(
			moveDirection,
			environment.movementModifiers.movementSpeedScale *
				m_modifiers.movement.speedScale *
				m_temporaryEffects.speedBoostScale,
			PlayerConstants::DEFAULTS.movement.maxSpeed,
			PlayerConstants::DEFAULTS.movement.acceleration,
			environment.groundFriction,
			wasGrounded,
			dt
		);
		ApplyGravity(
			environment.gravity,
			environment.movementModifiers.gravityScale,
			PlayerConstants::DEFAULTS.movement.jumpReleaseGravityMultiplier,
			state.jump.isHeld,
			wasGrounded,
			dt
		);

		if (actions.movement.jumpStarted)
		{
			velocity.y = PlayerConstants::DEFAULTS.movement.jumpSpeed;
		}
	}

	m_stateManager.UpdateTimers(dt, actions.movement.dashStarted);

	return actions;
}

void Player::UpdateSpeedBoost(const float dt)
{
	if (m_temporaryEffects.speedBoostRemaining <= 0.f)
	{
		return;
	}

	m_temporaryEffects.speedBoostRemaining =
		std::max(0.f, m_temporaryEffects.speedBoostRemaining - dt);
	if (m_temporaryEffects.speedBoostRemaining <= 0.f)
	{
		m_temporaryEffects.speedBoostScale = 1.f;
	}
}

void Player::StopDash()
{
	m_stateManager.StopDash();
	velocity.x = 0.f;
}

void Player::UpdateVisualState()
{
	if (m_stateManager.GetState().IsGrounded())
	{
		visualId = std::abs(velocity.x) > PlayerConstants::DEFAULTS.visuals.runSpeedThreshold
			? VISUAL_HERO_RUN
			: VISUAL_HERO_IDLE;
	}
	else
	{
		visualId = velocity.y < -PlayerConstants::DEFAULTS.visuals.riseSpeedThreshold
			? VISUAL_HERO_JUMP
			: VISUAL_HERO_FALL;
	}
}
