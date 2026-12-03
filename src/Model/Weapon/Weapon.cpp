#include "Model/Weapon/Weapon.h"

#include <algorithm>
#include <cmath>
#include <limits>

Weapon::Weapon()
{
}

Weapon::Weapon(const WeaponSpec& weaponSpec)
	: 	spec(weaponSpec)
{
}

void Weapon::SetSpec(const WeaponSpec& weaponSpec)
{
	spec = weaponSpec;
}

bool Weapon::IsEquipped() const
{
	return spec.visuals.idle != VISUAL_NONE || spec.visuals.attack != VISUAL_NONE;
}

bool Weapon::CanAttack() const
{
	return IsEquipped() && !state.attack.isActive && state.attack.cooldownRemaining <= 0.f;
}

bool Weapon::TryStartAttack()
{
	if (!CanAttack())
	{
		return false;
	}

	state.attack.isActive = true;
	state.attack.elapsed = 0.f;
	state.attack.cooldownRemaining = spec.timing.cooldown;
	state.projectile.pending = false;
	state.projectile.fired = false;
	++state.hitTracking.attackId;
	state.hitTracking.targets.clear();
	return true;
}

void Weapon::CancelAttack()
{
	state.attack.isActive = false;
	state.attack.elapsed = 0.f;
	state.projectile.pending = false;
	state.projectile.fired = false;
	state.hitTracking.targets.clear();
}

void Weapon::Update(const float dt)
{
	if (dt <= 0.f)
	{
		return;
	}

	const float scaledDt = dt * spec.modifiers.attackSpeedScale;
	state.attack.cooldownRemaining =
		std::max(0.f, state.attack.cooldownRemaining - scaledDt);

	if (!state.attack.isActive)
	{
		return;
	}

	state.attack.elapsed += scaledDt;

	if (spec.projectile.spawnTime >= 0.f &&
		!state.projectile.fired &&
		state.attack.elapsed >= spec.projectile.spawnTime)
	{
		state.projectile.fired = true;
		state.projectile.pending = true;
	}

	if (state.attack.elapsed >= spec.timing.duration)
	{
		state.attack.isActive = false;
		state.attack.elapsed = 0.f;
		state.hitTracking.targets.clear();
	}
}

bool Weapon::ConsumeProjectileTrigger()
{
	if (!state.projectile.pending)
	{
		return false;
	}

	state.projectile.pending = false;
	return true;
}

bool Weapon::IsAttacking() const
{
	return state.attack.isActive;
}

bool Weapon::IsHitboxActive() const
{
	return state.attack.isActive &&
		spec.geometry.hitboxSize.x > 0.f &&
		spec.geometry.hitboxSize.y > 0.f &&
		state.attack.elapsed >= spec.timing.activeStart &&
		state.attack.elapsed <= spec.timing.activeEnd;
}

std::optional<sf::FloatRect> Weapon::GetAttackHitbox(
	const sf::Vector2f ownerCenter,
	const float facingDirection
) const
{
	if (!IsHitboxActive())
	{
		return std::nullopt;
	}

	const float direction = facingDirection >= 0.f ? 1.f : -1.f;
	const sf::Vector2f anchor = GetVisualPosition(ownerCenter, direction);
	sf::Vector2f hitboxSize = spec.geometry.hitboxSize;
	hitboxSize.x *= spec.modifiers.rangeScale;
	const float left = direction > 0.f ? anchor.x : anchor.x - hitboxSize.x;
	const float top = anchor.y - hitboxSize.y / 2.f;

	return sf::FloatRect({ left, top }, hitboxSize);
}

sf::Vector2f Weapon::GetVisualPosition(
	const sf::Vector2f ownerCenter,
	const float facingDirection
) const
{
	const float direction = facingDirection >= 0.f ? 1.f : -1.f;
	return {
		ownerCenter.x + spec.geometry.anchorOffset.x * direction,
		ownerCenter.y + spec.geometry.anchorOffset.y
	};
}

VisualId Weapon::GetCurrentVisualId() const
{
	return state.attack.isActive ? spec.visuals.attack : spec.visuals.idle;
}

int Weapon::GetDamage() const
{
	const double modifiedDamage = std::round(
		static_cast<double>(spec.damage.amount) * spec.modifiers.damageScale
	);
	return static_cast<int>(std::clamp(
		modifiedDamage,
		0.0,
		static_cast<double>(std::numeric_limits<int>::max())
	));
}

float Weapon::GetAttackRange() const
{
	return spec.geometry.range * spec.modifiers.rangeScale;
}

sf::Vector2f Weapon::GetKnockback() const
{
	return spec.damage.knockback * spec.modifiers.knockbackScale;
}

std::uint64_t Weapon::GetAttackId() const
{
	return state.hitTracking.attackId;
}

bool Weapon::HasHitTarget(const Entity* target) const
{
	return std::find(
		state.hitTracking.targets.begin(),
		state.hitTracking.targets.end(),
		target
	) != state.hitTracking.targets.end();
}

void Weapon::MarkTargetHit(const Entity* target)
{
	if (target != nullptr && !HasHitTarget(target))
	{
		state.hitTracking.targets.push_back(target);
	}
}
