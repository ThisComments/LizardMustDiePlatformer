#pragma once

#include "Domain/Model/Actor/ActorTuning.h"
#include "Domain/Model/Entity/VisualId.h"
#include "Domain/Common/Effect.h"

struct PlayerJumpTuning
{
	float jumpSpeed = 0.f;
	float jumpReleaseGravityMultiplier = 0.f;
	float verticalSpeedThreshold = 0.f;
	float riseAnimationThreshold = 0.f;
};

struct PlayerDashTuning
{
	float speed = 0.f;
	float duration = 0.f;
	float cooldown = 0.f;
};

struct PlayerAbilitySpec
{
	EffectSpec effect = { EffectType::None, 0.f, 0.f };
	float cooldown = 0.f;
	const char* soundEffect = "";
};

struct PlayerVisualTuning
{
	VisualId idle = VisualId::None;
	VisualId run = VisualId::None;
	VisualId jump = VisualId::None;
	VisualId fall = VisualId::None;
	VisualId death = VisualId::None;
};

struct PlayerTuning
{
	ActorBodyTuning body;
	ActorMovementTuning movement;
	PlayerJumpTuning jump;
	PlayerDashTuning dash;
	PlayerAbilitySpec ability;
	PlayerVisualTuning visuals;
	float dropThroughDuration = 0.3f;
	float deathDuration = 0.45f;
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
		.dash = {
			.speed = 750.f,
			.duration = 0.15f,
			.cooldown = 2.f
		},
		.ability = {
			.effect = {
				.type = EffectType::DamageBoost,
				.value = 2.f,
				.duration = 10.f
			},
			.cooldown = 8.f,
			.soundEffect = "hero_heal"
		},
		.visuals = {
			.idle = VisualId::HeroIdle,
			.run = VisualId::HeroRun,
			.jump = VisualId::HeroJump,
			.fall = VisualId::HeroFall,
			.death = VisualId::HeroDeath
		},
		.dropThroughDuration = 0.3f,
		.deathDuration = 0.45f
	};
}
