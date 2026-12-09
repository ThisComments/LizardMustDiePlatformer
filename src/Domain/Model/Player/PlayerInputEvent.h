#pragma once

#include <cstdint>

enum class PlayerInputEventType : std::uint8_t
{
	MoveLeftPressed = 0,
	MoveLeftReleased = 1,
	MoveRightPressed = 2,
	MoveRightReleased = 3,
	JumpPressed = 4,
	JumpReleased = 5,
	DashPressed = 6,
	AbilityPressed = 7,
	AttackPressed = 8,
};

struct PlayerInputEvent
{
	PlayerInputEventType type;
};
