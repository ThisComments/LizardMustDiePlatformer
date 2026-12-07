#pragma once

#include "Domain/Model/Actor/ActorTuning.h"
#include "Domain/Model/Entity/VisualId.h"

struct PlayerJumpTuning
{
	float jumpSpeed = -650.f;
	float jumpReleaseGravityMultiplier = 2.f;
	float verticalSpeedThreshold = 0.001f;
	float riseAnimationThreshold = 1.f;
};

struct PlayerAbilityTuning
{
	float dashSpeed = 800.f;
	float dashDuration = 0.15f;
	float dashCooldown = 2.f;
	float healCooldown = 8.f;
	int healAmount = 40;
};

struct PlayerVisualTuning
{
	VisualId idle = VisualId::HeroIdle;
	VisualId run = VisualId::HeroRun;
	VisualId jump = VisualId::HeroJump;
	VisualId fall = VisualId::HeroFall;
};

struct PlayerTuning
{
	ActorBodyTuning body;
	ActorMovementTuning movement;
	PlayerJumpTuning jump;
	PlayerAbilityTuning abilities;
	PlayerVisualTuning visuals;
};

namespace PlayerConfig
{
	constexpr PlayerTuning DEFAULT_TUNING = {
		.body = {
			.collisionSize = { 40.f, 80.f },
			.maxHealth = 100,
			.invulnerabilityDuration = 1.f
		},
		.movement = {
			.maxSpeed = 300.f,
			.acceleration = 1800.f,
			.moveAnimationThreshold = 10.f
		},
		.jump = {
			.jumpSpeed = -650.f,
			.jumpReleaseGravityMultiplier = 2.f,
			.verticalSpeedThreshold = 0.001f,
			.riseAnimationThreshold = 1.f
		},
		.abilities = {
			.dashSpeed = 800.f,
			.dashDuration = 0.15f,
			.dashCooldown = 2.f,
			.healCooldown = 8.f,
			.healAmount = 40
		},
		.visuals = {
			.idle = VisualId::HeroIdle,
			.run = VisualId::HeroRun,
			.jump = VisualId::HeroJump,
			.fall = VisualId::HeroFall
		}
	};
}
