#pragma once

#include <cstdint>
#include <vector>

#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Actor/Actor.h"
#include "Domain/Model/Enemy/EnemyConfig.h"
#include "Domain/Model/Map/Map.h"
#include "Domain/World/WorldEvent.h"

enum class EnemyState : std::uint8_t
{
	Idle = 0,
	Patrol,
	Chase,
	Attack,
	Dead,
};

class Enemy : public Actor
{
protected:
	EnemyTuning enemyTuning;
	EnemyState enemyState;
	float patrolMinX;
	float patrolMaxX;
	float patrolDirection;
	float deathTimer;
	float alertCooldown;

	bool CanSeePlayer(const EntityContext& context) const;
	bool HasLineOfSight(const Map& map, const sf::Vector2f& targetPosition) const;
	bool HasGroundAhead(const Map& map, float direction) const;
	bool HasPatrolSpan() const;
	void FaceTarget(const sf::Vector2f& targetPosition);
	void TryEmitAlert(EntityContext& context);
	void UpdatePatrolDirection(const Map& map);
	void ApplyMovementPhysics(float moveDirection, float maxSpeed, float dt);
	void OnTileDamage(int amount, EntityContext& context) override;

	virtual void UpdateAI(float dt, EntityContext& context) = 0;
	virtual void UpdateVisualState();
	virtual WorldEventType GetAlertEventType() const;
	virtual WorldEventType GetDeathEventType() const;

public:
	Enemy(
		const sf::Vector2f& startPosition,
		float minPatrolX,
		float maxPatrolX,
		const EnemyTuning& tuning,
		Weapon initialWeapon
	);

	void Update(float dt, EntityContext& context) override;
	bool IsPendingRemoval() const override;
	bool IsHurtboxActive() const override;

	bool HandleDeath(std::vector<WorldEvent>& events);
	EnemyState GetEnemyState() const;
};
