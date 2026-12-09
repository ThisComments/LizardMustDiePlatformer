#include "Domain/Model/Player/Player.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

#include "Domain/World/EntityContext.h"

Player::Player(
	const sf::Vector2f& startPosition,
	const PlayerTuning& playerTuning,
	Weapon initialWeapon
)
	:	Actor(
			startPosition,
			playerTuning.body,
			ActorTeam::Player,
			std::move(initialWeapon),
			playerTuning.visuals.idle
		),
		m_tuning(playerTuning)
{
	SetModifiers(m_modifiers);
}

void Player::PushInput(const PlayerInputEvent& event)
{
	m_inputQueue.push_back(event);
}

void Player::Update(const float dt, EntityContext& context)
{
	UpdateStatusTimers(dt);
	UpdateSpeedBoost(dt);
	weapon.Update(dt);
	RefreshEnvironment(context);
	SyncVerticalState();

	const PlayerFrameActions actions = UpdateVelocity(dt);
	if (actions.jumpStarted)
	{
		context.events.push_back({ WorldEventType::PlayerJumped, 0 });
	}
	if (actions.dashStarted)
	{
		context.events.push_back({ WorldEventType::PlayerDashed, 0 });
		weapon.CancelAttack();
	}
	if (actions.attackStarted && IsAlive() && weapon.TryStartAttack())
	{
		context.events.push_back({ WorldEventType::WeaponSound, 0, weapon.GetSoundEffect() });
	}
	if (actions.abilityStarted &&
		m_tuning.ability.soundEffect != nullptr &&
		*m_tuning.ability.soundEffect != '\0')
	{
		context.events.push_back({ WorldEventType::AbilitySound, 0, m_tuning.ability.soundEffect });
	}

	ApplyPhysicsStep(dt, context);
	SyncVerticalState();
	UpdateVisualState();
}

bool Player::IsPendingRemoval() const
{
	return false;
}

bool Player::ApplyEffect(const PlayerEffect& effect)
{
	if (!IsAlive())
	{
		return false;
	}

	switch (effect.type)
	{
		case PlayerEffectType::None:
			return false;

		case PlayerEffectType::Heal:
			return Heal(static_cast<int>(std::round(effect.value)));

		case PlayerEffectType::SpeedBoost:
			return ApplySpeedBoost(effect.value, effect.duration);
	}

	return false;
}

bool Player::ApplySpeedBoost(const float multiplier, const float duration)
{
	if (!IsAlive() || multiplier <= 0.f || duration <= 0.f)
	{
		return false;
	}

	m_temporaryEffects.speedBoostScale = multiplier;
	m_temporaryEffects.speedBoostRemaining = duration;
	return true;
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

const PlayerAbilitySpec& Player::GetAbilitySpec() const
{
	return m_tuning.ability;
}

float Player::GetAbilityCooldown() const
{
	return m_state.ability.cooldownRemaining;
}

float Player::GetDashCooldown() const
{
	return m_state.dash.cooldownRemaining;
}

void Player::OnHorizontalCollision(const float surfaceNormalX)
{
	if (m_state.IsDashing())
	{
		StopDash();
		velocity.x = 0.f;
		return;
	}

	Actor::OnHorizontalCollision(surfaceNormalX);
}

PlayerFrameActions Player::ProcessInputQueue()
{
	PlayerFrameActions actions;

	while (!m_inputQueue.empty())
	{
		const PlayerInputEvent event = m_inputQueue.front();
		m_inputQueue.pop_front();
		HandleInputEvent(event, actions);
	}

	return actions;
}

void Player::HandleInputEvent(
	const PlayerInputEvent& event,
	PlayerFrameActions& actions
)
{
	switch (event.type)
	{
		case PlayerInputEventType::MoveLeftPressed:
			m_state.input.moveLeftHeld = true;
			break;

		case PlayerInputEventType::MoveLeftReleased:
			m_state.input.moveLeftHeld = false;
			break;

		case PlayerInputEventType::MoveRightPressed:
			m_state.input.moveRightHeld = true;
			break;

		case PlayerInputEventType::MoveRightReleased:
			m_state.input.moveRightHeld = false;
			break;

		case PlayerInputEventType::JumpPressed:
			m_state.jump.isHeld = true;
			TryStartJump(actions);
			break;

		case PlayerInputEventType::JumpReleased:
			m_state.jump.isHeld = false;
			break;

		case PlayerInputEventType::DashPressed:
			TryStartDash(actions);
			break;

		case PlayerInputEventType::AbilityPressed:
			TryStartAbility(actions);
			break;

		case PlayerInputEventType::AttackPressed:
			if (!m_state.IsDashing())
			{
				actions.attackStarted = true;
			}
			break;
	}

	const float moveDirection = m_state.MoveDirection();
	if (!m_state.IsDashing() && moveDirection != 0.f)
	{
		facingDirection = moveDirection;
	}
}

void Player::TryStartJump(PlayerFrameActions& actions)
{
	if (actions.AnyMovementStarted() ||
		!environment.movementModifiers.allowsJump ||
		m_state.IsDashing())
	{
		return;
	}

	if (m_state.IsGrounded())
	{
		actions.jumpStarted = true;
		m_state.vertical = VerticalState::Rising;
		m_state.jump.canAirJump = true;
	}
	else if (m_state.jump.canAirJump)
	{
		actions.jumpStarted = true;
		m_state.vertical = VerticalState::Rising;
		m_state.jump.canAirJump = false;
	}
}

void Player::TryStartDash(PlayerFrameActions& actions)
{
	if (actions.AnyMovementStarted() ||
		!environment.movementModifiers.allowsDash ||
		m_state.IsDashing() ||
		m_state.dash.cooldownRemaining > 0.f ||
		(!m_state.IsGrounded() && !m_state.dash.canAirDash))
	{
		return;
	}

	if (!m_state.IsGrounded())
	{
		m_state.dash.canAirDash = false;
	}

	m_state.dash.mode = MovementMode::Dashing;
	m_state.dash.direction = facingDirection;
	m_state.dash.timeRemaining = m_tuning.dash.duration;
	m_state.dash.cooldownRemaining = m_tuning.dash.cooldown;

	actions.dashStarted = true;
}

void Player::TryStartAbility(PlayerFrameActions& actions)
{
	if (actions.abilityStarted ||
		m_state.ability.cooldownRemaining > 0.f ||
		!ApplyEffect(m_tuning.ability.effect))
	{
		return;
	}

	m_state.ability.cooldownRemaining = std::max(0.f, m_tuning.ability.cooldown);
	actions.abilityStarted = true;
}

PlayerFrameActions Player::UpdateVelocity(const float dt)
{
	const bool wasGrounded = m_state.IsGrounded();
	const PlayerFrameActions actions = ProcessInputQueue();

	if (m_state.IsDashing())
	{
		velocity.x = m_state.dash.direction * m_tuning.dash.speed;
		velocity.y = 0.f;
		facingDirection = m_state.dash.direction;
	}
	else
	{
		const float moveDirection = m_state.MoveDirection();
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
			m_state.jump.isHeld,
			wasGrounded,
			dt
		);

		if (actions.jumpStarted)
		{
			velocity.y = m_tuning.jump.jumpSpeed;
		}
	}

	UpdateAbilityTimers(dt, actions.dashStarted, actions.abilityStarted);
	return actions;
}

void Player::UpdateAbilityTimers(
	const float dt,
	const bool dashStartedThisFrame,
	const bool abilityStartedThisFrame
)
{
	if (!abilityStartedThisFrame)
	{
		m_state.ability.cooldownRemaining =
			std::max(0.f, m_state.ability.cooldownRemaining - dt);
	}

	if (dashStartedThisFrame)
	{
		return;
	}

	m_state.dash.cooldownRemaining =
		std::max(0.f, m_state.dash.cooldownRemaining - dt);

	if (m_state.IsDashing())
	{
		m_state.dash.timeRemaining =
			std::max(0.f, m_state.dash.timeRemaining - dt);

		if (m_state.dash.timeRemaining <= 0.f)
		{
			StopDash();
		}
	}
}

void Player::SyncVerticalState()
{
	if (environment.isGrounded)
	{
		m_state.vertical = VerticalState::Grounded;
		m_state.jump.canAirJump = true;
		m_state.dash.canAirDash = true;
	}
	else if (velocity.y < -m_tuning.jump.verticalSpeedThreshold)
	{
		m_state.vertical = VerticalState::Rising;
	}
	else
	{
		m_state.vertical = VerticalState::Falling;
	}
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
	m_state.dash.mode = MovementMode::Normal;
	m_state.dash.timeRemaining = 0.f;
}

void Player::UpdateVisualState()
{
	if (m_state.IsGrounded())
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
