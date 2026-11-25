#pragma once

#include <vector>

#include <SFML/System/Vector2.hpp>

#include "Model/Actor/Actor.h"
#include "Model/Map/Map.h"
#include "World/WorldEvent.h"

enum EnemyState
{
	ES_IDLE,
	ES_PATROL,
	ES_CHASE,
	ES_ATTACK,
	ES_DEAD,
};

struct EnemyConfig
{
	sf::Vector2f hitboxSize = { 42.f, 76.f };
	int maxHealth = 60;
	float aggroRange = 320.f;
	float verticalAggroTolerance = 90.f;
	float deathDuration = 0.6f;
	VisualId initialVisualId = VISUAL_NONE;
	WeaponSpec weaponSpec;
};

class Enemy : public Actor
{
protected:
	EnemyState enemyState;
	float patrolMinX;
	float patrolMaxX;
	float patrolDirection;
	float aggroRange;
	float verticalAggroTolerance;
	float deathDuration;
	float deathTimer;
	float alertCooldown;

	bool CanSeePlayer(const EntityContext& context) const;
	bool HasLineOfSight(const Map& map, sf::Vector2f targetPosition) const;
	bool HasGroundAhead(const Map& map, float direction) const;
	void FaceTarget(sf::Vector2f targetPosition);
	void TryEmitAlert(EntityContext& context);
	void UpdatePatrolDirection(const Map& map);
	void OnLiquidDamage(int amount, EntityContext& context) override;

	virtual void UpdateAI(float dt, EntityContext& context) = 0;
	virtual void UpdateVisualState() = 0;
	virtual WorldEventType GetAlertEventType() const = 0;
	virtual WorldEventType GetDeathEventType() const = 0;

public:
	Enemy(
		sf::Vector2f startPosition,
		float minPatrolX,
		float maxPatrolX,
		const EnemyConfig& config
	);

	void Update(float dt, EntityContext& context) override;
	bool IsPendingRemoval() const override;
	bool IsHurtboxActive() const override;

	bool HandleDeath(std::vector<WorldEvent>& events);
	EnemyState GetEnemyState() const;
};
