#pragma once

#include "Model/Actor/ActorTuning.h"
#include "Model/Entity/VisualId.h"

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
	VisualId idle = VISUAL_HERO_IDLE;
	VisualId run = VISUAL_HERO_RUN;
	VisualId jump = VISUAL_HERO_JUMP;
	VisualId fall = VISUAL_HERO_FALL;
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
			.idle = VISUAL_HERO_IDLE,
			.run = VISUAL_HERO_RUN,
			.jump = VISUAL_HERO_JUMP,
			.fall = VISUAL_HERO_FALL
		}
	};
}
