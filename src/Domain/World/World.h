#pragma once

#include <memory>
#include <vector>

#include <SFML/Graphics/Rect.hpp>

#include "Domain/Model/Player/PlayerInputEvent.h"
#include "Domain/Level/LevelData.h"
#include "Domain/Model/Collectible/Collectible.h"
#include "Domain/Model/Enemy/Enemy.h"
#include "Domain/Model/Entity/Entity.h"
#include "Domain/Model/Map/Map.h"
#include "Domain/Model/Player/Player.h"
#include "Domain/Systems/CollisionSystem/CollisionSystem.h"
#include "Domain/Systems/CombatSystem/CombatSystem.h"
#include "Domain/Systems/LiquidSystem/LiquidSystem.h"
#include "Domain/Systems/TileContactSystem/TileContactSystem.h"
#include "Domain/Systems/TriggerSystem/TriggerSystem.h"
#include "Domain/World/WorldEvent.h"
#include "Domain/World/WorldStats.h"

class World
{
private:
	static constexpr float DEFAULT_GRAVITY = 1800.f;

	Map m_map;
	sf::FloatRect m_bounds;
	sf::FloatRect m_finishZone;
	float m_gravity;
	CollisionSystem m_collisionSystem;
	LiquidSystem m_liquidSystem;
	TileContactSystem m_tileContactSystem;
	TriggerSystem m_triggerSystem;
	CombatSystem m_combatSystem;

	std::vector<std::unique_ptr<Entity>> m_entities;
	std::vector<std::unique_ptr<Entity>> m_pendingSpawns;
	Player* m_player;

	WorldStats m_stats;
	std::vector<WorldEvent> m_events;
	bool m_resultReported;

	void CreateEntities(const LevelData& level);
	std::unique_ptr<Collectible> CreateCollectible(
		CollectibleType type,
		sf::Vector2f position
	) const;
	std::unique_ptr<Enemy> CreateEnemy(const EnemySpawn& spawn) const;
	void ProcessCollectibles();
	void ActivateCollectible(Collectible& collectible);
	void ApplyCollectibleEffect(const CollectibleEffect& effect);
	void SyncPlayerStats();
	void ApplyPendingSpawns();
	void RemoveFinishedEntities();
	void ReportResult();

public:
	explicit World(
		LevelData level,
		float gravity = DEFAULT_GRAVITY,
		int initialScore = 0
	);

	World(const World&) = delete;
	World& operator=(const World&) = delete;

	void PushPlayerInput(const PlayerInputEvent& event);
	void Update(float dt);

	std::vector<WorldEvent> DrainEvents();

	const Map& GetMap() const;
	const std::vector<std::unique_ptr<Entity>>& GetEntities() const;
	const Player& GetPlayer() const;
	const WorldStats& GetStats() const;
	sf::FloatRect GetBounds() const;
};
