#pragma once

#include <SFML/System/Vector2.hpp>

#include "Model/Enemy/Enemy.h"

class LizardSpearman final : public Enemy
{
private:
	void UpdateAI(float dt, EntityContext& context) override;
	void UpdateVisualState() override;
	WorldEventType GetAlertEventType() const override;
	WorldEventType GetDeathEventType() const override;

public:
	LizardSpearman(sf::Vector2f startPosition, float minPatrolX, float maxPatrolX);

	static float GetCollisionHeight();
};
