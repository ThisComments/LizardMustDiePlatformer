#pragma once

#include <cstdint>

enum class VerticalState : std::uint8_t
{
	Grounded = 0,
	Rising = 1,
	Falling = 2,
};

enum class MovementMode : std::uint8_t
{
	Normal = 0,
	Dashing = 1,
};

struct PlayerInputState
{
	bool moveLeftHeld = false;
	bool moveRightHeld = false;

	float MoveDirection() const
	{
		return (moveRightHeld ? 1.f : 0.f) - (moveLeftHeld ? 1.f : 0.f);
	}
};

struct PlayerJumpState
{
	bool isHeld = false;
	bool canAirJump = false;
};

struct PlayerDashState
{
	MovementMode mode = MovementMode::Normal;
	bool canAirDash = false;
	float direction = 1.f;
	float timeRemaining = 0.f;
	float cooldownRemaining = 0.f;
};

struct PlayerAbilityState
{
	float cooldownRemaining = 0.f;
};

struct PlayerState
{
	VerticalState vertical = VerticalState::Falling;
	PlayerInputState input;
	PlayerJumpState jump;
	PlayerDashState dash;
	PlayerAbilityState ability;

	bool IsGrounded() const
	{
		return vertical == VerticalState::Grounded;
	}

	bool IsDashing() const
	{
		return dash.mode == MovementMode::Dashing;
	}

	float MoveDirection() const
	{
		return input.MoveDirection();
	}
};

struct PlayerFrameActions
{
	bool jumpStarted = false;
	bool dashStarted = false;
	bool abilityStarted = false;
	bool attackStarted = false;
	bool healPotionUsed = false;

	bool AnyMovementStarted() const
	{
		return jumpStarted || dashStarted;
	}
};
