#pragma once

#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Enemy/Enemy.h"
#include "Domain/Model/Weapon/WeaponConfig.h"

class LizardSpearman final : public Enemy
{
private:
	SpearmanTuning m_tuning;

	void UpdateAI(float dt, EntityContext& context) override;

public:
	LizardSpearman(
		const sf::Vector2f& startPosition,
		float minPatrolX,
		float maxPatrolX,
		const SpearmanTuning& tuning = EnemyConfig::SPEARMAN_TUNING,
		Weapon initialWeapon = WeaponConfig::CreateSpear()
	);
};
