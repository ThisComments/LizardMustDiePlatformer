#pragma once

#include <SFML/System/Vector2.hpp>

#include "Model/Weapon/Weapon.h"

struct PlayerBodyDefaults
{
	sf::Vector2f collisionSize;
	int maxHealth;
	float invulnerabilityDuration;
};

struct PlayerMovementDefaults
{
	float jumpReleaseGravityMultiplier;
	float dashSpeed;
	float maxSpeed;
	float jumpSpeed;
	float acceleration;
	float verticalSpeedThreshold;
};

struct PlayerAbilityDefaults
{
	float dashDuration;
	float dashCooldown;
	float healCooldown;
	int healAmount;
};

struct PlayerVisualDefaults
{
	float runSpeedThreshold;
	float riseSpeedThreshold;
};

struct PlayerDefaults
{
	PlayerBodyDefaults body;
	PlayerMovementDefaults movement;
	PlayerAbilityDefaults abilities;
	PlayerVisualDefaults visuals;
	WeaponSpec weapon;
};

namespace PlayerConstants
{
	constexpr PlayerDefaults DEFAULTS = {
		{ { 40.f, 80.f }, 100, 1.f },
		{ 2.f, 800.f, 300.f, -650.f, 1800.f, 0.001f },
		{ 0.15f, 2.f, 8.f, 40 },
		{ 10.f, 1.f },
		{
			{ 35, { 280.f, -180.f } },
			{ 88.f, { 72.f, 64.f }, { 16.f, -4.f } },
			{ 2.f, 1.f, 0.2f, 0.7f },
			{},
			{ VISUAL_HERO_WEAPON_IDLE, VISUAL_HERO_WEAPON_ATTACK }
		}
	};
}
