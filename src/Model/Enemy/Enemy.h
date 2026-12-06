#pragma once

#include <vector>

#include <SFML/System/Vector2.hpp>

#include "Model/Actor/Actor.h"
#include "Model/Enemy/EnemyConfig.h"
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
	bool HasLineOfSight(const Map& map, sf::Vector2f targetPosition) const;
	bool HasGroundAhead(const Map& map, float direction) const;
	bool HasPatrolSpan() const;
	void FaceTarget(sf::Vector2f targetPosition);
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
		sf::Vector2f startPosition,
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
