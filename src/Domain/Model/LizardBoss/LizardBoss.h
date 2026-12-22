#pragma once

#include <cstdint>
#include <random>
#include <vector>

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

class LizardBoss final : public Enemy
{
private:
	BossTuning m_tuning;
	BossPhase m_phase;
	BossState m_bossState;
	BossAttack m_currentAttack;
	BossAttack m_lastAttack;
	float m_stateTimer;
	float m_landTimer;
	float m_leapImpactTimer;
	float m_dropThroughTimer;
	float m_fallStartY;
	float m_pauseWalkDirection;
	float m_dashDirection;
	float m_leapHorizontalSpeed;
	int m_attackCycleIndex;
	int m_comboLength;
	bool m_phaseTransitionDone;
	bool m_hasSpitFired;
	bool m_leapLeftGround;
	bool m_dashHitApplied;
	bool m_leapHitApplied;
	bool m_wasFalling;
	bool m_hasPlayerHistory;
	bool m_isEngaged;
	sf::Vector2f m_lastPlayerPosition;
	std::mt19937 m_rng;

	const BossPhaseTiming& GetActivePhaseTiming() const;
	bool ShouldTriggerPhaseTwo() const;
	bool ShouldEnterChase(const EntityContext& context) const;
	bool ShouldExitChase(const EntityContext& context) const;
	bool IsAttackAllowed(BossAttack attack, const EntityContext& context, BossAttack previousAttack) const;
	std::optional<BossAttack> PickInitialAttack(const EntityContext& context);
	std::optional<BossAttack> PickComboFollowUp(const EntityContext& context);
	void EnterPhaseTransition(EntityContext& context);
	void EnterPause();
	void EnterChase(const EntityContext& context);
	void StartChaseDash(const EntityContext& context);
	void StartChaseLeap(const EntityContext& context);
	void ChooseNextAttack(const EntityContext& context);
	void FinishAttack(const EntityContext& context);
	bool TryStartComboFollowUp(const EntityContext& context);
	void ApplyWeaponForCurrentAttack();
	void StartSelectedAttack(const EntityContext& context);
	void EnterRecover();
	void TriggerLeapLanding(bool keepInChase);
	float ComputeLeapVerticalSpeed(float targetY, float gravity, bool clampSpeed) const;
	float ComputeLeapFlightTime(float verticalSpeed, float targetY, float gravity) const;
	sf::FloatRect BuildLeapImpactHitbox() const;

	void UpdatePause(float dt, const EntityContext& context, float& moveDirection, float& maxSpeed);
	void UpdateTelegraph(float dt, const EntityContext& context);
	void UpdateAttack(float dt, EntityContext& context, float& moveDirection, float& maxSpeed);
	void UpdateChase(float dt, const EntityContext& context, float& moveDirection, float& maxSpeed);
	void UpdateRecover(float dt);
	void UpdatePhaseTransition(float dt);

	void FireAcidVolley(EntityContext& context, float dt);
	void SpawnAcidProjectile(
		EntityContext& context,
		const sf::Vector2f& spawnPos,
		const sf::Vector2f& direction
	) const;
	sf::Vector2f ComputeAimDirection(
		const sf::Vector2f& spawnPos,
		const EntityContext& context,
		float dt,
		bool useLead
	) const;

	void UpdateAI(float dt, EntityContext& context) override;
	void UpdateVisualState() override;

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
	BossState GetBossState() const;
	BossAttack GetCurrentAttack() const;
	int GetComboLength() const;
	float GetStateTimer() const;
	bool IsEngaged() const;
};
