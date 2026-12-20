#include "Domain/Model/Inventory/Inventory.h"

#include <algorithm>

bool Inventory::AddItem(const CollectibleType itemType, const EffectSpec& effect)
{
	for (InventorySlot& slot : m_slots)
	{
		if (slot.itemType == itemType)
		{
			++slot.count;
			return true;
		}
	}

	m_slots.push_back({ itemType, effect, 1 });
	return true;
}

int Inventory::GetItemCount(const CollectibleType itemType) const
{
	for (const InventorySlot& slot : m_slots)
	{
		if (slot.itemType == itemType)
		{
			return slot.count;
		}
	}

	return 0;
}

std::optional<EffectSpec> Inventory::PeekEffect(const CollectibleType itemType) const
{
	for (const InventorySlot& slot : m_slots)
	{
		if (slot.itemType == itemType && slot.count > 0)
		{
			return slot.effect;
		}
	}

	return std::nullopt;
}

bool Inventory::ConsumeItem(const CollectibleType itemType)
{
	for (auto it = m_slots.begin(); it != m_slots.end(); ++it)
	{
		if (it->itemType == itemType && it->count > 0)
		{
			--it->count;
			if (it->count <= 0)
			{
				m_slots.erase(it);
			}
			return true;
		}
	}

	return false;
}

const std::vector<InventorySlot>& Inventory::GetSlots() const
{
	return m_slots;
}

void Inventory::Clear()
{
	m_slots.clear();
}
