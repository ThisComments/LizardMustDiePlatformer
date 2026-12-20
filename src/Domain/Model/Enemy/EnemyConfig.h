#pragma once

#include "Domain/Model/Actor/ActorTuning.h"
#include "Domain/Model/Entity/VisualId.h"

struct EnemyPerceptionTuning
{
	float baseAggroRange = 0.f;
	float verticalAggroTolerance = 0.f;
	float alertRepeatCooldown = 0.f;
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
	float deathDuration = 0.f;
};

struct SpearmanTuning
{
	EnemyTuning base;
	float chaseSpeed = 0.f;
	float retreatSpeed = 0.f;
	float attackTriggerRangeScale = 1.f;
	float stopChaseRangeScale = 1.f;
	float minDistanceScale = 0.f;
};

struct SpitterTuning
{
	EnemyTuning base;
	float retreatSpeed = 0.f;
	float minDistanceScale = 0.f;
};

namespace EnemyConfig
{
	constexpr SpearmanTuning SPEARMAN_TUNING = {
		.base = {
			.body = {
				.collisionSize = { 40.f, 80.f },
				.maxHealth = 70,
				.invulnerabilityDuration = 0.22f
			},
			.movement = {
				.maxSpeed = 115.f,
				.acceleration = 1400.f,
				.moveAnimationThreshold = 10.f
			},
			.perception = {
				.baseAggroRange = 340.f,
				.verticalAggroTolerance = 85.f,
				.alertRepeatCooldown = 10.f
			},
			.visuals = {
				.idle = VisualId::SpearmanIdle,
				.walk = VisualId::SpearmanWalk,
				.death = VisualId::SpearmanDeath
			},
			.deathDuration = 0.6f
		},
		.chaseSpeed = 205.f,
		.retreatSpeed = 70.f,
		.attackTriggerRangeScale = 1.25f,
		.stopChaseRangeScale = 0.8f,
		.minDistanceScale = 0.6f
	};

	constexpr SpitterTuning SPITTER_TUNING = {
		.base = {
			.body = {
				.collisionSize = { 40.f, 80.f },
				.maxHealth = 50,
				.invulnerabilityDuration = 0.22f
			},
			.movement = {
				.maxSpeed = 85.f,
				.acceleration = 1200.f,
				.moveAnimationThreshold = 10.f
			},
			.perception = {
				.baseAggroRange = 340.f,
				.verticalAggroTolerance = 85.f,
				.alertRepeatCooldown = 10.f
			},
			.visuals = {
				.idle = VisualId::SpitterIdle,
				.walk = VisualId::SpitterWalk,
				.death = VisualId::SpitterDeath
			},
			.deathDuration = 0.6f
		},
		.retreatSpeed = 135.f,
		.minDistanceScale = 0.35f
	};
}
