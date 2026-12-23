#include "Domain/Common/ActiveEffects.h"

#include <algorithm>
#include <cmath>

namespace
{
	constexpr float VALUE_EPSILON = 0.0001f;
	constexpr float WEAKER_EFFECT_DURATION_FACTOR = 0.5f;

	bool IsTimedEffect(const EffectType type)
	{
		switch (type)
		{
			case EffectType::SpeedBoost:
			case EffectType::DamageBoost:
				return true;

			case EffectType::Score:
			case EffectType::None:
			case EffectType::Heal:
				return false;
		}

		return false;
	}

	void MergeIntoActive(ActiveEffect& active, const EffectSpec& incoming)
	{
		if (std::abs(incoming.value - active.value) <= VALUE_EPSILON)
		{
			active.remaining = std::max(active.remaining, incoming.duration);
			active.totalDuration = std::max(active.totalDuration, active.remaining);
			return;
		}

		if (incoming.value > active.value)
		{
			active.value = incoming.value;
			active.remaining = std::max(active.remaining, incoming.duration);
			active.totalDuration = std::max(active.totalDuration, active.remaining);
			return;
		}

		active.remaining += incoming.duration * WEAKER_EFFECT_DURATION_FACTOR;
		active.totalDuration = std::max(active.totalDuration, active.remaining);
	}
}

bool ActiveEffects::Apply(const EffectSpec& spec)
{
	if (!IsTimedEffect(spec.type) ||
		!std::isfinite(spec.value) ||
		!std::isfinite(spec.duration) ||
		spec.value <= 0.f ||
		spec.duration <= 0.f)
	{
		return false;
	}

	for (ActiveEffect& active : m_effects)
	{
		if (active.type == spec.type)
		{
			MergeIntoActive(active, spec);
			return true;
		}
	}

	m_effects.push_back({ spec.type, spec.value, spec.duration, spec.duration });
	return true;
}

void ActiveEffects::Update(const float dt)
{
	if (dt <= 0.f)
	{
		return;
	}

	for (ActiveEffect& active : m_effects)
	{
		active.remaining = std::max(0.f, active.remaining - dt);
	}

	m_effects.erase(
		std::remove_if(
			m_effects.begin(),
			m_effects.end(),
			[](const ActiveEffect& active)
			{
				return active.remaining <= 0.f;
			}
		),
		m_effects.end()
	);
}

void ActiveEffects::Clear()
{
	m_effects.clear();
}

EffectModifiers ActiveEffects::ComputeModifiers() const
{
	EffectModifiers modifiers{ 1.f, 1.f };

	for (const ActiveEffect& active : m_effects)
	{
		switch (active.type)
		{
			case EffectType::SpeedBoost:
				modifiers.movementSpeedScale *= active.value;
				break;

			case EffectType::DamageBoost:
				modifiers.damageScale *= active.value;
				break;

			case EffectType::Score:
			case EffectType::None:
			case EffectType::Heal:
				break;
		}
	}

	return modifiers;
}

const std::vector<ActiveEffect>& ActiveEffects::GetEffects() const
{
	return m_effects;
}

