#include "Model/Projectile/Projectile.h"

#include "Model/Map/Map.h"
#include "World/EntityContext.h"

namespace
{
	constexpr float DEFAULT_PROJECTILE_LIFETIME = 4.f;
}

Projectile::Projectile(
	const sf::Vector2f startPosition,
	const sf::Vector2f initialVelocity,
	const sf::Vector2f size,
	const int projectileDamage,
	const sf::Vector2f hitKnockback,
	const ActorTeam sourceTeam,
	const VisualId initialVisualId
)
	: 	Entity(initialVisualId),
		position(startPosition),
		velocity(initialVelocity),
		hitboxSize(size),
		knockback(hitKnockback),
		damage(projectileDamage),
		ownerTeam(sourceTeam),
		lifetime(DEFAULT_PROJECTILE_LIFETIME),
		destroyed(false)
{
}

void Projectile::Update(const float dt, EntityContext& context)
{
	if (destroyed || dt <= 0.f)
	{
		return;
	}

	lifetime -= dt;
	if (lifetime <= 0.f)
	{
		destroyed = true;
		return;
	}

	position += velocity * dt;

	if (CollidesWithMap(context.map))
	{
		destroyed = true;
	}
}

sf::Vector2f Projectile::GetPosition() const
{
	return position;
}

sf::FloatRect Projectile::GetBounds() const
{
	return sf::FloatRect(
		{ position.x - hitboxSize.x / 2.f, position.y - hitboxSize.y / 2.f },
		hitboxSize
	);
}

bool Projectile::IsFacingRight() const
{
	return velocity.x >= 0.f;
}

bool Projectile::IsPendingRemoval() const
{
	return destroyed;
}

int Projectile::GetDamage() const
{
	return damage;
}

ActorTeam Projectile::GetOwnerTeam() const
{
	return ownerTeam;
}

sf::Vector2f Projectile::GetVelocity() const
{
	return velocity;
}

sf::Vector2f Projectile::GetKnockback() const
{
	return knockback;
}

void Projectile::MarkDestroyed()
{
	destroyed = true;
}

bool Projectile::CollidesWithMap(const Map& map) const
{
	const float mapWidth = static_cast<float>(map.GetWidth() * TILE_SIZE);
	const float mapHeight = static_cast<float>(map.GetHeight() * TILE_SIZE);
	if (position.x < 0.f || position.y < 0.f || position.x >= mapWidth || position.y >= mapHeight)
	{
		return true;
	}

	const sf::FloatRect bounds = GetBounds();
	const float left = bounds.position.x;
	const float right = left + bounds.size.x;
	const float top = bounds.position.y;
	const float bottom = top + bounds.size.y;

	return map.IsSolid(left, top) ||
		map.IsSolid(right, top) ||
		map.IsSolid(left, bottom) ||
		map.IsSolid(right, bottom);
}
