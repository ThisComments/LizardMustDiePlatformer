#pragma once

#include <SFML/System/Vector2.hpp>

#include "Model/Enemy/Enemy.h"
#include "Model/Weapon/WeaponConfig.h"

class LizardSpearman final : public Enemy
{
private:
	SpearmanTuning m_tuning;

	void UpdateAI(float dt, EntityContext& context) override;

public:
	LizardSpearman(
		sf::Vector2f startPosition,
		float minPatrolX,
		float maxPatrolX,
		const SpearmanTuning& tuning = EnemyConfig::SPEARMAN_TUNING,
		Weapon initialWeapon = WeaponConfig::CreateSpear()
	);
};
