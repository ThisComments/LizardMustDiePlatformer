#include "Domain/Model/Player/Player.h"

#include <algorithm>
#include <optional>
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
}

void Player::PushInput(const PlayerInputEvent& event)
{
	m_inputQueue.push_back(event);
}

bool Player::ConsumeInteractRequest()
{
	const bool requested = m_interactRequested;
	m_interactRequested = false;
	return requested;
}

void Player::Update(const float dt, EntityContext& context)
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
	RefreshEnvironment(context);
	SyncVerticalState();

	if (!IsAlive())
	{
		if (!m_deathStarted)
		{
			m_deathStarted = true;
			m_deathTimer = m_tuning.deathDuration;
		}
		m_deathTimer = std::max(0.f, m_deathTimer - dt);
		m_inputQueue.clear();
		m_weapon.CancelAttack();
		StopDash();
		ApplyHorizontalMovement(
			0.f,
			1.f,
			0.f,
			0.f,
			m_environment.groundFriction,
			m_state.IsGrounded(),
			dt
		);
		ApplyGravity(
			m_environment.gravity,
			m_environment.movementModifiers.gravityScale,
			m_tuning.jump.jumpReleaseGravityMultiplier,
			false,
			m_state.IsGrounded(),
			dt
		);
		ApplyPhysicsStep(dt, context);
		SyncVerticalState();
		UpdateVisualState();
		return;
	}

	const PlayerFrameActions actions = UpdateVelocity(dt, effectModifiers);
	if (actions.jumpStarted)
	{
		context.events.push_back({ WorldEventType::PlayerJumped, 0 });
	}
	if (actions.dashStarted)
	{
		context.events.push_back({ WorldEventType::PlayerDashed, 0 });
		m_weapon.CancelAttack();
	}
	if (actions.attackStarted && m_weapon.TryStartAttack())
	{
		context.events.push_back({ WorldEventType::WeaponSound, 0, m_weapon.GetSoundEffect() });
	}
	if (actions.abilityStarted &&
		m_tuning.ability.soundEffect != nullptr &&
		*m_tuning.ability.soundEffect != '\0')
	{
		context.events.push_back({ WorldEventType::AbilitySound, 0, m_tuning.ability.soundEffect });
	}
	if (actions.healPotionUsed)
	{
		context.events.push_back({ WorldEventType::PlayerHealed, 0 });
	}

	ApplyPhysicsStep(dt, context);
	if (!IsAlive())
	{
		if (!m_deathStarted)
		{
			m_deathStarted = true;
			m_deathTimer = m_tuning.deathDuration;
		}
		ClearActiveEffects();
	}

	SyncVerticalState();
	UpdateVisualState();
}

bool Player::IsPendingRemoval() const
{
	return false;
}

bool Player::IsDroppingThroughPlatforms() const
{
	return m_dropThroughTimer > 0.f;
}

bool Player::IsDeathAnimationFinished() const
{
	return m_deathStarted && m_deathTimer <= 0.f;
}

bool Player::AddItem(const CollectibleType itemType, const EffectSpec& effect)
{
	if (!IsAlive())
	{
		return false;
	}

	return m_inventory.AddItem(itemType, effect);
}

int Player::GetItemCount(const CollectibleType itemType) const
{
	return m_inventory.GetItemCount(itemType);
}

const Inventory& Player::GetInventory() const
{
	return m_inventory;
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
		m_velocity.x = 0.f;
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

		case PlayerInputEventType::InteractPressed:
			m_interactRequested = true;
			break;

		case PlayerInputEventType::UseConsumablePressed:
			TryUseHealPotion(actions);
			break;

		case PlayerInputEventType::DropThroughPressed:
			if (m_state.IsGrounded())
			{
				m_dropThroughTimer = m_tuning.dropThroughDuration;
			}
			break;
	}

	const float moveDirection = m_state.MoveDirection();
	if (!m_state.IsDashing() && moveDirection != 0.f)
	{
		m_facingDirection = moveDirection;
	}
}

void Player::TryStartJump(PlayerFrameActions& actions)
{
	if (actions.AnyMovementStarted() ||
		!m_environment.movementModifiers.allowsJump ||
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
		!m_environment.movementModifiers.allowsDash ||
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
	m_state.dash.direction = m_facingDirection;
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

void Player::TryUseHealPotion(PlayerFrameActions& actions)
{
	if (!IsAlive() || actions.healPotionUsed)
	{
		return;
	}

	const std::optional<EffectSpec> effect =
		m_inventory.PeekEffect(CollectibleType::HealPotion);
	if (!effect || !ApplyEffect(*effect))
	{
		return;
	}

	m_inventory.ConsumeItem(CollectibleType::HealPotion);
	actions.healPotionUsed = true;
}

PlayerFrameActions Player::UpdateVelocity(
	const float dt,
	const EffectModifiers& effectModifiers
)
{
	const bool wasGrounded = m_state.IsGrounded();
	const PlayerFrameActions actions = ProcessInputQueue();
	const EffectModifiers currentModifiers = actions.abilityStarted
		? m_activeEffects.ComputeModifiers()
		: effectModifiers;

	if (m_state.IsDashing())
	{
		m_velocity.x = m_state.dash.direction * m_tuning.dash.speed;
		m_velocity.y = 0.f;
		m_facingDirection = m_state.dash.direction;
	}
	else
	{
		const float moveDirection = m_state.MoveDirection();
		if (moveDirection != 0.f)
		{
			m_facingDirection = moveDirection;
		}

		ApplyHorizontalMovement(
			moveDirection,
			m_environment.movementModifiers.movementSpeedScale *
				currentModifiers.movementSpeedScale,
			m_tuning.movement.maxSpeed,
			m_tuning.movement.acceleration,
			m_environment.groundFriction,
			wasGrounded,
			dt
		);
		ApplyGravity(
			m_environment.gravity,
			m_environment.movementModifiers.gravityScale,
			m_tuning.jump.jumpReleaseGravityMultiplier,
			m_state.jump.isHeld,
			wasGrounded,
			dt
		);

		if (actions.jumpStarted)
		{
			m_velocity.y = m_tuning.jump.jumpSpeed;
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
	m_dropThroughTimer = std::max(0.f, m_dropThroughTimer - dt);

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
	if (m_environment.isGrounded)
	{
		m_state.vertical = VerticalState::Grounded;
		m_state.jump.canAirJump = true;
		m_state.dash.canAirDash = true;
	}
	else if (m_velocity.y < -m_tuning.jump.verticalSpeedThreshold)
	{
		m_state.vertical = VerticalState::Rising;
	}
	else
	{
		m_state.vertical = VerticalState::Falling;
	}
}

void Player::StopDash()
{
	m_state.dash.mode = MovementMode::Normal;
	m_state.dash.timeRemaining = 0.f;
}

void Player::UpdateVisualState()
{
	if (!IsAlive())
	{
		m_visualId = m_tuning.visuals.death;
		return;
	}

	if (m_state.IsGrounded())
	{
		m_visualId = std::abs(m_velocity.x) > m_tuning.movement.moveAnimationThreshold
			? m_tuning.visuals.run
			: m_tuning.visuals.idle;
	}
	else
	{
		m_visualId = m_velocity.y < -m_tuning.jump.riseAnimationThreshold
			? m_tuning.visuals.jump
			: m_tuning.visuals.fall;
	}
}
