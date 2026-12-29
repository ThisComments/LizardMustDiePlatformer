#include "Domain/Model/Chest/Chest.h"

#include <algorithm>
#include <memory>
#include <random>
#include <utility>

#include "Domain/Model/Collectible/Collectible.h"
#include "Domain/Model/Collectible/CollectibleConfig.h"
#include "Domain/Model/Map/Map.h"

namespace
{
	constexpr float RENDER_DEPTH_OFFSET = 1.f;

	std::mt19937& GetLootGenerator()
	{
		static std::mt19937 generator(std::random_device{}());
		return generator;
	}

	std::vector<CollectibleType> RollLoot(const std::vector<LootEntry>& lootTable)
	{
		std::vector<CollectibleType> drops;

		for (const LootEntry& entry : lootTable)
		{
			if (entry.dropChance <= 0.f || entry.maxCount <= 0)
			{
				continue;
			}

			if (entry.dropChance < 1.f)
			{
				std::uniform_real_distribution<float> chanceDist(0.f, 1.f);
				if (chanceDist(GetLootGenerator()) > entry.dropChance)
				{
					continue;
				}
			}

			const int minCount = std::max(0, entry.minCount);
			const int maxCount = std::max(minCount, entry.maxCount);
			int count = minCount;
			if (maxCount > minCount)
			{
				std::uniform_int_distribution<int> countDist(minCount, maxCount);
				count = countDist(GetLootGenerator());
			}

			for (int i = 0; i < count; ++i)
			{
				drops.push_back(entry.itemType);
			}
		}

		return drops;
	}

	float ClampDropX(
		const Map& map,
		const float desiredX,
		const float fallbackX,
		const float itemY,
		const float halfWidth
	)
	{
		const float mapWidth = static_cast<float>(map.GetWidth() * MapConfig::TILE_SIZE);
		const float leftX = desiredX - halfWidth;
		const float rightX = desiredX + halfWidth;
		if (leftX < 0.f || rightX >= mapWidth ||
			map.IsSolid(leftX, itemY) || map.IsSolid(rightX, itemY))
		{
			return fallbackX;
		}

		return desiredX;
	}
}

Chest::Chest(
	const sf::Vector2f& startPosition,
	std::vector<LootEntry> lootTable,
	const sf::Vector2f& size
)
	:	Entity(VisualId::ChestClosed),
		m_position(startPosition),
		m_size(size),
		m_lootTable(std::move(lootTable)),
		m_opened(false)
{
}

void Chest::Update(const float, EntityContext&)
{
}

sf::Vector2f Chest::GetPosition() const
{
	return m_position;
}

sf::Vector2f Chest::GetVisualPosition() const
{
	return { m_position.x, m_position.y + m_size.y / 2.f };
}

sf::FloatRect Chest::GetBounds() const
{
	return sf::FloatRect(m_position - m_size / 2.f, m_size);
}

float Chest::GetRenderDepth() const
{
	return GetVisualPosition().y - RENDER_DEPTH_OFFSET;
}

bool Chest::IsPendingRemoval() const
{
	return false;
}

bool Chest::CanInteract() const
{
	return !m_opened;
}

sf::FloatRect Chest::GetInteractionBounds() const
{
	const sf::Vector2f expandedSize = m_size + ChestConfig::INTERACTION_PADDING * 2.f;
	return sf::FloatRect(m_position - expandedSize / 2.f, expandedSize);
}

bool Chest::Interact(InteractionContext& context)
{
	if (m_opened)
	{
		return false;
	}

	m_opened = true;
	m_visualId = VisualId::ChestOpened;
	SpawnLoot(context);
	context.events.push_back({ WorldEventType::ChestOpened, 0, "", m_position });
	return true;
}

void Chest::SpawnLoot(InteractionContext& context) const
{
	const std::vector<CollectibleType> drops = RollLoot(m_lootTable);
	if (drops.empty())
	{
		return;
	}

	const float chestBottom = m_position.y + m_size.y / 2.f;
	const float centerOffset = static_cast<float>(drops.size() - 1) / 2.f;

	for (std::size_t i = 0; i < drops.size(); ++i)
	{
		const CollectibleSpec& spec = CollectibleConfig::GetSpec(drops[i]);
		const float offsetX = (static_cast<float>(i) - centerOffset) * ChestConfig::DROP_HORIZONTAL_SPACING;
		const float itemY = chestBottom - spec.hitboxSize.y / 2.f;
		const float itemX = ClampDropX(context.map, m_position.x + offsetX, m_position.x, itemY, spec.hitboxSize.x / 2.f);

		context.spawnQueue.push_back(
			std::make_unique<Collectible>(sf::Vector2f{ itemX, itemY }, spec)
		);
	}
}
