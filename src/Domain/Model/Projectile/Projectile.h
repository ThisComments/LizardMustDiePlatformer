#pragma once

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Actor/Actor.h"
#include "Domain/Model/Entity/Entity.h"
#include "Domain/Model/Map/Map.h"

struct ProjectileSpec
{
	sf::Vector2f hitboxSize = { 0.f, 0.f };
	int damage = 0;
	sf::Vector2f knockback = { 0.f, 0.f };
	float lifetime = 0.f;
	ActorTeam ownerTeam = ActorTeam::Enemy;
	VisualId visualId = VisualId::None;
};

class Projectile final : public Entity
{
private:
	sf::Vector2f m_position;
	sf::Vector2f m_velocity;
	sf::Vector2f m_hitboxSize;
	sf::Vector2f m_knockback;
	int m_damage;
	ActorTeam m_ownerTeam;
	float m_lifetime;
	bool m_destroyed;

	bool CollidesWithMap(const Map& map) const;

public:
	Projectile(
		const sf::Vector2f& startPosition,
		const sf::Vector2f& initialVelocity,
		const ProjectileSpec& spec
	);

	void Update(float dt, EntityContext& context) override;

	sf::Vector2f GetPosition() const override;
	sf::FloatRect GetBounds() const override;
	bool IsFacingRight() const override;
	bool IsPendingRemoval() const override;

	int GetDamage() const;
	ActorTeam GetOwnerTeam() const;
	sf::Vector2f GetVelocity() const;
	sf::Vector2f GetKnockback() const;
	void MarkDestroyed();

	Projectile* AsProjectile() override
	{
		return this;
	}

	const Projectile* AsProjectile() const override
	{
		return this;
	}
};
