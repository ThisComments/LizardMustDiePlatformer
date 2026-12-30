#include "Domain/Model/LizardBoss/LizardBoss.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

#include "Domain/Model/LizardBoss/BossHelpers.h"
#include "Domain/Model/Projectile/ProjectileHelpers.h"
#include "Domain/World/EntityContext.h"
#include "Domain/Model/Map/Map.h"
#include "Domain/Model/Map/TileProperties.h"

namespace
{
	constexpr BossTransitionList PHASE_ONE_INITIAL = {
		{ BossAttack::Dash, BossAttack::Spit, BossAttack::None },
		2
	};

	constexpr BossTransitionList PHASE_TWO_INITIAL = {
		{ BossAttack::Melee, BossAttack::Spit, BossAttack::Leap },
		3
	};

	constexpr BossTransitionList PHASE_ONE_AFTER_DASH = {
		{ BossAttack::Dash, BossAttack::Spit, BossAttack::None },
		2
	};

	constexpr BossTransitionList PHASE_ONE_AFTER_SPIT = {
		{ BossAttack::Dash, BossAttack::None, BossAttack::None },
		1
	};

	constexpr BossTransitionList PHASE_TWO_AFTER_MELEE = {
		{ BossAttack::Spit, BossAttack::Leap, BossAttack::None },
		2
	};

	constexpr BossTransitionList PHASE_TWO_AFTER_LEAP = {
		{ BossAttack::Melee, BossAttack::Spit, BossAttack::None },
		2
	};

	constexpr BossTransitionList PHASE_TWO_AFTER_SPIT = {
		{ BossAttack::Leap, BossAttack::Melee, BossAttack::None },
		2
	};

	constexpr BossTransitionList EMPTY_TRANSITIONS = {
		{ BossAttack::None, BossAttack::None, BossAttack::None },
		0
	};

	constexpr BossTransitionList GetFollowUpTransitions(const BossPhase phase, const BossAttack attack)
	{
		if (phase == BossPhase::First)
		{
			switch (attack)
			{
				case BossAttack::Dash:
					return PHASE_ONE_AFTER_DASH;
				case BossAttack::Spit:
					return PHASE_ONE_AFTER_SPIT;
				case BossAttack::Leap:
				case BossAttack::Melee:
				case BossAttack::None:
					return EMPTY_TRANSITIONS;
			}
		}

		switch (attack)
		{
			case BossAttack::Melee:
				return PHASE_TWO_AFTER_MELEE;
			case BossAttack::Leap:
				return PHASE_TWO_AFTER_LEAP;
			case BossAttack::Spit:
				return PHASE_TWO_AFTER_SPIT;
			case BossAttack::Dash:
			case BossAttack::None:
				return EMPTY_TRANSITIONS;
		}
		return EMPTY_TRANSITIONS;
	}

	constexpr float AIM_PROBE_STEP = 12.f;
	constexpr float TARGET_HALF_WIDTH = 20.f;
	constexpr float TARGET_HALF_HEIGHT = 40.f;

	bool IsFloorTile(const Map& map, const float x, const float y)
	{
		const TileCollisionType type = GetTileProperties(map.GetTile(x, y)).collision.type;
		return type == TileCollisionType::Solid || type == TileCollisionType::OneWay;
	}

	sf::Vector2f ClampPredictedTargetToMap(
		const Map& map,
		const sf::Vector2f& startPos,
		const sf::Vector2f& predictedPos
	)
	{
		sf::Vector2f result = predictedPos;

		const float deltaX = predictedPos.x - startPos.x;
		if (std::abs(deltaX) > AIM_PROBE_STEP)
		{
			const float dirX = deltaX >= 0.f ? 1.f : -1.f;
			const float stepsX = std::abs(deltaX) / AIM_PROBE_STEP;
			for (float i = 1.f; i <= stepsX; i += 1.f)
			{
				const float probeX = startPos.x + dirX * (i * AIM_PROBE_STEP + TARGET_HALF_WIDTH);
				if (map.IsSolid(probeX, startPos.y))
				{
					result.x = probeX - dirX * (TARGET_HALF_WIDTH + AIM_PROBE_STEP);
					break;
				}
			}
		}

		const float deltaY = predictedPos.y - startPos.y;
		if (deltaY > 0.f)
		{
			const float startBottom = startPos.y + TARGET_HALF_HEIGHT;
			const float endBottom = predictedPos.y + TARGET_HALF_HEIGHT;
			for (float probeY = startBottom; probeY <= endBottom; probeY += AIM_PROBE_STEP)
			{
				if (IsFloorTile(map, result.x, probeY))
				{
					result.y = probeY - TARGET_HALF_HEIGHT;
					break;
				}
			}
		}
		else if (deltaY < 0.f)
		{
			const float startTop = startPos.y - TARGET_HALF_HEIGHT;
			const float endTop = predictedPos.y - TARGET_HALF_HEIGHT;
			for (float probeY = startTop; probeY >= endTop; probeY -= AIM_PROBE_STEP)
			{
				if (map.IsSolid(result.x, probeY))
				{
					result.y = probeY + TARGET_HALF_HEIGHT;
					break;
				}
			}
		}

		return result;
	}

	constexpr float DASH_PROBE_STEP = 10.f;
}

bool LizardBoss::IsAttackAllowed(
	const BossAttack attack,
	const EntityContext& context,
	const BossAttack previousAttack
) const
{
	if (attack == BossAttack::None)
	{
		return false;
	}

	if (m_combat.phase == BossPhase::Second && attack == BossAttack::Dash)
	{
		return false;
	}

	if (attack == BossAttack::Melee)
	{
		const float horizontalDistance = std::abs(context.playerPosition.x - m_position.x);
		if (horizontalDistance > m_tuning.meleeTriggerRange)
		{
			return false;
		}
	}

	const bool allowRepeatDash = m_combat.phase == BossPhase::First && attack == BossAttack::Dash;
	if (attack == previousAttack && !allowRepeatDash)
	{
		return false;
	}

	if (attack == BossAttack::Dash)
	{
		const float dir = context.playerPosition.x >= m_position.x ? 1.f : -1.f;
		if (!HasRunwayForDash(context.map, dir, m_tuning.minDashRunway))
		{
			return false;
		}
	}


	return true;
}

bool LizardBoss::HasRunwayForDash(
	const Map& map,
	const float direction,
	const float minDistance
) const
{
	const float dir = direction >= 0.f ? 1.f : -1.f;
	const float footY = m_position.y + m_collisionSize.y / 2.f + DASH_PROBE_STEP;
	const float halfWidth = m_collisionSize.x / 2.f;

	for (float dist = DASH_PROBE_STEP; dist <= minDistance; dist += DASH_PROBE_STEP)
	{
		const float probeX = m_position.x + dir * (halfWidth + dist);
		if (map.IsSolid(probeX, m_position.y))
		{
			return false;
		}

		const TileCollisionType floorType =
			GetTileProperties(map.GetTile(probeX, footY)).collision.type;
		if (floorType != TileCollisionType::Solid && floorType != TileCollisionType::OneWay)
		{
			return false;
		}
	}

	return true;
}

std::optional<BossAttack> LizardBoss::PickAttackFromCandidates(
	const BossTransitionList& candidates,
	const EntityContext& context,
	const BossAttack previousAttack,
	const bool allowFallback
)
{
	std::array<BossAttack, BossConfig::MAX_TRANSITION_CANDIDATES> valid = {};
	std::size_t validCount = 0;

	for (std::size_t i = 0; i < candidates.count; ++i)
	{
		const BossAttack candidate = candidates.attacks[i];
		if (IsAttackAllowed(candidate, context, previousAttack))
		{
			valid[validCount++] = candidate;
		}
	}

	if (validCount == 0 && allowFallback)
	{
		for (std::size_t i = 0; i < candidates.count; ++i)
		{
			const BossAttack candidate = candidates.attacks[i];
			if (IsAttackAllowed(candidate, context, BossAttack::None))
			{
				valid[validCount++] = candidate;
			}
		}
	}

	if (validCount == 0)
	{
		return std::nullopt;
	}

	std::uniform_int_distribution<std::size_t> dist(0, validCount - 1);
	return valid[dist(m_rng)];
}

void LizardBoss::BeginAttackTelegraph(
	const BossAttack attack,
	const float telegraphDuration,
	const bool isComboFollowUp
)
{
	m_combat.currentAttack = attack;
	m_combat.lastAttack = attack;
	m_combat.comboLength = isComboFollowUp ? (m_combat.comboLength + 1) : 1;
	++m_combat.attackCycleIndex;

	ApplyWeaponForCurrentAttack();
	m_combat.state = BossState::Telegraph;
	m_combat.stateTimer = telegraphDuration;
	if (!isComboFollowUp)
	{
		m_leap.impactTimer = 0.f;
		m_velocity.x = 0.f;
	}
	m_enemyState = EnemyState::Idle;
}

void LizardBoss::ChooseNextAttack(const EntityContext& context)
{
	FaceTarget(context.playerPosition);
	if (ShouldEnterChase(context))
	{
		EnterChase(context);
		return;
	}

	const BossTransitionList& candidates = m_combat.phase == BossPhase::First
		? PHASE_ONE_INITIAL
		: PHASE_TWO_INITIAL;
	const std::optional<BossAttack> picked =
		PickAttackFromCandidates(candidates, context, m_combat.lastAttack, true);
	if (!picked)
	{
		EnterPause();
		return;
	}

	BeginAttackTelegraph(*picked, GetActivePhaseTiming().telegraphDuration, false);
}

void LizardBoss::FinishAttack(const EntityContext& context)
{
	m_velocity.x = 0.f;
	m_weapon.CancelAttack();

	if (ShouldEnterChase(context))
	{
		EnterChase(context);
		return;
	}

	if (TryStartComboFollowUp(context))
	{
		return;
	}

	EnterRecover();
}

bool LizardBoss::TryStartComboFollowUp(const EntityContext& context)
{
	if (m_combat.comboLength >= m_tuning.maxComboLength || !context.isPlayerAlive)
	{
		return false;
	}

	const BossPhaseTiming& timing = GetActivePhaseTiming();
	std::uniform_real_distribution<float> rollDist(0.f, 1.f);
	if (rollDist(m_rng) >= timing.comboChance)
	{
		return false;
	}

	const BossTransitionList& candidates =
		GetFollowUpTransitions(m_combat.phase, m_combat.currentAttack);
	const std::optional<BossAttack> nextAttack =
		PickAttackFromCandidates(candidates, context, m_combat.currentAttack, false);
	if (!nextAttack)
	{
		return false;
	}

	FaceTarget(context.playerPosition);
	BeginAttackTelegraph(*nextAttack, timing.comboTelegraphDuration, true);
	return true;
}

void LizardBoss::ApplyWeaponForCurrentAttack()
{
	switch (m_combat.currentAttack)
	{
		case BossAttack::Dash:
			m_weapon.SetSpec(m_tuning.dashWeapon);
			break;
		case BossAttack::Spit:
			m_weapon.SetSpec(m_tuning.spitWeapon);
			break;
		case BossAttack::Leap:
			m_weapon.SetSpec(m_tuning.leapWeapon);
			break;
		case BossAttack::Melee:
			m_weapon.SetSpec(m_tuning.meleeWeapon);
			break;
		case BossAttack::None:
			break;
	}
}

void LizardBoss::StartSelectedAttack(EntityContext& context)
{
	m_combat.state = BossState::Attack;
	m_enemyState = EnemyState::Attack;
	m_combat.hasSpitFired = false;
	m_leap.leftGround = false;
	FaceTarget(context.playerPosition);

	switch (m_combat.currentAttack)
	{
		case BossAttack::Dash:
			m_dash.hitApplied = false;
			m_dash.direction = m_facingDirection;
			m_combat.stateTimer = m_tuning.dashDuration;
			break;

		case BossAttack::Spit:
			m_combat.stateTimer = m_tuning.spitWeapon.timing.duration;
			m_weapon.TryStartAttack();
			break;

		case BossAttack::Leap:
			m_leap.hitApplied = false;
			m_leap.impactTimer = 0.f;
			LaunchLeap(context, true);
			m_combat.stateTimer = m_tuning.leapWeapon.timing.duration;
			break;

		case BossAttack::Melee:
			if (!m_weapon.TryStartAttack())
			{
				FinishAttack(context);
				break;
			}
			m_combat.stateTimer = m_tuning.meleeWeapon.timing.duration;
			context.events.push_back({ WorldEventType::WeaponSound, 0, m_weapon.GetSoundEffect() });
			break;

		case BossAttack::None:
			EnterRecover();
			break;
	}
}

void LizardBoss::EnterRecover()
{
	const int extraHits = std::max(0, m_combat.comboLength - 1);
	const float baseRecover = GetActivePhaseTiming().recoverDuration;
	m_combat.state = BossState::Recover;
	m_combat.stateTimer = baseRecover + static_cast<float>(extraHits) * m_tuning.recoverBonusPerExtraHit;
	m_weapon.CancelAttack();
	m_enemyState = EnemyState::Idle;
}

void LizardBoss::UpdatePause(
	const float dt,
	const EntityContext& context,
	float& moveDirection,
	float& maxSpeed
)
{
	m_combat.stateTimer -= dt;
	if (m_position.x <= m_patrolMinX + BossConfig::ARENA_EDGE_MARGIN)
	{
		m_pauseWalkDirection = 1.f;
	}
	else if (m_position.x >= m_patrolMaxX - BossConfig::ARENA_EDGE_MARGIN)
	{
		m_pauseWalkDirection = -1.f;
	}

	moveDirection = m_pauseWalkDirection;
	maxSpeed = m_tuning.pauseMoveSpeed;
	m_facingDirection = m_pauseWalkDirection;

	if (m_combat.stateTimer <= 0.f && context.isPlayerAlive)
	{
		ChooseNextAttack(context);
	}
}

void LizardBoss::UpdateTelegraph(const float dt, EntityContext& context)
{
	FaceTarget(context.playerPosition);
	m_combat.stateTimer -= dt;
	if (m_combat.stateTimer <= 0.f)
	{
		StartSelectedAttack(context);
	}
}

void LizardBoss::UpdateAttack(
	const float dt,
	EntityContext& context,
	float& moveDirection,
	float& maxSpeed
)
{
	m_combat.stateTimer -= dt;

	switch (m_combat.currentAttack)
	{
		case BossAttack::Dash:
			if (BossHelpers::IsAtArenaEdge(m_position.x, m_patrolMinX, m_patrolMaxX, m_dash.direction))
			{
				FinishAttack(context);
				return;
			}
			m_facingDirection = m_dash.direction;
			m_velocity.x = m_dash.direction * m_tuning.dashSpeed;
			moveDirection = m_dash.direction;
			maxSpeed = m_tuning.dashSpeed;
			if (m_hitWallThisStep || m_combat.stateTimer <= 0.f)
			{
				FinishAttack(context);
			}
			break;

		case BossAttack::Spit:
			if (!m_combat.hasSpitFired)
			{
				FireAcidVolley(context, dt);
				m_combat.hasSpitFired = true;
			}
			if (m_combat.stateTimer <= 0.f)
			{
				FinishAttack(context);
			}
			break;

		case BossAttack::Leap:
			UpdateLeapHorizontalMotion();
			if (m_combat.stateTimer <= 0.f)
			{
				m_leap.hitApplied = false;
				TriggerLeapLanding(false);
				FinishAttack(context);
			}
			break;

		case BossAttack::Melee:
			if (!m_weapon.IsAttacking() || m_combat.stateTimer <= 0.f)
			{
				FinishAttack(context);
			}
			break;

		case BossAttack::None:
			EnterRecover();
			break;
	}
}

void LizardBoss::UpdateRecover(const float dt)
{
	m_leap.landTimer = std::max(0.f, m_leap.landTimer - dt);
	m_leap.impactTimer = std::max(0.f, m_leap.impactTimer - dt);
	m_combat.stateTimer -= dt;
	if (m_combat.stateTimer <= 0.f)
	{
		m_leap.landTimer = 0.f;
		m_leap.impactTimer = 0.f;
		EnterPause();
	}
}

void LizardBoss::FireAcidVolley(EntityContext& context, const float dt)
{
	const sf::Vector2f spawnPos = m_weapon.GetVisualPosition(m_position, m_facingDirection);
	const bool isPhaseTwo = m_combat.phase == BossPhase::Second;
	const sf::Vector2f baseDirection = ComputeAimDirection(spawnPos, context, dt, isPhaseTwo);

	if (!isPhaseTwo)
	{
		ProjectileHelpers::SpawnFromWeapon(context, m_weapon, m_team, spawnPos, baseDirection);
	}
	else
	{
		const int count = std::max(BossConfig::MIN_PHASE2_SPIT_COUNT, m_tuning.phase2SpitCount);
		const float halfSpan = static_cast<float>(count - 1) / 2.f;
		for (int i = 0; i < count; ++i)
		{
			const float angleOffset = (static_cast<float>(i) - halfSpan) * m_tuning.phase2SpreadRadians;
			ProjectileHelpers::SpawnFromWeapon(context, m_weapon, m_team, spawnPos, BossHelpers::RotateVector(baseDirection, angleOffset));
		}
	}

	context.events.push_back({ WorldEventType::WeaponSound, 0, m_tuning.spitWeapon.audio.soundEffect });
}

sf::Vector2f LizardBoss::ComputeAimDirection(
	const sf::Vector2f& spawnPos,
	const EntityContext& context,
	const float dt,
	const bool useLead
) const
{
	sf::Vector2f targetPosition = context.playerPosition;
	if (useLead && m_targetHistory.hasHistory && dt > BossConfig::MIN_DT_FOR_VELOCITY)
	{
		const sf::Vector2f playerVelocity =
			(context.playerPosition - m_targetHistory.lastPlayerPosition) / dt;
		const float distance = std::hypot(
			targetPosition.x - spawnPos.x,
			targetPosition.y - spawnPos.y
		);
		const float projectileSpeed =
			std::max(BossConfig::MIN_PROJECTILE_SPEED, m_tuning.spitWeapon.projectile.speed);
		const float leadTime = std::min(distance / projectileSpeed, m_tuning.maxLeadTime);
		const sf::Vector2f predictedPosition = targetPosition + playerVelocity * leadTime;
		targetPosition = ClampPredictedTargetToMap(context.map, context.playerPosition, predictedPosition);
	}

	return ProjectileHelpers::NormalizeOrFallback(targetPosition - spawnPos, m_facingDirection);
}
