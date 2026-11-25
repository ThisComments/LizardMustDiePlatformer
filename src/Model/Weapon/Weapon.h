#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include "Model/Entity/VisualId.h"

class Entity;

struct WeaponSpec
{
	int damage = 0;
	float attackRange = 0.f;
	sf::Vector2f hitboxSize = { 0.f, 0.f };
	sf::Vector2f anchorOffset = { 0.f, 0.f };
	sf::Vector2f knockback = { 0.f, 0.f };
	float cooldown = 0.5f;
	float attackDuration = 0.3f;
	float activeStartTime = 0.05f;
	float activeEndTime = 0.25f;
	float projectileSpawnTime = -1.f;
	VisualId idleVisualId = VISUAL_NONE;
	VisualId attackVisualId = VISUAL_NONE;
};

class Weapon
{
private:
	WeaponSpec spec;
	float cooldownTimer;
	float attackTimer;
	bool isAttacking;
	bool projectilePending;
	bool projectileFired;
	std::uint64_t attackId;
	std::vector<const Entity*> hitTargets;

public:
	Weapon();
	explicit Weapon(const WeaponSpec& weaponSpec);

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
