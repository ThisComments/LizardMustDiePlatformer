#include "Domain/Model/Projectile/Projectile.h"

#include "Domain/Model/Map/Map.h"
#include "Domain/World/EntityContext.h"

namespace 
{
	constexpr float EDGE_INSET = 0.001f;
}

Projectile::Projectile(
	const sf::Vector2f& startPosition,
	const sf::Vector2f& initialVelocity,
	const ProjectileSpec& spec
)
	:	Entity(spec.visualId),
		m_position(startPosition),
		m_velocity(initialVelocity),
		m_hitboxSize(spec.hitboxSize),
		m_knockback(spec.knockback),
		m_damage(spec.damage),
		m_ownerTeam(spec.ownerTeam),
		m_lifetime(spec.lifetime),
		m_destroyed(false)
{
}

void Projectile::Update(const float dt, EntityContext& context)
{
	if (m_destroyed || dt <= 0.f)
	{
		return;
	}

	m_lifetime -= dt;
	if (m_lifetime <= 0.f)
	{
		m_destroyed = true;
		return;
	}

	m_position += m_velocity * dt;

	if (CollidesWithMap(context.map))
	{
		m_destroyed = true;
	}
}

sf::Vector2f Projectile::GetPosition() const
{
	return m_position;
}

sf::FloatRect Projectile::GetBounds() const
{
	return sf::FloatRect(
		{ m_position.x - m_hitboxSize.x / 2.f, m_position.y - m_hitboxSize.y / 2.f },
		m_hitboxSize
	);
}

bool Projectile::IsFacingRight() const
{
	return m_velocity.x >= 0.f;
}

bool Projectile::IsPendingRemoval() const
{
	return m_destroyed;
}

int Projectile::GetDamage() const
{
	return m_damage;
}

ActorTeam Projectile::GetOwnerTeam() const
{
	return m_ownerTeam;
}

sf::Vector2f Projectile::GetVelocity() const
{
	return m_velocity;
}

sf::Vector2f Projectile::GetKnockback() const
{
	return m_knockback;
}

void Projectile::MarkDestroyed()
{
	m_destroyed = true;
}

bool Projectile::CollidesWithMap(const Map& map) const
{
	const float mapWidth = static_cast<float>(map.GetWidth() * MapConfig::TILE_SIZE);
	const float mapHeight = static_cast<float>(map.GetHeight() * MapConfig::TILE_SIZE);
	if (m_position.x < 0.f || m_position.y < 0.f || m_position.x >= mapWidth || m_position.y >= mapHeight)
	{
		return true;
	}

	const sf::FloatRect bounds = GetBounds();
	
	const float left = bounds.position.x;
	const float right = left + bounds.size.x - EDGE_INSET;
	const float top = bounds.position.y;
	const float bottom = top + bounds.size.y - EDGE_INSET;

	return map.IsSolid(left, top) ||
		map.IsSolid(right, top) ||
		map.IsSolid(left, bottom) ||
		map.IsSolid(right, bottom);
}
