#pragma once

#include "Domain/Model/Player/PlayerEffect.h"

struct WorldStats
{
	int score = 0;
	int playerHealth = 0;
	int playerMaxHealth = 0;
	float abilityCooldown = 0.f;
	float dashCooldown = 0.f;
	float elapsedTime = 0.f;
	PlayerEffectType abilityType = PlayerEffectType::Heal;
};
