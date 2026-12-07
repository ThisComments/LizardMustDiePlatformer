#include "Domain/Model/Player/Player.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

#include "Domain/World/EntityContext.h"

Player::Player(
	const sf::Vector2f startPosition,
	const PlayerTuning& playerTuning,
	Weapon initialWeapon
)
	: 	Actor(
			startPosition,
			playerTuning.body,
			ActorTeam::Player,
			std::move(initialWeapon),
			playerTuning.visuals.idle
		),
		m_tuning(playerTuning),
		m_stateManager(playerTuning)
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
		context.events.push_back({ WorldEventType::PlayerJumped, 0 });
	}
	if (actions.movement.dashStarted)
	{
		context.events.push_back({ WorldEventType::PlayerDashed, 0 });
		weapon.CancelAttack();
	}
	if (actions.combat.attackStarted && IsAlive() && weapon.TryStartAttack())
	{
		context.events.push_back({ WorldEventType::WeaponSound, 0, weapon.GetSoundEffect() });
	}
	if (actions.abilities.healStarted && Heal(m_tuning.abilities.healAmount))
	{
		context.events.push_back({ WorldEventType::PlayerHealed, m_tuning.abilities.healAmount });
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

void Player::SetModifiers(const PlayerModifiers& playerModifiers)
{
	const WeaponModifiers& attack = playerModifiers.attack;
	if (!std::isfinite(playerModifiers.movement.speedScale) ||
		playerModifiers.movement.speedScale <= 0.f ||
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

	m_modifiers = playerModifiers;
	weapon.SetModifiers(m_modifiers.attack);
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
		velocity.x = state.dash.direction * m_tuning.abilities.dashSpeed;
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
			m_tuning.movement.maxSpeed,
			m_tuning.movement.acceleration,
			environment.groundFriction,
			wasGrounded,
			dt
		);
		ApplyGravity(
			environment.gravity,
			environment.movementModifiers.gravityScale,
			m_tuning.jump.jumpReleaseGravityMultiplier,
			state.jump.isHeld,
			wasGrounded,
			dt
		);

		if (actions.movement.jumpStarted)
		{
			velocity.y = m_tuning.jump.jumpSpeed;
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
		visualId = std::abs(velocity.x) > m_tuning.movement.moveAnimationThreshold
			? m_tuning.visuals.run
			: m_tuning.visuals.idle;
	}
	else
	{
		visualId = velocity.y < -m_tuning.jump.riseAnimationThreshold
			? m_tuning.visuals.jump
			: m_tuning.visuals.fall;
	}
}
