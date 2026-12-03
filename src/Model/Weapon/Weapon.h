#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include "Model/Entity/VisualId.h"

class Entity;

struct WeaponModifiers
{
	float damageScale = 1.f;
	float attackSpeedScale = 1.f;
	float rangeScale = 1.f;
	float knockbackScale = 1.f;
};

struct WeaponSpec
{
	struct Damage
	{
		int amount = 0;
		sf::Vector2f knockback = { 0.f, 0.f };
	} damage;

	struct Geometry
	{
		float range = 0.f;
		sf::Vector2f hitboxSize = { 0.f, 0.f };
		sf::Vector2f anchorOffset = { 0.f, 0.f };
	} geometry;

	struct Timing
	{
		float cooldown = 0.5f;
		float duration = 0.3f;
		float activeStart = 0.05f;
		float activeEnd = 0.25f;
	} timing;

	struct Projectile
	{
		float spawnTime = -1.f;
	} projectile;

	struct Visuals
	{
		VisualId idle = VISUAL_NONE;
		VisualId attack = VISUAL_NONE;
	} visuals;

	WeaponModifiers modifiers;
};

struct WeaponState
{
	struct Attack
	{
		float cooldownRemaining = 0.f;
		float elapsed = 0.f;
		bool isActive = false;
	} attack;

	struct Projectile
	{
		bool pending = false;
		bool fired = false;
	} projectile;

	struct HitTracking
	{
		std::uint64_t attackId = 0;
		std::vector<const Entity*> targets;
	} hitTracking;
};

class Weapon
{
private:
	WeaponSpec spec;
	WeaponState state;

public:
	Weapon();
	explicit Weapon(const WeaponSpec& weaponSpec);

	void SetSpec(const WeaponSpec& weaponSpec);
	bool IsEquipped() const;
	bool CanAttack() const;
	bool TryStartAttack();
	void CancelAttack();
	void Update(float dt);

	bool ConsumeProjectileTrigger();
	bool IsAttacking() const;
	bool IsHitboxActive() const;

	std::optional<sf::FloatRect> GetAttackHitbox(
		sf::Vector2f ownerCenter,
		float facingDirection
	) const;
	sf::Vector2f GetVisualPosition(
		sf::Vector2f ownerCenter,
		float facingDirection
	) const;
	VisualId GetCurrentVisualId() const;

	int GetDamage() const;
	float GetAttackRange() const;
	sf::Vector2f GetKnockback() const;
	std::uint64_t GetAttackId() const;

	bool HasHitTarget(const Entity* target) const;
	void MarkTargetHit(const Entity* target);
};
