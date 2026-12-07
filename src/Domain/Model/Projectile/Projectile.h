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
	float lifetime = 4.f;
	ActorTeam ownerTeam = ActorTeam::Enemy;
	VisualId visualId = VisualId::None;
};

class Projectile final : public Entity
{
private:
	sf::Vector2f position;
	sf::Vector2f velocity;
	sf::Vector2f hitboxSize;
	sf::Vector2f knockback;
	int damage;
	ActorTeam ownerTeam;
	float lifetime;
	bool destroyed;

	bool CollidesWithMap(const Map& map) const;

public:
	Projectile(
		sf::Vector2f startPosition,
		sf::Vector2f initialVelocity,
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
};
