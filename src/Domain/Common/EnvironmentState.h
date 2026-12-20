#pragma once

#include "Domain/Common/PhysicsTypes.h"

struct EnvironmentState
{
	bool isGrounded = false;
	float gravity = 0.f;
	float groundFriction = 0.f;
	float groundAccelerationScale = 1.f;
	MovementModifiers movementModifiers;
};
