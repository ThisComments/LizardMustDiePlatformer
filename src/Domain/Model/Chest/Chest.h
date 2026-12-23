#pragma once

#include <vector>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Chest/ChestConfig.h"
#include "Domain/Model/Entity/Entity.h"
#include "Domain/Model/Interactable/Interactable.h"

class Chest final : public Entity, public Interactable
{
private:
	sf::Vector2f m_position;
	sf::Vector2f m_size;
	std::vector<LootEntry> m_lootTable;
	bool m_opened;

	void SpawnLoot(InteractionContext& context) const;

public:
	Chest(
		const sf::Vector2f& startPosition,
		std::vector<LootEntry> lootTable = ChestConfig::DEFAULT_LOOT_TABLE,
		const sf::Vector2f& size = ChestConfig::COLLISION_SIZE
	);

	void Update(float dt, EntityContext& context) override;

	sf::Vector2f GetPosition() const override;
	sf::Vector2f GetVisualPosition() const override;
	sf::FloatRect GetBounds() const override;
	float GetRenderDepth() const override;
	bool IsPendingRemoval() const override;

	bool CanInteract() const override;
	sf::FloatRect GetInteractionBounds() const override;
	bool Interact(InteractionContext& context) override;

	bool IsOpened() const;

	Interactable* AsInteractable() override
	{
		return this;
	}

	const Interactable* AsInteractable() const override
	{
		return this;
	}
};
