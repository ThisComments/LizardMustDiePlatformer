#include "Domain/Model/Collectible/Collectible.h"

#include <utility>

#include "Domain/Model/Player/Player.h"

Collectible::Collectible(
	const sf::Vector2f& startPosition,
	const CollectibleSpec& spec
)
	:	Collectible(
			startPosition,
			spec.hitboxSize,
			spec.visualId,
			std::vector<EffectSpec>{ spec.effect },
			spec.type,
			spec.pickupMode,
			spec.useMode
		)
{
}

Collectible::Collectible(
	const sf::Vector2f& startPosition,
	const sf::Vector2f& hitboxSize,
	const VisualId initialVisualId,
	std::vector<EffectSpec> initialEffects,
	const CollectibleType type,
	const PickupMode pickupMode,
	const CollectibleUseMode useMode
)
	:	Entity(initialVisualId),
		m_position(startPosition),
		m_bounds(startPosition - hitboxSize / 2.f, hitboxSize),
		m_type(type),
		m_pickupMode(pickupMode),
		m_useMode(useMode),
		m_effects(std::move(initialEffects)),
		m_collected(false)
{
}

void Collectible::Update(const float, EntityContext&)
{
}

sf::Vector2f Collectible::GetPosition() const
{
	return m_position;
}

sf::FloatRect Collectible::GetBounds() const
{
	return m_bounds;
}

bool Collectible::IsPendingRemoval() const
{
	return m_collected;
}

bool Collectible::CanInteract() const
{
	return !m_collected && m_pickupMode == PickupMode::Interact;
}

sf::FloatRect Collectible::GetInteractionBounds() const
{
	return m_bounds;
}

bool Collectible::Interact(InteractionContext& context)
{
	if (!CanInteract() || !context.player.IsAlive())
	{
		return false;
	}

	bool appliedAny = false;
	for (const EffectSpec& effect : m_effects)
	{
		if (effect.type == EffectType::None)
		{
			continue;
		}

		if (m_useMode == CollectibleUseMode::Inventory)
		{
			if (context.player.AddItem(m_type, effect))
			{
				appliedAny = true;
			}
		}
		else if (context.player.ApplyEffect(effect))
		{
			appliedAny = true;
		}
	}

	if (!appliedAny)
	{
		return false;
	}

	MarkCollected();
	context.events.push_back({ WorldEventType::CollectibleCollected, 0 });
	return true;
}

void Collectible::AddEffect(const EffectSpec& effect)
{
	m_effects.push_back(effect);
}

const std::vector<EffectSpec>& Collectible::GetEffects() const
{
	return m_effects;
}

CollectibleType Collectible::GetType() const
{
	return m_type;
}

PickupMode Collectible::GetPickupMode() const
{
	return m_pickupMode;
}

CollectibleUseMode Collectible::GetUseMode() const
{
	return m_useMode;
}

bool Collectible::IsCollected() const
{
	return m_collected;
}

void Collectible::MarkCollected()
{
	m_collected = true;
}
