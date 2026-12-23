#pragma once

#include <vector>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include "Domain/Common/Effect.h"
#include "Domain/Model/Collectible/CollectibleType.h"
#include "Domain/Model/Entity/Entity.h"
#include "Domain/Model/Interactable/Interactable.h"

struct CollectibleSpec
{
	CollectibleType type = CollectibleType::Coin;
	sf::Vector2f hitboxSize = { 0.f, 0.f };
	VisualId visualId = VisualId::None;
	PickupMode pickupMode = PickupMode::Touch;
	CollectibleUseMode useMode = CollectibleUseMode::Immediate;
	EffectSpec effect;
};

class Collectible final : public Entity, public Interactable
{
private:
	sf::Vector2f m_position;
	sf::FloatRect m_bounds;
	CollectibleType m_type;
	PickupMode m_pickupMode;
	CollectibleUseMode m_useMode;
	std::vector<EffectSpec> m_effects;
	bool m_collected;

public:
	Collectible(const sf::Vector2f& startPosition, const CollectibleSpec& spec);

	Collectible(
		const sf::Vector2f& startPosition,
		const sf::Vector2f& hitboxSize,
		VisualId initialVisualId,
		std::vector<EffectSpec> initialEffects,
		CollectibleType type = CollectibleType::Coin,
		PickupMode pickupMode = PickupMode::Touch,
		CollectibleUseMode useMode = CollectibleUseMode::Immediate
	);

	void Update(float dt, EntityContext& context) override;

	sf::Vector2f GetPosition() const override;
	sf::FloatRect GetBounds() const override;
	bool IsPendingRemoval() const override;

	bool CanInteract() const override;
	sf::FloatRect GetInteractionBounds() const override;
	bool Interact(InteractionContext& context) override;

	void AddEffect(const EffectSpec& effect);
	const std::vector<EffectSpec>& GetEffects() const;
	CollectibleType GetType() const;
	PickupMode GetPickupMode() const;
	CollectibleUseMode GetUseMode() const;

	bool IsCollected() const;
	void MarkCollected();

	Collectible* AsCollectible() override
	{
		return this;
	}

	const Collectible* AsCollectible() const override
	{
		return this;
	}

	Interactable* AsInteractable() override
	{
		return this;
	}

	const Interactable* AsInteractable() const override
	{
		return this;
	}
};
