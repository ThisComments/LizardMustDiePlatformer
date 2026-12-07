#pragma once

#include <vector>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Collectible/CollectibleType.h"
#include "Domain/Model/Entity/Entity.h"
#include "Domain/Model/Entity/Triggerable.h"

struct CollectibleSpec
{
	sf::Vector2f hitboxSize = { 40.f, 40.f };
	VisualId visualId = VisualId::None;
	CollectibleEffect effect;
};

class Collectible final : public Entity, public Triggerable
{
private:
	sf::Vector2f m_position;
	sf::FloatRect m_bounds;
	std::vector<CollectibleEffect> m_effects;
	bool m_collected;

public:
	Collectible(sf::Vector2f startPosition, const CollectibleSpec& spec);

	Collectible(
		sf::Vector2f startPosition,
		sf::Vector2f hitboxSize,
		VisualId initialVisualId,
		std::vector<CollectibleEffect> initialEffects
	);

	void Update(float dt, EntityContext& context) override;

	sf::Vector2f GetPosition() const override;
	sf::FloatRect GetBounds() const override;
	bool IsPendingRemoval() const override;

	sf::FloatRect GetTriggerBounds() const override;

	void AddEffect(const CollectibleEffect& effect);
	const std::vector<CollectibleEffect>& GetEffects() const;

	bool IsCollected() const;
	void MarkCollected();
};
