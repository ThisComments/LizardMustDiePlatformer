#pragma once

#include <cstdint>
#include <optional>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Actor/ActorTuning.h"
#include "Domain/Model/Entity/Entity.h"
#include "Domain/Model/Player/EnvironmentState.h"
#include "Domain/Model/Weapon/Weapon.h"

struct AxisCollisionResult;
struct LiquidResult;

enum class ActorTeam : std::uint8_t
{
	Player = 0,
	Enemy,
};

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
	sf::Vector2f GetFeetPosition() const;

	virtual void OnHorizontalCollision(float surfaceNormalX);
	virtual void OnVerticalCollision(float surfaceNormalY);
	virtual void OnTileDamage(int amount, EntityContext& context);

	sf::Vector2f position;
	sf::Vector2f collisionSize;
	sf::Vector2f velocity;
	float facingDirection;
	EnvironmentState environment;
	ActorTeam team;
	Weapon weapon;
	int health;
	int maxHealth;
	float invulnerabilityDuration;
	float invulnerabilityTimer;
	float healFlashTimer;
	bool hitWallThisStep;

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
	float GetRenderDepth() const override;
	bool IsFacingRight() const override;
	bool IsPendingRemoval() const override;

	float GetDamageTimer() const;
	float GetHealTimer() const;
	VisualId GetWeaponVisualId() const;
	sf::Vector2f GetWeaponVisualPosition() const;
	std::uint64_t GetWeaponAttackId() const;

	virtual sf::FloatRect GetHurtbox() const;
	virtual bool IsHurtboxActive() const;

	ActorTeam GetTeam() const;
	float GetFacingDirection() const;
	Weapon& GetWeapon();
	std::optional<sf::FloatRect> GetAttackHitbox() const;

	bool TakeDamage(int amount);
	void Kill();
	bool Heal(int amount);
	void ApplyKnockback(const sf::Vector2f& impulse);

	int GetHealth() const;
	int GetMaxHealth() const;
	bool IsAlive() const;
	bool IsInvulnerable() const;
};
