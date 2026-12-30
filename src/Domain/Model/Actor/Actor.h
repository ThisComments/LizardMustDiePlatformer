#pragma once

#include <cstdint>
#include <optional>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Actor/ActorTuning.h"
#include "Domain/Model/Entity/Entity.h"
#include "Domain/Common/ActiveEffects.h"
#include "Domain/Common/Effect.h"
#include "Domain/Common/EnvironmentState.h"
#include "Domain/Model/Weapon/Weapon.h"
#include "Domain/World/WorldEvent.h"

struct AxisCollisionResult;
struct LiquidResult;

enum class ActorTeam : std::uint8_t
{
	Player = 0,
	Enemy,
};

namespace ActorConfig
{
	inline constexpr float MOVE_THRESHOLD = 10.f;
}


class Actor : public Entity
{
private:
	void MoveHorizontally(float dt, const EntityContext& context);
	AxisCollisionResult MoveVertically(float dt, const EntityContext& context);
	EnvironmentState BuildEnvironmentState(
		const AxisCollisionResult& verticalResult,
		const LiquidResult& liquidResult,
		float gravity
	) const;
	void ApplyMovingHorizontalVelocity(
		float moveDirection,
		float currentMaxSpeed,
		float acceleration,
		float friction,
		bool isGrounded,
		float dt
	);
	void ApplyIdleHorizontalDeceleration(
		float currentMaxSpeed,
		float friction,
		bool isGrounded,
		float dt
	);

protected:
	void UpdateStatusTimers(float dt);
	void ClearActiveEffects();
	void SyncWeaponModifiers(const EffectModifiers& effectModifiers);
	void RefreshEnvironment(const EntityContext& context);
	void ApplyPhysicsStep(float dt, EntityContext& context);

	void ApplyHorizontalMovement(
		float moveDirection,
		float movementSpeedScale,
		float maxSpeed,
		float acceleration,
		float friction,
		bool isGrounded,
		float dt
	);

	void ApplyGravity(
		float gravity,
		float gravityScale,
		float jumpReleaseMultiplier,
		bool isJumpHeld,
		bool isGrounded,
		float dt
	);

	void UpdateFacingFromVelocity();

	virtual void OnHorizontalCollision(float surfaceNormalX);
	virtual void OnVerticalCollision(float surfaceNormalY);
	virtual void OnDamaged(int amount, std::vector<WorldEvent>& events);

	sf::Vector2f m_position;
	sf::Vector2f m_collisionSize;
	sf::Vector2f m_velocity;
	float m_facingDirection;
	EnvironmentState m_environment;
	ActorTeam m_team;
	Weapon m_weapon;
	int m_health;
	int m_maxHealth;
	float m_invulnerabilityDuration;
	float m_invulnerabilityTimer;
	float m_healFlashTimer;
	bool m_hitWallThisStep;
	bool m_environmentInitialized;
	ActiveEffects m_activeEffects;

public:
	Actor(
		const sf::Vector2f& startPosition,
		const ActorBodyTuning& body,
		ActorTeam initialTeam,
		Weapon initialWeapon = Weapon(),
		VisualId initialVisualId = VisualId::None
	);

	sf::Vector2f GetPosition() const override;
	sf::Vector2f GetVisualPosition() const override;
	sf::FloatRect GetBounds() const override;
	bool IsFacingRight() const override;
	bool IsPendingRemoval() const override;

	float GetDamageTimer() const;
	float GetHealTimer() const;
	VisualId GetWeaponVisualId() const;
	sf::Vector2f GetWeaponVisualPosition() const;
	std::uint64_t GetWeaponAttackId() const;

	ActorTeam GetTeam() const;
	bool IsGrounded() const;
	float GetFacingDirection() const;
	Weapon& GetWeapon();
	const Weapon& GetWeapon() const; // DEBUG
	virtual std::optional<sf::FloatRect> GetAttackHitbox() const;
	virtual bool HasHitTarget(const Entity* target) const;
	virtual void MarkTargetHit(const Entity* target);

	bool TakeDamage(int amount, std::vector<WorldEvent>& events);
	void Kill();
	bool Heal(int amount);
	bool ApplyEffect(const EffectSpec& effect);
	const ActiveEffects& GetActiveEffects() const;
	void ApplyKnockback(const sf::Vector2f& impulse);

	int GetHealth() const;
	int GetMaxHealth() const;
	bool IsAlive() const;
	virtual bool IsDroppingThroughPlatforms() const;

	Actor* AsActor() override
	{
		return this;
	}

	const Actor* AsActor() const override
	{
		return this;
	}
};
