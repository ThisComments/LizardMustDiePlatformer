#include "Domain/Model/LizardBoss/LizardBoss.h"

#include <algorithm>
#include <cmath>

#include "Domain/Model/LizardBoss/BossHelpers.h"
#include "Domain/World/EntityContext.h"

LizardBoss::LizardBoss(
	const sf::Vector2f& startPosition,
	const float minPatrolX,
	const float maxPatrolX,
	const BossTuning& tuning,
	const std::uint32_t seed
)
	:	Enemy(startPosition, minPatrolX, maxPatrolX, tuning.base, Weapon(tuning.meleeWeapon)),
		m_tuning(tuning),
		m_combat{},
		m_leap{ 0.f, 0.f, 0.f, startPosition.y, 0.f, false, false, false },
		m_dash{},
		m_targetHistory{ startPosition, false },
		m_pauseWalkDirection(1.f),
		m_rng(seed)
{
	m_enemyState = EnemyState::Idle;
}

void LizardBoss::Update(const float dt, EntityContext& context)
{
	const bool wasGrounded = m_environment.isGrounded;
	if (dt > 0.f)
	{
		m_leap.dropThroughTimer = std::max(0.f, m_leap.dropThroughTimer - dt);
		if (m_combat.state != BossState::Recover)
		{
			m_leap.landTimer = std::max(0.f, m_leap.landTimer - dt);
			m_leap.impactTimer = std::max(0.f, m_leap.impactTimer - dt);
		}
	}

	Enemy::Update(dt, context);

	if (!IsAlive() || m_enemyState == EnemyState::Dead)
	{
		ResetCombatFlags(false);
		return;
	}

	if (!m_environment.isGrounded)
	{
		if (IsInActiveAttack(BossAttack::Leap))
		{
			m_leap.leftGround = true;
		}
		if (m_velocity.y > 0.f && !m_leap.wasFalling)
		{
			m_leap.wasFalling = true;
			m_leap.fallStartY = m_position.y;
		}
		return;
	}

	if (!wasGrounded)
	{
		const bool isLeapLanding = IsInActiveAttack(BossAttack::Leap) && m_leap.leftGround;
		const bool isHardFall =
			m_leap.wasFalling && (m_position.y - m_leap.fallStartY) >= m_tuning.minSlamFallDistance;

		if (isLeapLanding)
		{
			m_leap.hitApplied = false;
			TriggerLeapLanding(false);
			EnterRecover();
			UpdateVisualState();
		}
		else if (isHardFall)
		{
			m_leap.hitApplied = false;
			TriggerLeapLanding(m_combat.state == BossState::Chase);
			if (m_combat.state != BossState::Chase)
			{
				EnterRecover();
			}
			UpdateVisualState();
		}
	}

	m_leap.wasFalling = false;
	m_leap.fallStartY = m_position.y;
}

std::optional<sf::FloatRect> LizardBoss::GetAttackHitbox() const
{
	if (!IsAlive() || m_enemyState == EnemyState::Dead)
	{
		return std::nullopt;
	}

	if (IsInActiveAttack(BossAttack::Dash))
	{
		return GetBounds();
	}

	if (m_leap.impactTimer > 0.f && !m_leap.hitApplied)
	{
		return BuildLeapImpactHitbox();
	}

	if (IsInActiveAttack(BossAttack::Leap))
	{
		return std::nullopt;
	}

	return Actor::GetAttackHitbox();
}

bool LizardBoss::HasHitTarget(const Entity* target) const
{
	if (IsInActiveAttack(BossAttack::Dash))
	{
		return m_dash.hitApplied;
	}

	if (m_leap.impactTimer > 0.f)
	{
		return m_leap.hitApplied;
	}

	return Actor::HasHitTarget(target);
}

void LizardBoss::MarkTargetHit(const Entity* target)
{
	if (IsInActiveAttack(BossAttack::Dash))
	{
		m_dash.hitApplied = true;
		return;
	}

	if (m_leap.impactTimer > 0.f)
	{
		m_leap.hitApplied = true;
		return;
	}

	Actor::MarkTargetHit(target);
}

bool LizardBoss::IsDroppingThroughPlatforms() const
{
	return m_leap.dropThroughTimer > 0.f;
}

bool LizardBoss::HandleDeath(std::vector<WorldEvent>& events)
{
	ResetCombatFlags(true);
	if (!Enemy::HandleDeath(events))
	{
		return false;
	}

	events.push_back({ WorldEventType::BossDefeated, 0 });
	return true;
}

BossPhase LizardBoss::GetPhase() const
{
	return m_combat.phase;
}

bool LizardBoss::IsEngaged() const
{
	return m_combat.isEngaged;
}

const BossPhaseTiming& LizardBoss::GetActivePhaseTiming() const
{
	return m_combat.phase == BossPhase::First ? m_tuning.phase1Timing : m_tuning.phase2Timing;
}

bool LizardBoss::IsInActiveAttack(const BossAttack attack) const
{
	return (m_combat.state == BossState::Attack || m_combat.state == BossState::Chase) &&
		m_combat.currentAttack == attack;
}

void LizardBoss::ResetCombatFlags(const bool clearHitFlags)
{
	m_leap.impactTimer = 0.f;
	m_leap.dropThroughTimer = 0.f;
	m_leap.wasFalling = false;
	if (clearHitFlags)
	{
		m_leap.leftGround = false;
		m_dash.hitApplied = false;
		m_leap.hitApplied = false;
	}
}

bool LizardBoss::ShouldTriggerPhaseTwo() const
{
	if (m_combat.phase == BossPhase::Second || !IsAlive())
	{
		return false;
	}

	const float hpRatio = static_cast<float>(m_health) /
		static_cast<float>(std::max(BossConfig::MIN_MAX_HEALTH, m_maxHealth));
	return hpRatio < m_tuning.phaseTransitionThreshold;
}

void LizardBoss::EnterPhaseTransition(EntityContext& context)
{
	m_combat.outOfZoneTimer = 0.f;
	m_combat.isEngaged = true;
	m_combat.phase = BossPhase::Second;
	m_combat.state = BossState::PhaseTransition;
	m_combat.currentAttack = BossAttack::None;
	m_combat.lastAttack = BossAttack::None;
	m_combat.stateTimer = m_tuning.phaseTransitionDuration;
	m_combat.attackCycleIndex = 0;
	m_combat.comboLength = 0;
	m_leap.landTimer = 0.f;
	ResetCombatFlags(true);
	m_velocity.x = 0.f;
	m_weapon.CancelAttack();
	m_invulnerabilityTimer = std::max(m_invulnerabilityTimer, m_tuning.phaseTransitionDuration);
	m_enemyState = EnemyState::Idle;

	context.events.push_back({ WorldEventType::LizardAlert, 0 });
	context.events.push_back({ WorldEventType::BossPhaseChanged, static_cast<int>(BossPhase::Second) });
}

void LizardBoss::UpdatePhaseTransition(const float dt)
{
	m_combat.stateTimer -= dt;
	m_invulnerabilityTimer = std::max(m_invulnerabilityTimer, m_combat.stateTimer);
	if (m_combat.stateTimer <= 0.f)
	{
		EnterPause();
	}
}

void LizardBoss::UpdateAI(const float dt, EntityContext& context)
{
	if (m_combat.state == BossState::Idle && m_health < m_maxHealth)
	{
		m_combat.isEngaged = true;
	}

	if (ShouldTriggerPhaseTwo())
	{
		EnterPhaseTransition(context);
		return;
	}
	UpdateOutOfZoneTimer(dt, context);

	float moveDirection = 0.f;
	float maxSpeed = m_tuning.base.movement.maxSpeed;

	switch (m_combat.state)
	{
		case BossState::Idle:
		{
			const float distance = std::abs(context.playerPosition.x - m_position.x);
			if (context.isPlayerAlive && distance <= m_tuning.triggerDistance)
			{
				m_combat.isEngaged = true;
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

	m_targetHistory.lastPlayerPosition = context.playerPosition;
	m_targetHistory.hasHistory = true;
}

VisualId LizardBoss::SelectTelegraphVisual() const
{
	switch (m_combat.currentAttack)
	{
		case BossAttack::Dash:
			return m_tuning.visuals.dashTelegraph;
		case BossAttack::Spit:
			return m_tuning.visuals.spitTelegraph;
		case BossAttack::Melee:
			return m_tuning.visuals.attackTelegraph;
		case BossAttack::Leap:
		case BossAttack::None:
			return m_tuning.visuals.idle;
	}
	return m_tuning.visuals.idle;
}

VisualId LizardBoss::SelectAttackVisual() const
{
	switch (m_combat.currentAttack)
	{
		case BossAttack::Dash:
			return m_tuning.visuals.dash;
		case BossAttack::Spit:
			return m_tuning.visuals.spit;
		case BossAttack::Leap:
			return BossHelpers::SelectJumpOrFallVisual(m_velocity.y, m_tuning.visuals);
		case BossAttack::Melee:
			return m_tuning.visuals.attack;
		case BossAttack::None:
			return m_tuning.visuals.idle;
	}
	return m_tuning.visuals.idle;
}

VisualId LizardBoss::SelectChaseVisual() const
{
	switch (m_combat.currentAttack)
	{
		case BossAttack::Dash:
			return m_tuning.visuals.dash;
		case BossAttack::Leap:
			return BossHelpers::SelectJumpOrFallVisual(m_velocity.y, m_tuning.visuals);
		case BossAttack::Spit:
		case BossAttack::Melee:
		case BossAttack::None:
			return BossHelpers::SelectMoveVisual(
				m_velocity.x,
				m_tuning.visuals
			);
	}
	return m_tuning.visuals.idle;
}

void LizardBoss::UpdateVisualState()
{
	if (m_enemyState == EnemyState::Dead)
	{
		m_visualId = m_tuning.visuals.death;
		return;
	}

	switch (m_combat.state)
	{
		case BossState::Idle:
			m_visualId = m_tuning.visuals.idle;
			break;

		case BossState::Pause:
			m_visualId = BossHelpers::SelectMoveVisual(
				m_velocity.x,
				m_tuning.visuals
			);
			break;

		case BossState::Telegraph:
			m_visualId = SelectTelegraphVisual();
			break;

		case BossState::Attack:
			m_visualId = SelectAttackVisual();
			break;

		case BossState::Recover:
			m_visualId = m_leap.landTimer > 0.f
				? m_tuning.visuals.land
				: m_tuning.visuals.recover;
			break;

		case BossState::PhaseTransition:
			m_visualId = m_tuning.visuals.phaseTransition;
			break;

		case BossState::Chase:
			m_visualId = SelectChaseVisual();
			break;
	}
}
