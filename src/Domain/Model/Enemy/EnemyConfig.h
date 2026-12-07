#pragma once

#include "Domain/Model/Actor/ActorTuning.h"
#include "Domain/Model/Entity/VisualId.h"

struct EnemyPerceptionTuning
{
	float aggroRange = 320.f;
	float verticalAggroTolerance = 90.f;
	float alertRepeatCooldown = 6.f;
};

struct EnemyVisualTuning
{
	VisualId idle = VisualId::None;
	VisualId walk = VisualId::None;
	VisualId death = VisualId::None;
};

struct EnemyTuning
{
	ActorBodyTuning body;
	ActorMovementTuning movement;
	EnemyPerceptionTuning perception;
	EnemyVisualTuning visuals;
	float deathDuration = 0.6f;
};

struct SpearmanTuning
{
	EnemyTuning base;
	float chaseSpeed = 205.f;
	float attackTriggerRange = 104.f;
	float stopChaseRange = 76.f;
};

struct SpitterTuning
{
	EnemyTuning base;
	float retreatSpeed = 135.f;
	float minDistance = 200.f;
};

namespace EnemyConfig
{
	constexpr SpearmanTuning SPEARMAN_TUNING = {
		.base = {
			.body = {
				.collisionSize = { 42.f, 76.f },
				.maxHealth = 70,
				.invulnerabilityDuration = 0.22f
			},
			.movement = {
				.maxSpeed = 115.f,
				.acceleration = 1400.f,
				.moveAnimationThreshold = 10.f
			},
			.perception = {
				.aggroRange = 340.f,
				.verticalAggroTolerance = 85.f,
				.alertRepeatCooldown = 6.f
			},
			.visuals = {
				.idle = VisualId::SpearmanIdle,
				.walk = VisualId::SpearmanWalk,
				.death = VisualId::SpearmanDeath
			},
			.deathDuration = 0.6f
		},
		.chaseSpeed = 205.f,
		.attackTriggerRange = 104.f,
		.stopChaseRange = 76.f
	};

	constexpr SpitterTuning SPITTER_TUNING = {
		.base = {
			.body = {
				.collisionSize = { 42.f, 74.f },
				.maxHealth = 55,
				.invulnerabilityDuration = 0.22f
			},
			.movement = {
				.maxSpeed = 85.f,
				.acceleration = 1200.f,
				.moveAnimationThreshold = 10.f
			},
			.perception = {
				.aggroRange = 560.f,
				.verticalAggroTolerance = 240.f,
				.alertRepeatCooldown = 6.f
			},
			.visuals = {
				.idle = VisualId::SpitterIdle,
				.walk = VisualId::SpitterWalk,
				.death = VisualId::SpitterDeath
			},
			.deathDuration = 0.6f
		},
		.retreatSpeed = 135.f,
		.minDistance = 200.f
	};
}
