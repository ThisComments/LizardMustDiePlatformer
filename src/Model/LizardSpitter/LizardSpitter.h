#pragma once

#include <SFML/System/Vector2.hpp>

#include "Model/Enemy/Enemy.h"

class LizardSpitter final : public Enemy
{
private:
	void SpawnAcidProjectile(EntityContext& context);

	void UpdateAI(float dt, EntityContext& context) override;
	void UpdateVisualState() override;
	WorldEventType GetAlertEventType() const override;
	WorldEventType GetDeathEventType() const override;

public:
	LizardSpitter(sf::Vector2f startPosition, float minPatrolX, float maxPatrolX);

	static float GetCollisionHeight();
};
