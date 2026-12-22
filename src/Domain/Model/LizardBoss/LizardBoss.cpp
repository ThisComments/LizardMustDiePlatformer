#include "Domain/Model/LizardBoss/LizardBoss.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <memory>

#include "Domain/Model/Projectile/Projectile.h"
#include "Domain/World/EntityContext.h"

namespace
{
	constexpr float MIN_DIRECTION_LENGTH = 0.001f;
	constexpr float MIN_DT_FOR_VELOCITY = 0.0001f;
	constexpr float MIN_GRAVITY = 1.f;
	constexpr float MIN_FLIGHT_TIME = 0.1f;
	constexpr float ARENA_EDGE_MARGIN = 8.f;
	constexpr float PAUSE_DURATION_STEP = 0.2f;
	constexpr std::size_t MAX_TRANSITION_CANDIDATES = 3;

	struct TransitionList
	{
		std::array<BossAttack, MAX_TRANSITION_CANDIDATES> attacks = {};
		std::size_t count = 0;
	};

	constexpr TransitionList PHASE_ONE_INITIAL = {
		{ BossAttack::Dash, BossAttack::Spit, BossAttack::None },
		2
	};

	constexpr TransitionList PHASE_TWO_INITIAL = {
		{ BossAttack::Melee, BossAttack::Spit, BossAttack::Leap },
		3
	};

	constexpr TransitionList PHASE_ONE_AFTER_DASH = {
		{ BossAttack::Dash, BossAttack::Spit, BossAttack::None },
		2
	};

	constexpr TransitionList PHASE_ONE_AFTER_SPIT = {
		{ BossAttack::Dash, BossAttack::None, BossAttack::None },
		1
	};

	constexpr TransitionList PHASE_TWO_AFTER_MELEE = {
		{ BossAttack::Spit, BossAttack::Leap, BossAttack::None },
		2
	};

	constexpr TransitionList PHASE_TWO_AFTER_LEAP = {
		{ BossAttack::Melee, BossAttack::Spit, BossAttack::None },
		2
	};

	constexpr TransitionList PHASE_TWO_AFTER_SPIT = {
		{ BossAttack::Leap, BossAttack::Melee, BossAttack::None },
		2
	};

	constexpr TransitionList EMPTY_TRANSITIONS = {
		{ BossAttack::None, BossAttack::None, BossAttack::None },
		0
	};

	constexpr TransitionList GetFollowUpTransitions(const BossPhase phase, const BossAttack attack)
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

	sf::Vector2f RotateVector(const sf::Vector2f& vector, const float radians)
	{
		const float cosAngle = std::cos(radians);
		const float sinAngle = std::sin(radians);
		return {
			vector.x * cosAngle - vector.y * sinAngle,
			vector.x * sinAngle + vector.y * cosAngle
		};
	}

	sf::Vector2f NormalizeOrFallback(const sf::Vector2f& delta, const float fallbackX)
	{
		const float length = std::hypot(delta.x, delta.y);
		if (length > MIN_DIRECTION_LENGTH)
		{
			return delta / length;
		}
		return { fallbackX >= 0.f ? 1.f : -1.f, 0.f };
	}
}

LizardBoss::LizardBoss(
	const sf::Vector2f& startPosition,
	const float minPatrolX,
	const float maxPatrolX,
	const BossTuning& tuning,
	const std::uint32_t seed
)
	:	Enemy(startPosition, minPatrolX, maxPatrolX, tuning.base, Weapon(tuning.meleeWeapon)),
		m_tuning(tuning),
		m_phase(BossPhase::First),
		m_bossState(BossState::Idle),
		m_currentAttack(BossAttack::None),
		m_lastAttack(BossAttack::None),
		m_stateTimer(0.f),
		m_landTimer(0.f),
		m_leapImpactTimer(0.f),
		m_dropThroughTimer(0.f),
		m_fallStartY(startPosition.y),
		m_pauseWalkDirection(1.f),
		m_dashDirection(1.f),
		m_leapHorizontalSpeed(0.f),
		m_attackCycleIndex(0),
		m_comboLength(0),
		m_phaseTransitionDone(false),
		m_hasSpitFired(false),
		m_leapLeftGround(false),
		m_dashHitApplied(false),
		m_leapHitApplied(false),
		m_wasFalling(false),
		m_hasPlayerHistory(false),
		m_isEngaged(false),
		m_lastPlayerPosition(startPosition),
		m_rng(seed)
{
	m_enemyState = EnemyState::Idle;
}

void LizardBoss::Update(const float dt, EntityContext& context)
{
	const bool wasGrounded = m_environment.isGrounded;
	if (dt > 0.f)
	{
		m_dropThroughTimer = std::max(0.f, m_dropThroughTimer - dt);
		if (m_bossState != BossState::Recover)
		{
			m_landTimer = std::max(0.f, m_landTimer - dt);
			m_leapImpactTimer = std::max(0.f, m_leapImpactTimer - dt);
		}
	}

	Enemy::Update(dt, context);

	if (!IsAlive() || m_enemyState == EnemyState::Dead)
	{
		m_leapImpactTimer = 0.f;
		m_dropThroughTimer = 0.f;
		m_wasFalling = false;
		return;
	}

	if (!m_environment.isGrounded)
	{
		if ((m_bossState == BossState::Attack || m_bossState == BossState::Chase) &&
			m_currentAttack == BossAttack::Leap)
		{
			m_leapLeftGround = true;
		}
		if (m_velocity.y > 0.f && !m_wasFalling)
		{
			m_wasFalling = true;
			m_fallStartY = m_position.y;
		}
		return;
	}

	if (!wasGrounded)
	{
		const bool isLeapLanding =
			(m_bossState == BossState::Attack || m_bossState == BossState::Chase) &&
			m_currentAttack == BossAttack::Leap &&
			m_leapLeftGround;
		const bool isHardFall =
			m_wasFalling && (m_position.y - m_fallStartY) >= m_tuning.minSlamFallDistance;

		if (isLeapLanding)
		{
			m_leapHitApplied = false;
			if (m_bossState == BossState::Chase)
			{
				TriggerLeapLanding(true);
			}
			else
			{
				TriggerLeapLanding(false);
				FinishAttack(context);
			}
			UpdateVisualState();
		}
		else if (isHardFall)
		{
			m_leapHitApplied = false;
			TriggerLeapLanding(m_bossState == BossState::Chase);
			if (m_bossState != BossState::Chase)
			{
				EnterRecover();
			}
			UpdateVisualState();
		}
	}

	m_wasFalling = false;
	m_fallStartY = m_position.y;
}

std::optional<sf::FloatRect> LizardBoss::GetAttackHitbox() const
{
	if (!IsAlive() || m_enemyState == EnemyState::Dead)
	{
		return std::nullopt;
	}

	if ((m_bossState == BossState::Attack || m_bossState == BossState::Chase) &&
		m_currentAttack == BossAttack::Dash)
	{
		return GetBounds();
	}

	if (m_leapImpactTimer > 0.f && !m_leapHitApplied)
	{
		return BuildLeapImpactHitbox();
	}

	if ((m_bossState == BossState::Attack || m_bossState == BossState::Chase) &&
		m_currentAttack == BossAttack::Leap)
	{
		return std::nullopt;
	}

	return Actor::GetAttackHitbox();
}

bool LizardBoss::HasHitTarget(const Entity* target) const
{
	if ((m_bossState == BossState::Attack || m_bossState == BossState::Chase) &&
		m_currentAttack == BossAttack::Dash)
	{
		return m_dashHitApplied;
	}

	if (m_leapImpactTimer > 0.f)
	{
		return m_leapHitApplied;
	}

	return Actor::HasHitTarget(target);
}

void LizardBoss::MarkTargetHit(const Entity* target)
{
	if ((m_bossState == BossState::Attack || m_bossState == BossState::Chase) &&
		m_currentAttack == BossAttack::Dash)
	{
		m_dashHitApplied = true;
		return;
	}

	if (m_leapImpactTimer > 0.f)
	{
		m_leapHitApplied = true;
		return;
	}

	Actor::MarkTargetHit(target);
}

bool LizardBoss::IsDroppingThroughPlatforms() const
{
	return m_dropThroughTimer > 0.f;
}

bool LizardBoss::HandleDeath(std::vector<WorldEvent>& events)
{
	m_leapImpactTimer = 0.f;
	m_dropThroughTimer = 0.f;
	m_wasFalling = false;
	m_leapLeftGround = false;
	m_dashHitApplied = false;
	m_leapHitApplied = false;
	if (!Enemy::HandleDeath(events))
	{
		return false;
	}

	events.push_back({ WorldEventType::BossDefeated, 0 });
	return true;
}

BossPhase LizardBoss::GetPhase() const
{
	return m_phase;
}

BossState LizardBoss::GetBossState() const
{
	return m_bossState;
}

BossAttack LizardBoss::GetCurrentAttack() const
{
	return m_currentAttack;
}

int LizardBoss::GetComboLength() const
{
	return m_comboLength;
}

float LizardBoss::GetStateTimer() const
{
	return m_stateTimer;
}

bool LizardBoss::IsEngaged() const
{
	return m_isEngaged;
}

const BossPhaseTiming& LizardBoss::GetActivePhaseTiming() const
{
	return m_phase == BossPhase::First ? m_tuning.phase1Timing : m_tuning.phase2Timing;
}

bool LizardBoss::ShouldTriggerPhaseTwo() const
{
	if (m_phaseTransitionDone || !IsAlive())
	{
		return false;
	}

	const float hpRatio =
		static_cast<float>(m_health) / static_cast<float>(std::max(1, m_maxHealth));
	return hpRatio < m_tuning.phaseTransitionThreshold;
}

bool LizardBoss::ShouldEnterChase(const EntityContext& context) const
{
	const float horizontalDistance = std::abs(context.playerPosition.x - m_position.x);
	const float verticalDistance = std::abs(context.playerPosition.y - m_position.y);
	return horizontalDistance > m_tuning.chaseEnterHorizontalDistance ||
		verticalDistance > m_tuning.chaseEnterVerticalThreshold;
}

bool LizardBoss::ShouldExitChase(const EntityContext& context) const
{
	const float horizontalDistance = std::abs(context.playerPosition.x - m_position.x);
	const float verticalDistance = std::abs(context.playerPosition.y - m_position.y);
	return horizontalDistance <= m_tuning.chaseExitHorizontalDistance &&
		verticalDistance <= m_tuning.chaseExitVerticalThreshold;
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

	if (m_phase == BossPhase::Second && attack == BossAttack::Dash)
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

	const bool allowRepeatDash = m_phase == BossPhase::First && attack == BossAttack::Dash;
	if (attack == previousAttack && !allowRepeatDash)
	{
		return false;
	}

	return true;
}

std::optional<BossAttack> LizardBoss::PickInitialAttack(const EntityContext& context)
{
	const TransitionList& list = m_phase == BossPhase::First
		? PHASE_ONE_INITIAL
		: PHASE_TWO_INITIAL;

	std::array<BossAttack, MAX_TRANSITION_CANDIDATES> valid = {};
	std::size_t validCount = 0;

	for (std::size_t i = 0; i < list.count; ++i)
	{
		const BossAttack candidate = list.attacks[i];
		if (IsAttackAllowed(candidate, context, m_lastAttack))
		{
			valid[validCount++] = candidate;
		}
	}

	if (validCount == 0)
	{
		for (std::size_t i = 0; i < list.count; ++i)
		{
			const BossAttack candidate = list.attacks[i];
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

std::optional<BossAttack> LizardBoss::PickComboFollowUp(const EntityContext& context)
{
	const TransitionList list = GetFollowUpTransitions(m_phase, m_currentAttack);
	std::array<BossAttack, MAX_TRANSITION_CANDIDATES> valid = {};
	std::size_t validCount = 0;

	for (std::size_t i = 0; i < list.count; ++i)
	{
		const BossAttack candidate = list.attacks[i];
		if (IsAttackAllowed(candidate, context, m_currentAttack))
		{
			valid[validCount++] = candidate;
		}
	}

	if (validCount == 0)
	{
		return std::nullopt;
	}

	std::uniform_int_distribution<std::size_t> dist(0, validCount - 1);
	return valid[dist(m_rng)];
}

void LizardBoss::EnterPhaseTransition(EntityContext& context)
{
	m_isEngaged = true;
	m_phaseTransitionDone = true;
	m_phase = BossPhase::Second;
	m_bossState = BossState::PhaseTransition;
	m_currentAttack = BossAttack::None;
	m_lastAttack = BossAttack::None;
	m_stateTimer = m_tuning.phaseTransitionDuration;
	m_leapImpactTimer = 0.f;
	m_landTimer = 0.f;
	m_dropThroughTimer = 0.f;
	m_wasFalling = false;
	m_leapLeftGround = false;
	m_dashHitApplied = false;
	m_leapHitApplied = false;
	m_attackCycleIndex = 0;
	m_comboLength = 0;
	m_velocity.x = 0.f;
	m_weapon.CancelAttack();
	m_invulnerabilityTimer = std::max(m_invulnerabilityTimer, m_tuning.phaseTransitionDuration);
	m_enemyState = EnemyState::Idle;

	context.events.push_back({ WorldEventType::LizardAlert, 0 });
	context.events.push_back({ WorldEventType::BossPhaseChanged, static_cast<int>(BossPhase::Second) });
}

void LizardBoss::EnterPause()
{
	const BossPhaseTiming& timing = GetActivePhaseTiming();
	m_bossState = BossState::Pause;
	m_currentAttack = BossAttack::None;
	m_comboLength = 0;
	const float span = std::max(0.f, timing.pauseMaxDuration - timing.pauseMinDuration);
	const float offset = span > 0.f
		? std::fmod(static_cast<float>(m_attackCycleIndex) * PAUSE_DURATION_STEP, span)
		: 0.f;
	m_stateTimer = timing.pauseMinDuration + offset;
	m_pauseWalkDirection = m_position.x >= (m_patrolMinX + m_patrolMaxX) / 2.f ? -1.f : 1.f;
	m_enemyState = EnemyState::Patrol;
}

void LizardBoss::EnterChase(const EntityContext& context)
{
	m_bossState = BossState::Chase;
	m_currentAttack = BossAttack::None;
	m_leapLeftGround = false;
	m_dashHitApplied = false;
	m_leapHitApplied = false;
	m_comboLength = 0;
	m_weapon.CancelAttack();
	m_enemyState = EnemyState::Attack;
	FaceTarget(context.playerPosition);
}

void LizardBoss::StartChaseDash(const EntityContext& context)
{
	FaceTarget(context.playerPosition);
	m_currentAttack = BossAttack::Dash;
	m_dashHitApplied = false;
	m_dashDirection = m_facingDirection;
	ApplyWeaponForCurrentAttack();
	m_enemyState = EnemyState::Attack;
}

void LizardBoss::StartChaseLeap(const EntityContext& context)
{
	FaceTarget(context.playerPosition);
	m_currentAttack = BossAttack::Leap;
	m_leapLeftGround = false;
	m_leapHitApplied = false;
	ApplyWeaponForCurrentAttack();
	const float gravity = std::max(MIN_GRAVITY, context.gravity);
	const float verticalSpeed = ComputeLeapVerticalSpeed(context.playerPosition.y, gravity, false);
	const float flightTime = ComputeLeapFlightTime(verticalSpeed, context.playerPosition.y, gravity);
	const float targetX = std::clamp(context.playerPosition.x, m_patrolMinX, m_patrolMaxX);
	m_leapHorizontalSpeed = (targetX - m_position.x) / flightTime;
	m_velocity.y = verticalSpeed;
	m_enemyState = EnemyState::Attack;
}

void LizardBoss::ChooseNextAttack(const EntityContext& context)
{
	FaceTarget(context.playerPosition);
	if (ShouldEnterChase(context))
	{
		EnterChase(context);
		return;
	}

	const std::optional<BossAttack> picked = PickInitialAttack(context);
	if (!picked)
	{
		EnterPause();
		return;
	}

	m_currentAttack = *picked;
	m_lastAttack = *picked;
	m_comboLength = 1;
	++m_attackCycleIndex;

	ApplyWeaponForCurrentAttack();
	m_bossState = BossState::Telegraph;
	m_stateTimer = GetActivePhaseTiming().telegraphDuration;
	m_leapImpactTimer = 0.f;
	m_velocity.x = 0.f;
	m_enemyState = EnemyState::Idle;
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
	if (m_comboLength >= m_tuning.maxComboLength || !context.isPlayerAlive)
	{
		return false;
	}

	const BossPhaseTiming& timing = GetActivePhaseTiming();
	std::uniform_real_distribution<float> rollDist(0.f, 1.f);
	if (rollDist(m_rng) >= timing.comboChance)
	{
		return false;
	}

	const std::optional<BossAttack> nextAttack = PickComboFollowUp(context);
	if (!nextAttack)
	{
		return false;
	}

	FaceTarget(context.playerPosition);
	m_currentAttack = *nextAttack;
	m_lastAttack = *nextAttack;
	++m_comboLength;
	++m_attackCycleIndex;

	ApplyWeaponForCurrentAttack();
	m_bossState = BossState::Telegraph;
	m_stateTimer = timing.comboTelegraphDuration;
	m_enemyState = EnemyState::Idle;
	return true;
}

void LizardBoss::ApplyWeaponForCurrentAttack()
{
	switch (m_currentAttack)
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

void LizardBoss::StartSelectedAttack(const EntityContext& context)
{
	m_bossState = BossState::Attack;
	m_enemyState = EnemyState::Attack;
	m_hasSpitFired = false;
	m_leapLeftGround = false;
	FaceTarget(context.playerPosition);

	switch (m_currentAttack)
	{
		case BossAttack::Dash:
			m_dashHitApplied = false;
			m_dashDirection = m_facingDirection;
			m_stateTimer = m_tuning.dashDuration;
			break;

		case BossAttack::Spit:
			m_stateTimer = m_tuning.spitWeapon.timing.duration;
			m_weapon.TryStartAttack();
			break;

		case BossAttack::Leap:
		{
			m_leapHitApplied = false;
			m_leapImpactTimer = 0.f;
			const float gravity = std::max(MIN_GRAVITY, context.gravity);
			const float verticalSpeed = ComputeLeapVerticalSpeed(context.playerPosition.y, gravity, true);
			const float flightTime = ComputeLeapFlightTime(verticalSpeed, context.playerPosition.y, gravity);
			const float targetX = std::clamp(context.playerPosition.x, m_patrolMinX, m_patrolMaxX);
			m_leapHorizontalSpeed = std::clamp(
				(targetX - m_position.x) / flightTime,
				-m_tuning.leapMaxHorizontalSpeed,
				m_tuning.leapMaxHorizontalSpeed
			);
			m_velocity.y = verticalSpeed;
			m_stateTimer = m_tuning.leapWeapon.timing.duration;
			break;
		}

		case BossAttack::Melee:
			if (!m_weapon.TryStartAttack())
			{
				FinishAttack(context);
				break;
			}
			m_stateTimer = m_tuning.meleeWeapon.timing.duration;
			context.events.push_back({ WorldEventType::WeaponSound, 0, m_weapon.GetSoundEffect() });
			break;

		case BossAttack::None:
			EnterRecover();
			break;
	}
}

void LizardBoss::EnterRecover()
{
	const int extraHits = std::max(0, m_comboLength - 1);
	const float baseRecover = GetActivePhaseTiming().recoverDuration;
	m_bossState = BossState::Recover;
	m_stateTimer = baseRecover + static_cast<float>(extraHits) * m_tuning.recoverBonusPerExtraHit;
	m_weapon.CancelAttack();
	m_enemyState = EnemyState::Idle;
}

void LizardBoss::TriggerLeapLanding(const bool keepInChase)
{
	m_velocity.x = 0.f;
	m_leapImpactTimer = m_tuning.leapImpactDuration;
	m_landTimer = m_tuning.landDuration;
	m_leapLeftGround = false;
	if (keepInChase)
	{
		m_currentAttack = BossAttack::None;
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
		return std::max(MIN_FLIGHT_TIME, (2.f * upwardSpeed) / gravity);
	}
	return std::max(MIN_FLIGHT_TIME, (upwardSpeed + std::sqrt(discriminant)) / gravity);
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

void LizardBoss::UpdatePause(
	const float dt,
	const EntityContext& context,
	float& moveDirection,
	float& maxSpeed
)
{
	m_stateTimer -= dt;
	if (m_position.x <= m_patrolMinX + ARENA_EDGE_MARGIN)
	{
		m_pauseWalkDirection = 1.f;
	}
	else if (m_position.x >= m_patrolMaxX - ARENA_EDGE_MARGIN)
	{
		m_pauseWalkDirection = -1.f;
	}

	moveDirection = m_pauseWalkDirection;
	maxSpeed = m_tuning.pauseMoveSpeed;
	m_facingDirection = m_pauseWalkDirection;

	if (m_stateTimer <= 0.f && context.isPlayerAlive)
	{
		ChooseNextAttack(context);
	}
}

void LizardBoss::UpdateTelegraph(const float dt, const EntityContext& context)
{
	FaceTarget(context.playerPosition);
	m_stateTimer -= dt;
	if (m_stateTimer <= 0.f)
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
	m_stateTimer -= dt;

	switch (m_currentAttack)
	{
		case BossAttack::Dash:
			if ((m_position.x <= m_patrolMinX && m_dashDirection < 0.f) ||
				(m_position.x >= m_patrolMaxX && m_dashDirection > 0.f))
			{
				FinishAttack(context);
				return;
			}
			m_facingDirection = m_dashDirection;
			m_velocity.x = m_dashDirection * m_tuning.dashSpeed;
			moveDirection = m_dashDirection;
			maxSpeed = m_tuning.dashSpeed;
			if (m_hitWallThisStep || m_stateTimer <= 0.f)
			{
				FinishAttack(context);
			}
			break;

		case BossAttack::Spit:
			if (!m_hasSpitFired)
			{
				FireAcidVolley(context, dt);
				m_hasSpitFired = true;
			}
			if (m_stateTimer <= 0.f)
			{
				FinishAttack(context);
			}
			break;

		case BossAttack::Leap:
			if ((m_position.x <= m_patrolMinX && m_leapHorizontalSpeed < 0.f) ||
				(m_position.x >= m_patrolMaxX && m_leapHorizontalSpeed > 0.f))
			{
				m_leapHorizontalSpeed = 0.f;
			}
			m_velocity.x = m_leapHorizontalSpeed;
			if (m_stateTimer <= 0.f)
			{
				m_leapHitApplied = false;
				TriggerLeapLanding(false);
				FinishAttack(context);
			}
			break;

		case BossAttack::Melee:
			if (!m_weapon.IsAttacking() || m_stateTimer <= 0.f)
			{
				FinishAttack(context);
			}
			break;

		case BossAttack::None:
			EnterRecover();
			break;
	}
}

void LizardBoss::UpdateChase(
	const float /*dt*/,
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

	if (m_currentAttack == BossAttack::Leap)
	{
		if ((m_position.x <= m_patrolMinX && m_leapHorizontalSpeed < 0.f) ||
			(m_position.x >= m_patrolMaxX && m_leapHorizontalSpeed > 0.f))
		{
			m_leapHorizontalSpeed = 0.f;
		}
		m_velocity.x = m_leapHorizontalSpeed;
		return;
	}

	if (m_currentAttack == BossAttack::Dash)
	{
		const bool atArenaEdge =
			(m_position.x <= m_patrolMinX && m_dashDirection < 0.f) ||
			(m_position.x >= m_patrolMaxX && m_dashDirection > 0.f);
		const bool passedPlayer =
			(m_position.x - context.playerPosition.x) * m_dashDirection >= m_tuning.chaseDashOvershoot;

		if (atArenaEdge || m_hitWallThisStep || passedPlayer)
		{
			m_velocity.x = 0.f;
			m_currentAttack = BossAttack::None;
			if (ShouldExitChase(context))
			{
				EnterPause();
			}
			return;
		}

		m_facingDirection = m_dashDirection;
		m_velocity.x = m_dashDirection * m_tuning.chaseDashSpeed;
		moveDirection = m_dashDirection;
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

	if (verticalDelta < -m_tuning.chaseExitVerticalThreshold && m_environment.isGrounded)
	{
		StartChaseLeap(context);
		return;
	}

	if (verticalDelta > m_tuning.chaseExitVerticalThreshold)
	{
		m_dropThroughTimer = m_tuning.dropThroughDuration;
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

void LizardBoss::UpdateRecover(const float dt)
{
	m_landTimer = std::max(0.f, m_landTimer - dt);
	m_leapImpactTimer = std::max(0.f, m_leapImpactTimer - dt);
	m_stateTimer -= dt;
	if (m_stateTimer <= 0.f)
	{
		m_landTimer = 0.f;
		m_leapImpactTimer = 0.f;
		EnterPause();
	}
}

void LizardBoss::UpdatePhaseTransition(const float dt)
{
	m_stateTimer -= dt;
	m_invulnerabilityTimer = std::max(m_invulnerabilityTimer, m_stateTimer);
	if (m_stateTimer <= 0.f)
	{
		EnterPause();
	}
}

void LizardBoss::FireAcidVolley(EntityContext& context, const float dt)
{
	const sf::Vector2f spawnPos = m_weapon.GetVisualPosition(m_position, m_facingDirection);
	const bool isPhaseTwo = m_phase == BossPhase::Second;
	const sf::Vector2f baseDirection = ComputeAimDirection(spawnPos, context, dt, isPhaseTwo);

	if (!isPhaseTwo)
	{
		SpawnAcidProjectile(context, spawnPos, baseDirection);
	}
	else
	{
		const int count = std::max(2, m_tuning.phase2SpitCount);
		const float halfSpan = static_cast<float>(count - 1) / 2.f;
		for (int i = 0; i < count; ++i)
		{
			const float angleOffset = (static_cast<float>(i) - halfSpan) * m_tuning.phase2SpreadRadians;
			SpawnAcidProjectile(context, spawnPos, RotateVector(baseDirection, angleOffset));
		}
	}

	context.events.push_back({ WorldEventType::WeaponSound, 0, m_tuning.spitWeapon.audio.soundEffect });
}

void LizardBoss::SpawnAcidProjectile(
	EntityContext& context,
	const sf::Vector2f& spawnPos,
	const sf::Vector2f& direction
) const
{
	const ProjectileSpec projectileSpec = {
		m_tuning.spitWeapon.projectile.hitboxSize,
		m_tuning.spitWeapon.damage.amount,
		m_tuning.spitWeapon.damage.knockback,
		m_tuning.spitWeapon.projectile.lifetime,
		ActorTeam::Enemy,
		m_tuning.spitWeapon.projectile.visualId
	};

	context.spawnQueue.push_back(
		std::make_unique<Projectile>(
			spawnPos,
			direction * m_tuning.spitWeapon.projectile.speed,
			projectileSpec
		)
	);
}

sf::Vector2f LizardBoss::ComputeAimDirection(
	const sf::Vector2f& spawnPos,
	const EntityContext& context,
	const float dt,
	const bool useLead
) const
{
	sf::Vector2f targetPosition = context.playerPosition;
	if (useLead && m_hasPlayerHistory && dt > MIN_DT_FOR_VELOCITY)
	{
		const sf::Vector2f playerVelocity = (context.playerPosition - m_lastPlayerPosition) / dt;
		const float distance = std::hypot(
			targetPosition.x - spawnPos.x,
			targetPosition.y - spawnPos.y
		);
		const float projectileSpeed = std::max(1.f, m_tuning.spitWeapon.projectile.speed);
		const float leadTime = std::min(distance / projectileSpeed, m_tuning.maxLeadTime);
		targetPosition += playerVelocity * leadTime;
	}

	return NormalizeOrFallback(targetPosition - spawnPos, m_facingDirection);
}

void LizardBoss::UpdateAI(const float dt, EntityContext& context)
{
	if (m_bossState == BossState::Idle && m_health < m_maxHealth)
	{
		m_isEngaged = true;
	}

	if (ShouldTriggerPhaseTwo())
	{
		EnterPhaseTransition(context);
	}

	float moveDirection = 0.f;
	float maxSpeed = m_tuning.base.movement.maxSpeed;

	switch (m_bossState)
	{
		case BossState::Idle:
		{
			const float distance = std::abs(context.playerPosition.x - m_position.x);
			if (context.isPlayerAlive && distance <= m_tuning.triggerDistance)
			{
				m_isEngaged = true;
				TryEmitAlert(context);
				if (ShouldEnterChase(context))
				{
					EnterChase(context);
				}
				else
				{
					EnterPause();
				}
			}
			break;
		}

		case BossState::Pause:
			UpdatePause(dt, context, moveDirection, maxSpeed);
			break;

		case BossState::Telegraph:
			UpdateTelegraph(dt, context);
			break;

		case BossState::Attack:
			UpdateAttack(dt, context, moveDirection, maxSpeed);
			break;

		case BossState::Recover:
			UpdateRecover(dt);
			break;

		case BossState::PhaseTransition:
			UpdatePhaseTransition(dt);
			break;

		case BossState::Chase:
			UpdateChase(dt, context, moveDirection, maxSpeed);
			break;
	}

	ApplyMovementPhysics(moveDirection, maxSpeed, dt);
	m_position.x = std::clamp(m_position.x, m_patrolMinX, m_patrolMaxX);

	m_lastPlayerPosition = context.playerPosition;
	m_hasPlayerHistory = true;
}

void LizardBoss::UpdateVisualState()
{
	if (m_enemyState == EnemyState::Dead)
	{
		m_visualId = m_tuning.visuals.death;
		return;
	}

	switch (m_bossState)
	{
		case BossState::Idle:
			m_visualId = m_tuning.visuals.idle;
			break;

		case BossState::Pause:
			m_visualId = std::abs(m_velocity.x) > m_tuning.base.movement.moveAnimationThreshold
				? m_tuning.visuals.walk
				: m_tuning.visuals.idle;
			break;

		case BossState::Telegraph:
			switch (m_currentAttack)
			{
				case BossAttack::Dash:
					m_visualId = m_tuning.visuals.dashTelegraph;
					break;
				case BossAttack::Spit:
					m_visualId = m_tuning.visuals.spitTelegraph;
					break;
				case BossAttack::Melee:
					m_visualId = m_tuning.visuals.attackTelegraph;
					break;
				case BossAttack::Leap:
				case BossAttack::None:
					m_visualId = m_tuning.visuals.idle;
					break;
			}
			break;

		case BossState::Attack:
			switch (m_currentAttack)
			{
				case BossAttack::Dash:
					m_visualId = m_tuning.visuals.dash;
					break;
				case BossAttack::Spit:
					m_visualId = m_tuning.visuals.spit;
					break;
				case BossAttack::Leap:
					m_visualId = m_velocity.y < 0.f
						? m_tuning.visuals.jump
						: m_tuning.visuals.fall;
					break;
				case BossAttack::Melee:
					m_visualId = m_tuning.visuals.attack;
					break;
				case BossAttack::None:
					m_visualId = m_tuning.visuals.idle;
					break;
			}
			break;

		case BossState::Recover:
			m_visualId = m_landTimer > 0.f
				? m_tuning.visuals.land
				: m_tuning.visuals.recover;
			break;

		case BossState::PhaseTransition:
			m_visualId = m_tuning.visuals.phaseTransition;
			break;

		case BossState::Chase:
			switch (m_currentAttack)
			{
				case BossAttack::Dash:
					m_visualId = m_tuning.visuals.dash;
					break;
				case BossAttack::Leap:
					m_visualId = m_velocity.y < 0.f
						? m_tuning.visuals.jump
						: m_tuning.visuals.fall;
					break;
				case BossAttack::Spit:
				case BossAttack::Melee:
				case BossAttack::None:
					m_visualId = std::abs(m_velocity.x) > m_tuning.base.movement.moveAnimationThreshold
						? m_tuning.visuals.walk
						: m_tuning.visuals.idle;
					break;
			}
			break;
	}
}
