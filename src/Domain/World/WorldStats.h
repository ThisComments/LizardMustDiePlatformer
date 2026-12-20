#pragma once

#include <cstdint>
#include <optional>

#include <SFML/System/Vector2.hpp>

#include "Domain/Common/Effect.h"

struct WorldStats
{
	int score = 0;
	int playerHealth = 0;
	int playerMaxHealth = 0;
	int healPotionCount = 0;
	float abilityCooldown = 0.f;
	float dashCooldown = 0.f;
	float elapsedTime = 0.f;
	EffectType abilityType = EffectType::DamageBoost;
	std::optional<sf::Vector2f> interactPromptPosition;
	bool bossActive = false;
	int bossHealth = 0;
	int bossMaxHealth = 0;
	std::uint8_t bossPhase = 0;
};
