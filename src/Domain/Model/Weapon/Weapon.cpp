#include "Domain/Model/Weapon/Weapon.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace
{
	constexpr int MIN_POSITIVE_DAMAGE = 1;

	bool AreModifiersValid(const WeaponModifiers& modifiers)
	{
		return std::isfinite(modifiers.damageScale) &&
			modifiers.damageScale >= 0.f &&
			std::isfinite(modifiers.attackSpeedScale) &&
			modifiers.attackSpeedScale > 0.f &&
			std::isfinite(modifiers.rangeScale) &&
			modifiers.rangeScale >= 0.f &&
			std::isfinite(modifiers.knockbackScale) &&
			modifiers.knockbackScale >= 0.f;
	}
}

Weapon::Weapon() = default;

Weapon::Weapon(const WeaponSpec& weaponSpec)
	:	m_spec(weaponSpec),
		m_soundEffect(weaponSpec.audio.soundEffect != nullptr ? weaponSpec.audio.soundEffect : "")
{
}

void Weapon::SetSpec(const WeaponSpec& weaponSpec)
{
	m_spec = weaponSpec;
	m_soundEffect = weaponSpec.audio.soundEffect != nullptr ? weaponSpec.audio.soundEffect : "";
	CancelAttack();
	m_state.attack.cooldownRemaining = 0.f;
}

void Weapon::SetModifiers(const WeaponModifiers& attackModifiers)
{
	if (!AreModifiersValid(attackModifiers))
	{
		throw std::invalid_argument("Weapon modifier scales must be finite and valid");
	}

	m_modifiers = attackModifiers;
}

bool Weapon::IsEquipped() const
{
	const bool hasVisuals =
		m_spec.visuals.idle != VisualId::None || m_spec.visuals.attack != VisualId::None;
	const bool hasMeleeHitbox =
		m_spec.geometry.hitboxSize.x > 0.f &&
		m_spec.geometry.hitboxSize.y > 0.f &&
		m_spec.timing.duration > 0.f;
	const bool hasProjectile =
		m_spec.projectile.spawnTime >= 0.f ||
		m_spec.projectile.visualId != VisualId::None;
	return hasVisuals || hasMeleeHitbox || hasProjectile;
}

bool Weapon::CanAttack() const
{
	return IsEquipped() && !m_state.attack.isActive && m_state.attack.cooldownRemaining <= 0.f;
}

bool Weapon::TryStartAttack()
{
	if (!CanAttack())
	{
		return false;
	}

	m_state.attack.isActive = true;
	m_state.attack.elapsed = 0.f;
	m_state.attack.cooldownRemaining = m_spec.timing.cooldown;
	m_state.projectile.pending = false;
	m_state.projectile.fired = false;
	++m_state.hitTracking.attackId;
	m_state.hitTracking.targets.clear();
	return true;
}

void Weapon::CancelAttack()
{
	m_state.attack.isActive = false;
	m_state.attack.elapsed = 0.f;
	m_state.projectile.pending = false;
	m_state.projectile.fired = false;
	m_state.hitTracking.targets.clear();
}

void Weapon::Update(const float dt)
{
	if (dt <= 0.f)
	{
		return;
	}

	const float scaledDt = dt * m_modifiers.attackSpeedScale;
	m_state.attack.cooldownRemaining =
		std::max(0.f, m_state.attack.cooldownRemaining - scaledDt);

	if (!m_state.attack.isActive)
	{
		return;
	}

	m_state.attack.elapsed += scaledDt;

	if (m_spec.projectile.spawnTime >= 0.f &&
		!m_state.projectile.fired &&
		m_state.attack.elapsed >= m_spec.projectile.spawnTime)
	{
		m_state.projectile.fired = true;
		m_state.projectile.pending = true;
	}

	if (m_state.attack.elapsed >= m_spec.timing.duration)
	{
		m_state.attack.isActive = false;
		m_state.attack.elapsed = 0.f;
		m_state.hitTracking.targets.clear();
	}
}

bool Weapon::ConsumeProjectileTrigger()
{
	if (!m_state.projectile.pending)
	{
		return false;
	}

	m_state.projectile.pending = false;
	return true;
}

bool Weapon::IsAttacking() const
{
	return m_state.attack.isActive;
}

bool Weapon::IsHitboxActive() const
{
	return m_state.attack.isActive &&
		m_spec.geometry.hitboxSize.x > 0.f &&
		m_spec.geometry.hitboxSize.y > 0.f &&
		m_state.attack.elapsed >= m_spec.timing.activeStart &&
		m_state.attack.elapsed <= m_spec.timing.activeEnd;
}

std::optional<sf::FloatRect> Weapon::GetGeometryHitbox(
	const sf::Vector2f& ownerCenter,
	const float facingDirection
) const
{
	if (m_spec.geometry.hitboxSize.x <= 0.f || m_spec.geometry.hitboxSize.y <= 0.f)
	{
		return std::nullopt;
	}

	const sf::Vector2f anchor = GetVisualPosition(ownerCenter, facingDirection);
	sf::Vector2f hitboxSize = m_spec.geometry.hitboxSize;
	hitboxSize.x *= m_modifiers.rangeScale;
	const float left = facingDirection > 0.f ? anchor.x : anchor.x - hitboxSize.x;
	const float top = anchor.y - hitboxSize.y / 2.f;

	return sf::FloatRect({ left, top }, hitboxSize);
}

std::optional<sf::FloatRect> Weapon::GetAttackHitbox(
	const sf::Vector2f& ownerCenter,
	const float facingDirection
) const
{
	if (!IsHitboxActive())
	{
		return std::nullopt;
	}

	return GetGeometryHitbox(ownerCenter, facingDirection);
}

sf::Vector2f Weapon::GetVisualPosition(
	const sf::Vector2f& ownerCenter,
	const float facingDirection
) const
{
	return {
		ownerCenter.x + m_spec.geometry.anchorOffset.x * facingDirection,
		ownerCenter.y + m_spec.geometry.anchorOffset.y
	};
}

VisualId Weapon::GetCurrentVisualId() const
{
	return m_state.attack.isActive ? m_spec.visuals.attack : m_spec.visuals.idle;
}

const std::string& Weapon::GetSoundEffect() const
{
	return m_soundEffect;
}

int Weapon::GetDamage() const
{
	if (m_spec.damage.amount <= 0 || m_modifiers.damageScale <= 0.f)
	{
		return 0;
	}

	const double modifiedDamage = std::round(
		static_cast<double>(m_spec.damage.amount) * m_modifiers.damageScale
	);
	return static_cast<int>(std::clamp(
		modifiedDamage,
		static_cast<double>(MIN_POSITIVE_DAMAGE),
		static_cast<double>(std::numeric_limits<int>::max())
	));
}

float Weapon::GetAttackRange() const
{
	return m_spec.geometry.range * m_modifiers.rangeScale;
}

sf::Vector2f Weapon::GetKnockback() const
{
	return m_spec.damage.knockback * m_modifiers.knockbackScale;
}

float Weapon::GetProjectileSpeed() const
{
	return m_spec.projectile.speed;
}

sf::Vector2f Weapon::GetProjectileSize() const
{
	return m_spec.projectile.hitboxSize;
}

float Weapon::GetProjectileLifetime() const
{
	return m_spec.projectile.lifetime;
}

VisualId Weapon::GetProjectileVisualId() const
{
	return m_spec.projectile.visualId;
}

std::uint64_t Weapon::GetAttackId() const
{
	return m_state.hitTracking.attackId;
}

bool Weapon::HasHitTarget(const Entity* target) const
{
	return std::find(
		m_state.hitTracking.targets.begin(),
		m_state.hitTracking.targets.end(),
		target
	) != m_state.hitTracking.targets.end();
}

void Weapon::MarkTargetHit(const Entity* target)
{
	if (target != nullptr && !HasHitTarget(target))
	{
		m_state.hitTracking.targets.push_back(target);
	}
}
