#include "Domain/World/World.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "Domain/Model/Chest/ChestConfig.h"
#include "Domain/Model/Collectible/CollectibleConfig.h"
#include "Domain/Model/Enemy/EnemyConfig.h"
#include "Domain/Model/Interactable/Interactable.h"
#include "Domain/Model/LizardBoss/LizardBoss.h"
#include "Domain/Model/LizardSpearman/LizardSpearman.h"
#include "Domain/Model/LizardSpitter/LizardSpitter.h"
#include "Domain/Model/Map/TileProperties.h"
#include "Domain/Model/Player/PlayerConfig.h"
#include "Domain/Model/Weapon/WeaponConfig.h"
#include "Domain/Systems/CollisionSystem/CollisionSystem.h"
#include "Domain/Systems/CombatSystem/CombatSystem.h"
#include "Domain/Systems/TriggerSystem/TriggerSystem.h"
#include "Domain/World/EntityContext.h"

namespace
{
	constexpr float FRAGILE_PROBE_INSET = 0.001f;
	constexpr float FRAGILE_PROBE_DEPTH = 0.05f;
	constexpr float CELL_CENTER_OFFSET = 0.5f;

	sf::Vector2f CellToWorldCenter(const CellCoordinates& cell)
	{
		const float tileSize = static_cast<float>(TILE_SIZE);
		return {
			(static_cast<float>(cell.col) + CELL_CENTER_OFFSET) * tileSize,
			(static_cast<float>(cell.row) + CELL_CENTER_OFFSET) * tileSize
		};
	}

	sf::Vector2f CellToStandingCenter(const CellCoordinates& cell, const float collisionHeight)
	{
		const float tileSize = static_cast<float>(TILE_SIZE);
		return {
			(static_cast<float>(cell.col) + CELL_CENTER_OFFSET) * tileSize,
			static_cast<float>(cell.row + 1) * tileSize - collisionHeight / 2.f
		};
	}

	sf::FloatRect ZoneToWorldRect(const TileZone& zone)
	{
		const float tileSize = static_cast<float>(TILE_SIZE);
		return sf::FloatRect(
			{
				static_cast<float>(zone.col) * tileSize,
				static_cast<float>(zone.row) * tileSize
			},
			{
				static_cast<float>(zone.width) * tileSize,
				static_cast<float>(zone.height) * tileSize
			}
		);
	}
}

World::World(LevelData level, const float gravity, const int initialScore)
	:	m_map(std::move(level.map)),
		m_bounds(
			{ 0.f, 0.f },
			{
				static_cast<float>(m_map.GetWidth() * TILE_SIZE),
				static_cast<float>(m_map.GetHeight() * TILE_SIZE)
			}
		),
		m_finishZone(ZoneToWorldRect(level.finishZone)),
		m_gravity(gravity),
		m_player(nullptr),
		m_boss(nullptr),
		m_resultReported(false)
{
	m_stats.score = std::max(0, initialScore);
	CreateEntities(level);
	ApplyPendingSpawns();
	SyncPlayerStats();
}

void World::CreateEntities(const LevelData& level)
{
	auto playerEntity = std::make_unique<Player>(
		CellToStandingCenter(level.playerSpawn, PlayerConfig::DEFAULT_TUNING.body.collisionSize.y),
		PlayerConfig::DEFAULT_TUNING,
		WeaponConfig::CreateAxe()
	);
	m_player = playerEntity.get();
	m_pendingSpawns.push_back(std::move(playerEntity));

	for (const CollectibleSpawn& spawn : level.collectibles)
	{
		const sf::Vector2f center = CellToWorldCenter({ spawn.col, spawn.row });
		m_pendingSpawns.push_back(
			std::make_unique<Collectible>(center, CollectibleConfig::GetSpec(spawn.type))
		);
	}

	for (const ChestSpawn& spawn : level.chests)
	{
		const sf::Vector2f center = CellToStandingCenter(
			{ spawn.col, spawn.row },
			ChestConfig::COLLISION_SIZE.y
		);
		m_pendingSpawns.push_back(std::make_unique<Chest>(center));
	}

	for (const EnemySpawn& spawn : level.enemies)
	{
		std::unique_ptr<Enemy> enemy = CreateEnemy(spawn);
		if (enemy != nullptr)
		{
			if (spawn.type == EnemyType::Boss)
			{
				m_boss = static_cast<LizardBoss*>(enemy.get());
			}
			m_pendingSpawns.push_back(std::move(enemy));
		}
	}
}

std::unique_ptr<Enemy> World::CreateEnemy(const EnemySpawn& spawn) const
{
	const float tileSize = static_cast<float>(TILE_SIZE);
	const float patrolMinX = (static_cast<float>(spawn.patrolMinCol) + CELL_CENTER_OFFSET) * tileSize;
	const float patrolMaxX = (static_cast<float>(spawn.patrolMaxCol) + CELL_CENTER_OFFSET) * tileSize;

	switch (spawn.type)
	{
		case EnemyType::Spearman:
			return std::make_unique<LizardSpearman>(
				CellToStandingCenter(
					{ spawn.col, spawn.row },
					EnemyConfig::SPEARMAN_TUNING.base.body.collisionSize.y
				),
				patrolMinX,
				patrolMaxX,
				EnemyConfig::SPEARMAN_TUNING,
				WeaponConfig::CreateSpear()
			);

		case EnemyType::Spitter:
			return std::make_unique<LizardSpitter>(
				CellToStandingCenter(
					{ spawn.col, spawn.row },
					EnemyConfig::SPITTER_TUNING.base.body.collisionSize.y
				),
				patrolMinX,
				patrolMaxX,
				EnemyConfig::SPITTER_TUNING,
				WeaponConfig::CreateBlowgun()
			);

		case EnemyType::Boss:
			return std::make_unique<LizardBoss>(
				CellToStandingCenter(
					{ spawn.col, spawn.row },
					BossConfig::DEFAULT_TUNING.base.body.collisionSize.y
				),
				patrolMinX,
				patrolMaxX,
				BossConfig::DEFAULT_TUNING
			);
	}

	return nullptr;
}

void World::PushPlayerInput(const PlayerInputEvent& event)
{
	m_player->PushInput(event);
}

void World::Update(const float dt)
{
	if (dt <= 0.f)
	{
		return;
	}

	if (!m_resultReported)
	{
		m_stats.elapsedTime += dt;
	}

	EntityContext context{
		m_map,
		m_gravity,
		m_player->GetPosition(),
		m_bounds.position.y + m_bounds.size.y,
		m_player->IsAlive(),
		m_events,
		m_pendingSpawns
	};

	for (const std::unique_ptr<Entity>& entity : m_entities)
	{
		entity->Update(dt, context);
	}

	UpdateFragileTiles(dt);
	CombatSystem::Resolve(m_entities, m_events);
	ProcessCollectibles();
	ProcessInteractions();

	ApplyPendingSpawns();
	RemoveFinishedEntities();

	SyncPlayerStats();
	ReportResult();
}

void World::ProcessCollectibles()
{
	const std::vector<Collectible*> triggered =
		TriggerSystem::FindTriggeredCollectibles(*m_player, m_entities);

	for (Collectible* collectible : triggered)
	{
		ActivateCollectible(*collectible);
	}
}

void World::ProcessInteractions()
{
	if (!m_player->ConsumeInteractRequest())
	{
		return;
	}

	const InteractableTarget target = TriggerSystem::FindNearestInteractable(*m_player, m_entities);
	if (target.interactable == nullptr)
	{
		return;
	}

	InteractionContext context{
		*m_player,
		m_map,
		m_events,
		m_pendingSpawns
	};
	target.interactable->Interact(context);
}

void World::ActivateCollectible(Collectible& collectible)
{
	if (collectible.IsCollected())
	{
		return;
	}

	for (const EffectSpec& effect : collectible.GetEffects())
	{
		ApplyCollectibleEffect(effect);
	}

	collectible.MarkCollected();
}

void World::ApplyCollectibleEffect(const EffectSpec& effect)
{
	switch (effect.type)
	{
		case EffectType::None:
			break;

		case EffectType::Score:
		{
			const int scoreValue = static_cast<int>(std::round(effect.value));
			if (scoreValue > 0)
			{
				m_stats.score += scoreValue;
				m_events.push_back({ WorldEventType::CollectibleCollected, scoreValue });
			}
			break;
		}

		case EffectType::Heal:
			if (m_player->ApplyEffect(effect))
			{
				m_events.push_back({ WorldEventType::PlayerHealed, static_cast<int>(effect.value) });
			}
			break;

		case EffectType::SpeedBoost:
		case EffectType::DamageBoost:
			if (m_player->ApplyEffect(effect))
			{
				m_events.push_back({ WorldEventType::CollectibleCollected, 0 });
			}
			break;
	}
}

void World::UpdateFragileTiles(const float dt)
{
	TriggerFragileTilesUnderPlayer();

	for (FragileTileTimer& timer : m_fragileTileTimers)
	{
		timer.timeRemaining -= dt;
		if (timer.timeRemaining <= 0.f)
		{
			m_map.SetTileAtCell(timer.col, timer.row, TileType::Empty);
			m_events.push_back({
				WorldEventType::FragileTileBroken,
				0,
				"",
				CellToWorldCenter({ timer.col, timer.row })
			});
		}
	}

	m_fragileTileTimers.erase(
		std::remove_if(
			m_fragileTileTimers.begin(),
			m_fragileTileTimers.end(),
			[](const FragileTileTimer& timer)
			{
				return timer.timeRemaining <= 0.f;
			}
		),
		m_fragileTileTimers.end()
	);
}

void World::TriggerFragileTilesUnderPlayer()
{
	if (!m_player->IsAlive())
	{
		return;
	}

	const sf::FloatRect bounds = m_player->GetBounds();
	if (!CollisionSystem::ResolveVertical(bounds, m_map, 0.f).isGrounded)
	{
		return;
	}

	const float tileSize = static_cast<float>(TILE_SIZE);
	const int row = static_cast<int>(
		std::floor((bounds.position.y + bounds.size.y + FRAGILE_PROBE_DEPTH) / tileSize)
	);
	if (row < 0 || row >= m_map.GetHeight())
	{
		return;
	}

	const int firstCol = std::max(
		0,
		static_cast<int>(std::floor((bounds.position.x + FRAGILE_PROBE_INSET) / tileSize))
	);
	const int lastCol = std::min(
		m_map.GetWidth() - 1,
		static_cast<int>(std::floor((bounds.position.x + bounds.size.x - FRAGILE_PROBE_INSET) / tileSize))
	);

	for (int col = firstCol; col <= lastCol; ++col)
	{
		const TileProperties& properties = GetTileProperties(m_map.GetTileAtCell(col, row));
		if (properties.fragile && !HasFragileTileTimer(col, row))
		{
			m_fragileTileTimers.push_back({ col, row, properties.fragile->breakDelay });
			m_events.push_back({
				WorldEventType::FragileTileTriggered,
				0,
				"",
				CellToWorldCenter({ col, row })
			});
		}
	}
}

bool World::HasFragileTileTimer(const int col, const int row) const
{
	for (const FragileTileTimer& timer : m_fragileTileTimers)
	{
		if (timer.col == col && timer.row == row)
		{
			return true;
		}
	}

	return false;
}

void World::SyncPlayerStats()
{
	m_stats.playerHealth = m_player->GetHealth();
	m_stats.playerMaxHealth = m_player->GetMaxHealth();
	m_stats.healPotionCount = m_player->GetItemCount(CollectibleType::HealPotion);
	m_stats.abilityCooldown = m_player->GetAbilityCooldown();
	m_stats.dashCooldown = m_player->GetDashCooldown();
	m_stats.abilityType = m_player->GetAbilitySpec().effect.type;

	const InteractableTarget nearest = TriggerSystem::FindNearestInteractable(*m_player, m_entities);
	if (nearest.interactable != nullptr)
	{
		const sf::FloatRect bounds = nearest.entity != nullptr
			? nearest.entity->GetBounds()
			: nearest.interactable->GetInteractionBounds();
		m_stats.interactPromptPosition = sf::Vector2f{
			bounds.position.x + bounds.size.x / 2.f,
			bounds.position.y
		};
	}
	else
	{
		m_stats.interactPromptPosition.reset();
	}

	if (m_boss != nullptr && m_boss->IsEngaged())
	{
		m_stats.bossActive = true;
		m_stats.bossHealth = m_boss->GetHealth();
		m_stats.bossMaxHealth = m_boss->GetMaxHealth();
		m_stats.bossPhase = static_cast<std::uint8_t>(m_boss->GetPhase());
	}
	else
	{
		m_stats.bossActive = false;
		m_stats.bossHealth = 0;
		m_stats.bossMaxHealth = 0;
		m_stats.bossPhase = 0;
	}
}

std::vector<WorldEvent> World::DrainEvents()
{
	std::vector<WorldEvent> events;
	events.swap(m_events);
	return events;
}

void World::ApplyPendingSpawns()
{
	for (std::unique_ptr<Entity>& entity : m_pendingSpawns)
	{
		m_entities.push_back(std::move(entity));
	}
	m_pendingSpawns.clear();
}

void World::RemoveFinishedEntities()
{
	if (m_boss != nullptr && m_boss->IsPendingRemoval())
	{
		m_boss = nullptr;
	}

	m_entities.erase(
		std::remove_if(
			m_entities.begin(),
			m_entities.end(),
			[](const std::unique_ptr<Entity>& entity)
			{
				return entity->IsPendingRemoval();
			}
		),
		m_entities.end()
	);
}

void World::ReportResult()
{
	if (m_resultReported)
	{
		return;
	}

	if (!m_player->IsAlive())
	{
		if (m_player->IsDeathAnimationFinished())
		{
			m_resultReported = true;
			m_events.push_back({ WorldEventType::PlayerDefeated, 0 });
		}
	}
	else if (m_player->GetBounds().findIntersection(m_finishZone))
	{
		m_resultReported = true;
		m_events.push_back({ WorldEventType::VictoryReached, 0 });
	}
}

const Map& World::GetMap() const
{
	return m_map;
}

const std::vector<std::unique_ptr<Entity>>& World::GetEntities() const
{
	return m_entities;
}

const Player& World::GetPlayer() const
{
	return *m_player;
}

const WorldStats& World::GetStats() const
{
	return m_stats;
}

sf::FloatRect World::GetBounds() const
{
	return m_bounds;
}
