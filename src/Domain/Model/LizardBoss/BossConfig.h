#pragma once

#include <cstddef>
#include <cstdint>

#include "Domain/Model/Enemy/EnemyConfig.h"
#include "Domain/Model/Weapon/Weapon.h"

struct BossPhaseTiming
{
	float telegraphDuration = 0.48f;
	float comboTelegraphDuration = 0.32f;
	float recoverDuration = 0.55f;
	float pauseMinDuration = 0.7f;
	float pauseMaxDuration = 1.3f;
	float comboChance = 0.45f;
};

struct BossVisualTuning
{
	VisualId idle = VisualId::None;
	VisualId walk = VisualId::None;
	VisualId dashTelegraph = VisualId::None;
	VisualId dash = VisualId::None;
	VisualId spitTelegraph = VisualId::None;
	VisualId spit = VisualId::None;
	VisualId jump = VisualId::None;
	VisualId fall = VisualId::None;
	VisualId land = VisualId::None;
	VisualId attackTelegraph = VisualId::None;
	VisualId attack = VisualId::None;
	VisualId recover = VisualId::None;
	VisualId phaseTransition = VisualId::None;
	VisualId death = VisualId::None;
};

struct BossTuning
{
	EnemyTuning base;
	float triggerDistance = 0.f;
	float phaseTransitionThreshold = 0.5f;
	float phaseTransitionDuration = 1.f;
	float landDuration = 0.2f;
	BossPhaseTiming phase1Timing;
	BossPhaseTiming phase2Timing;
	int maxComboLength = 3;
	float recoverBonusPerExtraHit = 0.22f;
	float pauseMoveSpeed = 95.f;
	float dashSpeed = 540.f;
	float chaseDashSpeed = 1080.f;
	float dashDuration = 0.55f;
	float chaseEnterVerticalThreshold = 200.f;
	float chaseEnterHorizontalDistance = 640.f;
	float chaseExitVerticalThreshold = 64.f;
	float chaseExitHorizontalDistance = 120.f;
	float chaseDashOvershoot = 48.f;
	float dropThroughDuration = 0.3f;
	int phase2SpitCount = 3;
	float phase2SpreadRadians = 0.14f;
	float maxLeadTime = 0.45f;
	float leapExtraHeight = 72.f;
	float minLeapSpeed = 560.f;
	float maxLeapSpeed = 1800.f;
	float leapMaxHorizontalSpeed = 1200.f;
	float minSlamFallDistance = 120.f;
	float leapImpactDuration = 0.12f;
	float leapImpactHorizontalMargin = 28.f;
	float leapImpactHeight = 40.f;
	float meleeTriggerRange = 115.f;
	float chaseEnterDelay = 1.f;
	float chaseDashMaxDuration = 1.2f;
	float chaseLeapMaxDuration = 2.5f;
	float minDashRunway = 180.f;
	WeaponSpec dashWeapon;
	WeaponSpec leapWeapon;
	WeaponSpec meleeWeapon;
	WeaponSpec spitWeapon;
	BossVisualTuning visuals;
};

namespace BossConfig
{
	constexpr std::uint32_t DEFAULT_RNG_SEED = 1337u;
	constexpr float MIN_DT_FOR_VELOCITY = 0.0001f;
	constexpr float MIN_GRAVITY = 1.f;
	constexpr float MIN_FLIGHT_TIME = 0.1f;
	constexpr float MIN_PROJECTILE_SPEED = 1.f;
	constexpr int MIN_PHASE2_SPIT_COUNT = 2;
	constexpr int MIN_MAX_HEALTH = 1;
	constexpr float ARENA_EDGE_MARGIN = 8.f;
	constexpr float PAUSE_DURATION_STEP = 0.2f;
	constexpr std::size_t MAX_TRANSITION_CANDIDATES = 3;

	constexpr BossTuning DEFAULT_TUNING = {
		.base = {
			.body = {
				.collisionSize = { 64.f, 112.f },
				.maxHealth = 400,
				.invulnerabilityDuration = 0.2f
			},
			.movement = {
				.maxSpeed = 120.f,
				.acceleration = 1600.f
			},
			.perception = {
				.baseAggroRange = 560.f,
				.verticalAggroTolerance = 260.f,
				.alertRepeatCooldown = 8.f
			},
			.visuals = {
				.idle = VisualId::BossIdle,
				.walk = VisualId::BossWalk,
				.death = VisualId::BossDeath
			},
			.deathDuration = 1.f
		},
		.triggerDistance = 520.f,
		.phaseTransitionThreshold = 0.5f,
		.phaseTransitionDuration = 1.f,
		.landDuration = 0.2f,
		.phase1Timing = {
			.telegraphDuration = 0.48f,
			.comboTelegraphDuration = 0.32f,
			.recoverDuration = 0.55f,
			.pauseMinDuration = 0.70f,
			.pauseMaxDuration = 1.30f,
			.comboChance = 0.45f
		},
		.phase2Timing = {
			.telegraphDuration = 0.34f,
			.comboTelegraphDuration = 0.26f,
			.recoverDuration = 0.36f,
			.pauseMinDuration = 0.48f,
			.pauseMaxDuration = 0.85f,
			.comboChance = 0.65f
		},
		.maxComboLength = 3,
		.recoverBonusPerExtraHit = 0.22f,
		.pauseMoveSpeed = 95.f,
		.dashSpeed = 540.f,
		.chaseDashSpeed = 1080.f,
		.dashDuration = 0.55f,
		.chaseEnterVerticalThreshold = 200.f,
		.chaseEnterHorizontalDistance = 640.f,
		.chaseExitVerticalThreshold = 64.f,
		.chaseExitHorizontalDistance = 120.f,
		.chaseDashOvershoot = 48.f,
		.dropThroughDuration = 0.3f,
		.phase2SpitCount = 3,
		.phase2SpreadRadians = 0.14f,
		.maxLeadTime = 0.45f,
		.leapExtraHeight = 72.f,
		.minLeapSpeed = 560.f,
		.maxLeapSpeed = 1800.f,
		.leapMaxHorizontalSpeed = 1200.f,
		.minSlamFallDistance = 120.f,
		.leapImpactDuration = 0.12f,
		.leapImpactHorizontalMargin = 28.f,
		.leapImpactHeight = 40.f,
		.meleeTriggerRange = 115.f,
		.chaseEnterDelay = 1.f,
		.chaseDashMaxDuration = 1.2f,
		.chaseLeapMaxDuration = 2.5f,
		.minDashRunway = 180.f,
		.dashWeapon = {
			.damage = {
				.amount = 18,
				.knockback = { 340.f, -200.f }
			},
			.visuals = {},
			.audio = {
				.soundEffect = "spear_hit"
			}
		},
		.leapWeapon = {
			.damage = {
				.amount = 20,
				.knockback = { 300.f, -220.f }
			},
			.timing = {
				.duration = 2.5f
			},
			.visuals = {},
			.audio = {
				.soundEffect = "spear_hit"
			}
		},
		.meleeWeapon = {
			.damage = {
				.amount = 16,
				.knockback = { 290.f, -150.f }
			},
			.geometry = {
				.range = 108.f,
				.hitboxSize = { 50.f, 72.f },
				.anchorOffset = { 18.f, 0.f }
			},
			.timing = {
				.cooldown = 0.f,
				.duration = 0.65f,
				.activeStart = 0.22f,
				.activeEnd = 0.48f
			},
			.projectile = {
				.spawnTime = -1.f,
				.speed = 0.f,
				.hitboxSize = { 0.f, 0.f },
				.lifetime = 0.f,
				.visualId = VisualId::None
			},
			.visuals = {},
			.audio = {
				.soundEffect = "spear_hit"
			}
		},
		.spitWeapon = {
			.damage = {
				.amount = 10,
				.knockback = { 170.f, -100.f }
			},
			.geometry = {
				.range = 640.f,
				.hitboxSize = { 0.f, 0.f },
				.anchorOffset = { 24.f, -18.f }
			},
			.timing = {
				.cooldown = 0.f,
				.duration = 0.35f,
				.activeStart = 0.f,
				.activeEnd = 0.f
			},
			.projectile = {
				.spawnTime = -1.f,
				.speed = 420.f,
				.hitboxSize = { 22.f, 22.f },
				.lifetime = 4.f,
				.visualId = VisualId::AcidProjectile
			},
			.visuals = {},
			.audio = {
				.soundEffect = "acid_spit"
			}
		},
		.visuals = {
			.idle = VisualId::BossIdle,
			.walk = VisualId::BossWalk,
			.dashTelegraph = VisualId::BossDashTelegraph,
			.dash = VisualId::BossDash,
			.spitTelegraph = VisualId::BossSpitTelegraph,
			.spit = VisualId::BossSpit,
			.jump = VisualId::BossJump,
			.fall = VisualId::BossFall,
			.land = VisualId::BossLand,
			.attackTelegraph = VisualId::BossAttackTelegraph,
			.attack = VisualId::BossAttack,
			.recover = VisualId::BossRecover,
			.phaseTransition = VisualId::BossPhaseTransition,
			.death = VisualId::BossDeath
		}
	};
}
