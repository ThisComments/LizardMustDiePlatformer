#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Entity/VisualId.h"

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
		float cooldown = 0.f;
		float duration = 0.f;
		float activeStart = 0.f;
		float activeEnd = 0.f;
	} timing;

	struct Projectile
	{
		float spawnTime = -1.f;
		float speed = 0.f;
		sf::Vector2f hitboxSize = { 0.f, 0.f };
		float lifetime = 0.f;
		VisualId visualId = VisualId::None;
	} projectile;

	struct Visuals
	{
		VisualId idle = VisualId::None;
		VisualId attack = VisualId::None;
	} visuals;

	struct Audio
	{
		const char* soundEffect = "";
	} audio;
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
	WeaponSpec m_spec;
	WeaponState m_state;
	WeaponModifiers m_modifiers;
	std::string m_soundEffect;

public:
	Weapon();
	explicit Weapon(const WeaponSpec& weaponSpec);

	void SetSpec(const WeaponSpec& weaponSpec);
	void SetModifiers(const WeaponModifiers& attackModifiers);

	bool IsEquipped() const;
	bool CanAttack() const;
	bool TryStartAttack();
	void CancelAttack();
	void Update(float dt);

	bool ConsumeProjectileTrigger();
	bool IsAttacking() const;
	bool IsHitboxActive() const;

	std::optional<sf::FloatRect> GetAttackHitbox(
		const sf::Vector2f& ownerCenter,
		float facingDirection
	) const;
	sf::Vector2f GetVisualPosition(
		const sf::Vector2f& ownerCenter,
		float facingDirection
	) const;
	VisualId GetCurrentVisualId() const;
	const std::string& GetSoundEffect() const;

	int GetDamage() const;
	float GetAttackRange() const;
	sf::Vector2f GetKnockback() const;
	float GetProjectileSpeed() const;
	sf::Vector2f GetProjectileSize() const;
	float GetProjectileLifetime() const;
	VisualId GetProjectileVisualId() const;
	std::uint64_t GetAttackId() const;

	bool HasHitTarget(const Entity* target) const;
	void MarkTargetHit(const Entity* target);

	// DEBUG
	std::optional<sf::FloatRect> GetGeometryHitbox(
		const sf::Vector2f& ownerCenter,
		float facingDirection
	) const;
};
