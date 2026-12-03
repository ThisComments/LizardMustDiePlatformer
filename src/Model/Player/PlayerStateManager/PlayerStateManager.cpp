#include "Model/Player/PlayerStateManager/PlayerStateManager.h"

#include <algorithm>

#include "Model/Player/PlayerConstants.h"

void PlayerStateManager::PushInput(const PlayerInputEvent& event)
{
	m_inputQueue.push_back(event);
}

PlayerStateActions PlayerStateManager::ProcessInputQueue(
	const bool allowsJump,
	const bool allowsDash,
	const bool canHeal
)
{
	PlayerStateActions actions;

	while (!m_inputQueue.empty())
	{
		const PlayerInputEvent event = m_inputQueue.front();
		m_inputQueue.pop_front();

		HandleEvent(event, allowsJump, allowsDash, canHeal, actions);
	}

	return actions;
}

void PlayerStateManager::HandleEvent(
	const PlayerInputEvent& event,
	const bool allowsJump,
	const bool allowsDash,
	const bool canHeal,
	PlayerStateActions& actions
)
{
	switch (event.type)
	{
		case INPUT_MOVE_LEFT_PRESSED:
			m_state.input.moveLeftHeld = true;
			UpdateFacing();
			break;

		case INPUT_MOVE_LEFT_RELEASED:
			m_state.input.moveLeftHeld = false;
			UpdateFacing();
			break;

		case INPUT_MOVE_RIGHT_PRESSED:
			m_state.input.moveRightHeld = true;
			UpdateFacing();
			break;

		case INPUT_MOVE_RIGHT_RELEASED:
			m_state.input.moveRightHeld = false;
			UpdateFacing();
			break;

		case INPUT_JUMP_PRESSED:
			m_state.jump.isHeld = true;
			TryStartJump(allowsJump, actions);
			break;

		case INPUT_JUMP_RELEASED:
			m_state.jump.isHeld = false;
			break;

		case INPUT_DASH_PRESSED:
			TryStartDash(allowsDash, actions);
			break;

		case INPUT_HEAL_PRESSED:
			TryStartHeal(canHeal, actions);
			break;

		case INPUT_ATTACK_PRESSED:
			if (!m_state.IsDashing())
			{
				actions.combat.attackStarted = true;
			}
			break;
	}
}

void PlayerStateManager::UpdateFacing()
{
	const float direction = m_state.input.MoveDirection();
	if (direction != 0.f)
	{
		m_state.input.facingDirection = direction;
	}
}

void PlayerStateManager::TryStartJump(
	const bool allowsJump,
	PlayerStateActions& actions
)
{
	if (actions.AnyStarted() || !allowsJump || m_state.IsDashing())
	{
		return;
	}

	if (m_state.IsGrounded())
	{
		actions.movement.jumpStarted = true;
		m_state.vertical = VerticalState::Rising;
		m_state.jump.canAirJump = true;
	}
	else if (m_state.jump.canAirJump)
	{
		actions.movement.jumpStarted = true;
		actions.movement.airJumpStarted = true;
		m_state.vertical = VerticalState::Rising;
		m_state.jump.canAirJump = false;
	}
}

void PlayerStateManager::TryStartDash(
	const bool allowsDash,
	PlayerStateActions& actions
)
{
	if (actions.AnyStarted() ||
		!allowsDash ||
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
	m_state.dash.direction = m_state.input.facingDirection;
	m_state.dash.timeRemaining = PlayerConstants::DEFAULTS.abilities.dashDuration;
	m_state.dash.cooldownRemaining = PlayerConstants::DEFAULTS.abilities.dashCooldown;

	actions.movement.dashStarted = true;
}

void PlayerStateManager::TryStartHeal(
	const bool canHeal,
	PlayerStateActions& actions
)
{
	if (!canHeal ||
		actions.abilities.healStarted ||
		m_state.abilities.healCooldownRemaining > 0.f)
	{
		return;
	}

	m_state.abilities.healCooldownRemaining = PlayerConstants::DEFAULTS.abilities.healCooldown;
	actions.abilities.healStarted = true;
}

void PlayerStateManager::UpdateTimers(
	const float dt,
	const bool dashStartedThisFrame
)
{
	m_state.abilities.healCooldownRemaining =
		std::max(0.f, m_state.abilities.healCooldownRemaining - dt);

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

void PlayerStateManager::ApplyPhysicsResult(
	const bool isGrounded,
	const float verticalVelocity
)
{
	if (isGrounded)
	{
		m_state.vertical = VerticalState::Grounded;
		m_state.jump.canAirJump = true;
		m_state.dash.canAirDash = true;
	}
	else if (verticalVelocity < -PlayerConstants::DEFAULTS.movement.verticalSpeedThreshold)
	{
		m_state.vertical = VerticalState::Rising;
	}
	else
	{
		m_state.vertical = VerticalState::Falling;
	}
}

void PlayerStateManager::StopDash()
{
	m_state.dash.mode = MovementMode::Normal;
	m_state.dash.timeRemaining = 0.f;
}

const PlayerState& PlayerStateManager::GetState() const
{
	return m_state;
}
