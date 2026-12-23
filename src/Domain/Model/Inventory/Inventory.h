#pragma once

#include <optional>
#include <vector>

#include "Domain/Model/Collectible/CollectibleType.h"
#include "Domain/Common/Effect.h"

struct InventorySlot
{
	CollectibleType itemType = CollectibleType::HealPotion;
	EffectSpec effect;
	int count = 0;
};

class Inventory
{
private:
	std::vector<InventorySlot> m_slots;

public:
	bool AddItem(CollectibleType itemType, const EffectSpec& effect);
	int GetItemCount(CollectibleType itemType) const;
	std::optional<EffectSpec> PeekEffect(CollectibleType itemType) const;
	bool ConsumeItem(CollectibleType itemType);
	const std::vector<InventorySlot>& GetSlots() const;
	void Clear();
};
