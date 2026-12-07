#pragma once

#include "Domain/Model/Weapon/Weapon.h"

struct PlayerMovementModifiers
{
	float speedScale = 1.f;
};

struct PlayerModifiers
{
	PlayerMovementModifiers movement;
	WeaponModifiers attack;
};

struct PlayerTemporaryEffects
{
	float speedBoostScale = 1.f;
	float speedBoostRemaining = 0.f;
};
