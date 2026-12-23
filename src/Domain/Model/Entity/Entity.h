#pragma once

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Entity/VisualId.h"

class Actor;
class Collectible;
class Enemy;
class Interactable;
class Projectile;
struct EntityContext;

class Entity
{
protected:
	VisualId m_visualId;

	explicit Entity(const VisualId initialVisualId = VisualId::None)
		:	m_visualId(initialVisualId)
	{
	}

public:
	virtual ~Entity() = default;

	Entity(const Entity&) = delete;
	Entity& operator=(const Entity&) = delete;

	virtual void Update(float dt, EntityContext& context) = 0;

	virtual sf::Vector2f GetPosition() const = 0;
	virtual sf::FloatRect GetBounds() const = 0;
	virtual bool IsPendingRemoval() const = 0;

	virtual sf::Vector2f GetVisualPosition() const
	{
		return GetPosition();
	}

	virtual float GetRenderDepth() const
	{
		return GetVisualPosition().y;
	}

	virtual bool IsFacingRight() const
	{
		return true;
	}

	VisualId GetVisualId() const
	{
		return m_visualId;
	}

	virtual Actor* AsActor()
	{
		return nullptr;
	}

	virtual const Actor* AsActor() const
	{
		return nullptr;
	}

	virtual Enemy* AsEnemy()
	{
		return nullptr;
	}

	virtual const Enemy* AsEnemy() const
	{
		return nullptr;
	}

	virtual Projectile* AsProjectile()
	{
		return nullptr;
	}

	virtual const Projectile* AsProjectile() const
	{
		return nullptr;
	}

	virtual Collectible* AsCollectible()
	{
		return nullptr;
	}

	virtual const Collectible* AsCollectible() const
	{
		return nullptr;
	}

	virtual Interactable* AsInteractable()
	{
		return nullptr;
	}

	virtual const Interactable* AsInteractable() const
	{
		return nullptr;
	}
};
