#include "Domain/Model/LizardBoss/LizardBoss.h"

#include <algorithm>
#include <cmath>

#include "Domain/Model/LizardBoss/BossHelpers.h"
#include "Domain/World/EntityContext.h"

bool LizardBoss::ShouldEnterChase(const EntityContext& context) const
{
	return IsPlayerOutsideNormalBattleZone(context) &&
		m_combat.outOfZoneTimer >= m_tuning.chaseEnterDelay;
}

bool LizardBoss::IsPlayerOutsideNormalBattleZone(const EntityContext& context) const
{
	if (!context.isPlayerAlive)
	{
		return false;
	}

	const float horizontalDistance = std::abs(context.playerPosition.x - m_position.x);
	if (horizontalDistance > m_tuning.chaseEnterHorizontalDistance)
	{
		return true;
	}

	if (!context.isPlayerGrounded)
	{
		return false;
	}

	const float verticalDelta = context.playerPosition.y - m_position.y;
	const bool playerAbove = verticalDelta < -m_tuning.chaseExitVerticalThreshold;
	const bool playerFarBelow = verticalDelta > m_tuning.chaseEnterVerticalThreshold;
	return playerAbove || playerFarBelow;
}

void LizardBoss::UpdateOutOfZoneTimer(const float dt, const EntityContext& context)
{
	if (m_combat.state == BossState::Idle ||
		m_combat.state == BossState::PhaseTransition ||
		m_combat.state == BossState::Chase)
	{
		m_combat.outOfZoneTimer = 0.f;
		return;
	}

	if (IsPlayerOutsideNormalBattleZone(context))
	{
		m_combat.outOfZoneTimer += dt;
		return;
	}

	m_combat.outOfZoneTimer = 0.f;
}

bool LizardBoss::ShouldExitChase(const EntityContext& context) const
{
	const float horizontalDistance = std::abs(context.playerPosition.x - m_position.x);
	const float verticalDistance = std::abs(context.playerPosition.y - m_position.y);
	return horizontalDistance <= m_tuning.chaseExitHorizontalDistance &&
		verticalDistance <= m_tuning.chaseExitVerticalThreshold;
}

void LizardBoss::EnterPause()
{
	const BossPhaseTiming& timing = GetActivePhaseTiming();
	m_combat.state = BossState::Pause;
	m_combat.currentAttack = BossAttack::None;
	m_combat.comboLength = 0;
	const float span = std::max(0.f, timing.pauseMaxDuration - timing.pauseMinDuration);
	const float offset = span > 0.f
		? std::fmod(
			static_cast<float>(m_combat.attackCycleIndex) * BossConfig::PAUSE_DURATION_STEP,
			span
		)
		: 0.f;
	m_combat.stateTimer = timing.pauseMinDuration + offset;
	m_pauseWalkDirection = m_position.x >= (m_patrolMinX + m_patrolMaxX) / 2.f ? -1.f : 1.f;
	m_enemyState = EnemyState::Patrol;
}

void LizardBoss::EnterChase(const EntityContext& context)
{
	m_combat.outOfZoneTimer = 0.f;
	m_combat.state = BossState::Chase;
	m_combat.currentAttack = BossAttack::None;
	m_leap.leftGround = false;
	m_dash.hitApplied = false;
	m_leap.hitApplied = false;
	m_combat.comboLength = 0;
	m_weapon.CancelAttack();
	m_enemyState = EnemyState::Attack;
	FaceTarget(context.playerPosition);
}

void LizardBoss::StartChaseDash(const EntityContext& context)
{
	m_combat.stateTimer = m_tuning.chaseDashMaxDuration;
	FaceTarget(context.playerPosition);
	m_combat.currentAttack = BossAttack::Dash;
	m_dash.hitApplied = false;
	m_dash.direction = m_facingDirection;
	ApplyWeaponForCurrentAttack();
	m_enemyState = EnemyState::Attack;
}

void LizardBoss::StartChaseLeap(const EntityContext& context)
{
	m_combat.stateTimer = m_tuning.chaseLeapMaxDuration;
	FaceTarget(context.playerPosition);
	m_combat.currentAttack = BossAttack::Leap;
	m_leap.leftGround = false;
	m_leap.hitApplied = false;
	ApplyWeaponForCurrentAttack();
	LaunchLeap(context, false);
	m_enemyState = EnemyState::Attack;
}

void LizardBoss::LaunchLeap(const EntityContext& context, const bool clampSpeeds)
{
	const float gravity = std::max(BossConfig::MIN_GRAVITY, context.gravity);
	const float verticalSpeed =
		ComputeLeapVerticalSpeed(context.playerPosition.y, gravity, clampSpeeds);
	const float flightTime =
		ComputeLeapFlightTime(verticalSpeed, context.playerPosition.y, gravity);
	const float targetX = std::clamp(context.playerPosition.x, m_patrolMinX, m_patrolMaxX);
	const float rawHorizontalSpeed = (targetX - m_position.x) / flightTime;
	m_leap.horizontalSpeed = clampSpeeds
		? std::clamp(
			rawHorizontalSpeed,
			-m_tuning.leapMaxHorizontalSpeed,
			m_tuning.leapMaxHorizontalSpeed
		)
		: rawHorizontalSpeed;
	m_velocity.y = verticalSpeed;
}

void LizardBoss::UpdateLeapHorizontalMotion()
{
	if (BossHelpers::IsAtArenaEdge(
		m_position.x,
		m_patrolMinX,
		m_patrolMaxX,
		m_leap.horizontalSpeed
	))
	{
		m_leap.horizontalSpeed = 0.f;
	}
	m_velocity.x = m_leap.horizontalSpeed;
}

void LizardBoss::UpdateChase(
	const float dt,
	const EntityContext& context,
	float& moveDirection,
	float& maxSpeed
)
{
	if (!context.isPlayerAlive)
	{
		EnterPause();
		return;
	}

	if (m_combat.currentAttack == BossAttack::Leap)
	{
		m_combat.stateTimer -= dt;
		UpdateLeapHorizontalMotion();
		if (m_combat.stateTimer <= 0.f)
		{
			m_leap.hitApplied = false;
			TriggerLeapLanding(false);
			EnterPause();
		}
		return;
	}

	if (m_combat.currentAttack == BossAttack::Dash)
	{
		m_combat.stateTimer -= dt;
		const bool atArenaEdge =
			BossHelpers::IsAtArenaEdge(m_position.x, m_patrolMinX, m_patrolMaxX, m_dash.direction);
		const bool passedPlayer =
			(m_position.x - context.playerPosition.x) * m_dash.direction >=
			m_tuning.chaseDashOvershoot;

		if (atArenaEdge || m_hitWallThisStep || passedPlayer || m_combat.stateTimer <= 0.f)
		{
			m_velocity.x = 0.f;
			EnterPause();
			return;
		}

		m_facingDirection = m_dash.direction;
		m_velocity.x = m_dash.direction * m_tuning.chaseDashSpeed;
		moveDirection = m_dash.direction;
		maxSpeed = m_tuning.chaseDashSpeed;
		return;
	}

	if (ShouldExitChase(context) && m_environment.isGrounded)
	{
		EnterPause();
		return;
	}

	const float horizontalDistance = std::abs(context.playerPosition.x - m_position.x);
	const float verticalDelta = context.playerPosition.y - m_position.y;

	if (verticalDelta < -m_tuning.chaseExitVerticalThreshold &&
		context.isPlayerGrounded &&
		m_environment.isGrounded)
	{
		StartChaseLeap(context);
		return;
	}

	if (verticalDelta > m_tuning.chaseExitVerticalThreshold && context.isPlayerGrounded)
	{
		m_leap.dropThroughTimer = m_tuning.dropThroughDuration;
		FaceTarget(context.playerPosition);
		moveDirection = m_facingDirection;
		maxSpeed = m_tuning.base.movement.maxSpeed;
		return;
	}

	if (horizontalDistance > m_tuning.chaseExitHorizontalDistance && m_environment.isGrounded)
	{
		StartChaseDash(context);
		return;
	}

	FaceTarget(context.playerPosition);
	moveDirection = m_facingDirection;
	maxSpeed = m_tuning.base.movement.maxSpeed;
}

void LizardBoss::TriggerLeapLanding(const bool keepInChase)
{
	m_velocity.x = 0.f;
	m_leap.impactTimer = m_tuning.leapImpactDuration;
	m_leap.landTimer = m_tuning.landDuration;
	m_leap.leftGround = false;
	if (keepInChase)
	{
		m_combat.currentAttack = BossAttack::None;
	}
}

float LizardBoss::ComputeLeapVerticalSpeed(
	const float targetY,
	const float gravity,
	const bool clampSpeed
) const
{
	const float heightAbove = std::max(0.f, m_position.y - targetY);
	const float requiredApex = heightAbove + m_tuning.leapExtraHeight;
	const float rawSpeed = std::sqrt(2.f * gravity * requiredApex);
	const float finalSpeed = clampSpeed
		? std::clamp(rawSpeed, m_tuning.minLeapSpeed, m_tuning.maxLeapSpeed)
		: std::max(rawSpeed, m_tuning.minLeapSpeed);
	return -finalSpeed;
}

float LizardBoss::ComputeLeapFlightTime(
	const float verticalSpeed,
	const float targetY,
	const float gravity
) const
{
	const float upwardSpeed = -verticalSpeed;
	const float heightAbove = std::max(0.f, m_position.y - targetY);
	const float discriminant = upwardSpeed * upwardSpeed - 2.f * gravity * heightAbove;
	if (discriminant <= 0.f)
	{
		return std::max(BossConfig::MIN_FLIGHT_TIME, (2.f * upwardSpeed) / gravity);
	}
	return std::max(BossConfig::MIN_FLIGHT_TIME, (upwardSpeed + std::sqrt(discriminant)) / gravity);
}

sf::FloatRect LizardBoss::BuildLeapImpactHitbox() const
{
	const sf::FloatRect bodyBounds = GetBounds();
	const float margin = m_tuning.leapImpactHorizontalMargin;
	const float impactWidth = bodyBounds.size.x + margin * 2.f;
	const float impactHeight = m_tuning.leapImpactHeight;
	const float impactLeft = bodyBounds.position.x - margin;
	const float impactTop = bodyBounds.position.y + bodyBounds.size.y - impactHeight;
	return sf::FloatRect({ impactLeft, impactTop }, { impactWidth, impactHeight });
}
