#include "Model/Weapon/Weapon.h"

#include <algorithm>

Weapon::Weapon()
	: 	cooldownTimer(0.f),
		attackTimer(0.f),
		isAttacking(false),
		projectilePending(false),
		projectileFired(false),
		attackId(0)
{
}

Weapon::Weapon(const WeaponSpec& weaponSpec)
	: 	spec(weaponSpec),
		cooldownTimer(0.f),
		attackTimer(0.f),
		isAttacking(false),
		projectilePending(false),
		projectileFired(false),
		attackId(0)
{
}

bool Weapon::IsEquipped() const
{
	return spec.idleVisualId != VISUAL_NONE || spec.attackVisualId != VISUAL_NONE;
}

bool Weapon::CanAttack() const
{
	return IsEquipped() && !isAttacking && cooldownTimer <= 0.f;
}

bool Weapon::TryStartAttack()
{
	if (!CanAttack())
	{
		return false;
	}

	isAttacking = true;
	attackTimer = 0.f;
	cooldownTimer = spec.cooldown;
	projectilePending = false;
	projectileFired = false;
	++attackId;
	hitTargets.clear();
	return true;
}

void Weapon::CancelAttack()
{
	isAttacking = false;
	attackTimer = 0.f;
	projectilePending = false;
	projectileFired = false;
	hitTargets.clear();
}

void Weapon::Update(const float dt)
{
	if (dt <= 0.f)
	{
		return;
	}

	cooldownTimer = std::max(0.f, cooldownTimer - dt);

	if (!isAttacking)
	{
		return;
	}

	attackTimer += dt;

	if (spec.projectileSpawnTime >= 0.f &&
		!projectileFired &&
		attackTimer >= spec.projectileSpawnTime)
	{
		projectileFired = true;
		projectilePending = true;
	}

	if (attackTimer >= spec.attackDuration)
	{
		isAttacking = false;
		attackTimer = 0.f;
		hitTargets.clear();
	}
}

bool Weapon::ConsumeProjectileTrigger()
{
	if (!projectilePending)
	{
		return false;
	}

	projectilePending = false;
	return true;
}

bool Weapon::IsAttacking() const
{
	return isAttacking;
}

bool Weapon::IsHitboxActive() const
{
	return isAttacking &&
		spec.hitboxSize.x > 0.f &&
		spec.hitboxSize.y > 0.f &&
		attackTimer >= spec.activeStartTime &&
		attackTimer <= spec.activeEndTime;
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
	const float left = direction > 0.f ? anchor.x : anchor.x - spec.hitboxSize.x;
	const float top = anchor.y - spec.hitboxSize.y / 2.f;

	return sf::FloatRect({ left, top }, spec.hitboxSize);
}

sf::Vector2f Weapon::GetVisualPosition(
	const sf::Vector2f ownerCenter,
	const float facingDirection
) const
{
	const float direction = facingDirection >= 0.f ? 1.f : -1.f;
	return {
		ownerCenter.x + spec.anchorOffset.x * direction,
		ownerCenter.y + spec.anchorOffset.y
	};
}

VisualId Weapon::GetCurrentVisualId() const
{
	return isAttacking ? spec.attackVisualId : spec.idleVisualId;
}

int Weapon::GetDamage() const
{
	return spec.damage;
}

float Weapon::GetAttackRange() const
{
	return spec.attackRange;
}

sf::Vector2f Weapon::GetKnockback() const
{
	return spec.knockback;
}

std::uint64_t Weapon::GetAttackId() const
{
	return attackId;
}

bool Weapon::HasHitTarget(const Entity* target) const
{
	return std::find(hitTargets.begin(), hitTargets.end(), target) != hitTargets.end();
}

void Weapon::MarkTargetHit(const Entity* target)
{
	if (target != nullptr && !HasHitTarget(target))
	{
		hitTargets.push_back(target);
	}
}
