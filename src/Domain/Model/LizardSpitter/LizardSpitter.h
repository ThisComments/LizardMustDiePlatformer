#pragma once

#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Enemy/Enemy.h"
#include "Domain/Model/Weapon/WeaponConfig.h"

class LizardSpitter final : public Enemy
{
private:
	SpitterTuning m_tuning;

	void SpawnAcidProjectile(EntityContext& context);
	void TryRetreat(const EntityContext& context, float& moveDirection, float& maxSpeed);
	void UpdateAI(float dt, EntityContext& context) override;

public:
	LizardSpitter(
		const sf::Vector2f& startPosition,
		float minPatrolX,
		float maxPatrolX,
		const SpitterTuning& tuning = EnemyConfig::SPITTER_TUNING,
		Weapon initialWeapon = WeaponConfig::CreateBlowgun()
	);
};
