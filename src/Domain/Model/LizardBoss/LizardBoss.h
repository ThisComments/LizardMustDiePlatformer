#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <random>
#include <vector>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Enemy/Enemy.h"
#include "Domain/Model/LizardBoss/BossConfig.h"

enum class BossPhase : std::uint8_t
{
	First = 0,
	Second,
};

enum class BossState : std::uint8_t
{
	Idle = 0,
	Pause,
	Telegraph,
	Attack,
	Recover,
	PhaseTransition,
	Chase,
};

enum class BossAttack : std::uint8_t
{
	None = 0,
	Dash,
	Spit,
	Leap,
	Melee,
};

struct BossTransitionList
{
	std::array<BossAttack, BossConfig::MAX_TRANSITION_CANDIDATES> attacks = {};
	std::size_t count = 0;
};

class LizardBoss final : public Enemy
{
private:
	struct CombatState
	{
		BossPhase phase = BossPhase::First;
		BossState state = BossState::Idle;
		BossAttack currentAttack = BossAttack::None;
		BossAttack lastAttack = BossAttack::None;
		float stateTimer = 0.f;
		int attackCycleIndex = 0;
		int comboLength = 0;
		bool isEngaged = false;
		bool hasSpitFired = false;
		float outOfZoneTimer = 0.f;
	};

	struct LeapState
	{
		float impactTimer = 0.f;
		float landTimer = 0.f;
		float dropThroughTimer = 0.f;
		float fallStartY = 0.f;
		float horizontalSpeed = 0.f;
		bool leftGround = false;
		bool wasFalling = false;
		bool hitApplied = false;
	};

	struct DashState
	{
		float direction = 1.f;
		bool hitApplied = false;
	};

	struct TargetHistory
	{
		sf::Vector2f lastPlayerPosition = { 0.f, 0.f };
		bool hasHistory = false;
	};

	BossTuning m_tuning;
	CombatState m_combat;
	LeapState m_leap;
	DashState m_dash;
	TargetHistory m_targetHistory;
	float m_pauseWalkDirection;
	std::mt19937 m_rng;

	const BossPhaseTiming& GetActivePhaseTiming() const;
	bool IsInActiveAttack(BossAttack attack) const;
	void ResetCombatFlags(bool clearHitFlags);
	bool ShouldTriggerPhaseTwo() const;
	void EnterPhaseTransition(EntityContext& context);
	void UpdatePhaseTransition(float dt);

	bool ShouldEnterChase(const EntityContext& context) const;
	bool ShouldExitChase(const EntityContext& context) const;
	void EnterPause();
	void EnterChase(const EntityContext& context);
	void StartChaseDash(const EntityContext& context);
	void StartChaseLeap(const EntityContext& context);
	void UpdateChase(float dt, const EntityContext& context, float& moveDirection, float& maxSpeed);
	void LaunchLeap(const EntityContext& context, bool clampSpeeds);
	void UpdateLeapHorizontalMotion();
	void TriggerLeapLanding(bool keepInChase);
	float ComputeLeapVerticalSpeed(float targetY, float gravity, bool clampSpeed) const;
	float ComputeLeapFlightTime(float verticalSpeed, float targetY, float gravity) const;
	sf::FloatRect BuildLeapImpactHitbox() const;

	bool IsAttackAllowed(BossAttack attack, const EntityContext& context, BossAttack previousAttack) const;
	std::optional<BossAttack> PickAttackFromCandidates(
		const BossTransitionList& candidates,
		const EntityContext& context,
		BossAttack previousAttack,
		bool allowFallback
	);
	void BeginAttackTelegraph(BossAttack attack, float telegraphDuration, bool isComboFollowUp);
	void ChooseNextAttack(const EntityContext& context);
	void FinishAttack(const EntityContext& context);
	bool TryStartComboFollowUp(const EntityContext& context);
	void ApplyWeaponForCurrentAttack();
	void StartSelectedAttack(EntityContext& context);
	void EnterRecover();

	void UpdatePause(float dt, const EntityContext& context, float& moveDirection, float& maxSpeed);
	void UpdateTelegraph(float dt, EntityContext& context);
	void UpdateAttack(float dt, EntityContext& context, float& moveDirection, float& maxSpeed);
	void UpdateRecover(float dt);

	void FireAcidVolley(EntityContext& context, float dt);
	sf::Vector2f ComputeAimDirection(
		const sf::Vector2f& spawnPos,
		const EntityContext& context,
		float dt,
		bool useLead
	) const;

	VisualId SelectTelegraphVisual() const;
	VisualId SelectAttackVisual() const;
	VisualId SelectChaseVisual() const;
	bool IsPlayerOutsideNormalBattleZone(const EntityContext& context) const;
	void UpdateOutOfZoneTimer(float dt, const EntityContext& context);

	void UpdateAI(float dt, EntityContext& context) override;
	void UpdateVisualState() override;
	bool HasRunwayForDash(
		const Map& map,
		const float direction,
		const float minDistance
	) const;

public:
	LizardBoss(
		const sf::Vector2f& startPosition,
		float minPatrolX,
		float maxPatrolX,
		const BossTuning& tuning = BossConfig::DEFAULT_TUNING,
		std::uint32_t seed = BossConfig::DEFAULT_RNG_SEED
	);

	void Update(float dt, EntityContext& context) override;
	std::optional<sf::FloatRect> GetAttackHitbox() const override;
	bool HasHitTarget(const Entity* target) const override;
	void MarkTargetHit(const Entity* target) override;
	bool IsDroppingThroughPlatforms() const override;
	bool HandleDeath(std::vector<WorldEvent>& events) override;

	BossPhase GetPhase() const;
	bool IsEngaged() const;
};
