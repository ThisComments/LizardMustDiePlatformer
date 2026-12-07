#pragma once

#include <cstdint>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Entity/VisualId.h"

struct EntityContext;

class Entity
{
public:
	virtual ~Entity() = default;

	Entity(const Entity&) = delete;
	Entity& operator=(const Entity&) = delete;

	virtual void Update(float dt, EntityContext& context) = 0;

	virtual sf::Vector2f GetPosition() const = 0;
	virtual sf::FloatRect GetBounds() const = 0;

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

	virtual float GetDamageTimer() const
	{
		return 0.f;
	}

	virtual float GetHealTimer() const
	{
		return 0.f;
	}

	virtual VisualId GetWeaponVisualId() const
	{
		return VisualId::None;
	}

	virtual sf::Vector2f GetWeaponVisualPosition() const
	{
		return GetVisualPosition();
	}

	virtual std::uint64_t GetWeaponAttackId() const
	{
		return 0;
	}

	virtual bool IsPendingRemoval() const = 0;

	VisualId GetVisualId() const
	{
		return visualId;
	}

protected:
	explicit Entity(const VisualId initialVisualId = VisualId::None)
		: visualId(initialVisualId)
	{
	}

	VisualId visualId;
};
