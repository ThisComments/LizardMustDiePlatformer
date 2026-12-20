#pragma once

#include <vector>

#include "Domain/Common/Effect.h"

struct ActiveEffect
{
	EffectType type = EffectType::None;
	float value = 0.f;
	float remaining = 0.f;
	float totalDuration = 0.f;
};

struct EffectModifiers
{
	float movementSpeedScale = 1.f;
	float damageScale = 1.f;
};

class ActiveEffects
{
private:
	std::vector<ActiveEffect> m_effects;

public:
	bool Apply(const EffectSpec& spec);
	void Update(float dt);
	void Clear();

	EffectModifiers ComputeModifiers() const;
	const std::vector<ActiveEffect>& GetEffects() const;
};
