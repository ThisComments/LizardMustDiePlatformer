#pragma once

#include <memory>
#include <vector>

#include <SFML/Graphics/Rect.hpp>

#include "Domain/Level/LevelData.h"
#include "Domain/Model/Chest/Chest.h"
#include "Domain/Model/Collectible/Collectible.h"
#include "Domain/Model/Enemy/Enemy.h"
#include "Domain/Model/Entity/Entity.h"
#include "Domain/Model/Map/Map.h"
#include "Domain/Model/Player/Player.h"
#include "Domain/Model/Player/PlayerInputEvent.h"
#include "Domain/World/WorldEvent.h"
#include "Domain/World/WorldStats.h"
#include "Domain/Systems/TriggerSystem/TriggerSystem.h"

class LizardBoss;

class World
{
private:
	struct FragileTileTimer
	{
		int col = 0;
		int row = 0;
		float timeRemaining = 0.f;
	};

	static constexpr float DEFAULT_GRAVITY = 1800.f;

	Map m_map;
	sf::FloatRect m_bounds;
	sf::FloatRect m_finishZone;
	float m_gravity;

	std::vector<std::unique_ptr<Entity>> m_entities;
	std::vector<std::unique_ptr<Entity>> m_pendingSpawns;
	Player* m_player;
	LizardBoss* m_boss;

	std::vector<FragileTileTimer> m_fragileTileTimers;
	WorldStats m_stats;
	std::vector<WorldEvent> m_events;
	bool m_resultReported;

	void CreateEntities(const LevelData& level);
	std::unique_ptr<Enemy> CreateEnemy(const EnemySpawn& spawn) const;
	void ProcessCollectibles();
	bool ProcessInteractions(const InteractableTarget& target);
	void ActivateCollectible(Collectible& collectible);
	void ApplyCollectibleEffect(const EffectSpec& effect);
	void UpdateFragileTiles(float dt);
	void TriggerFragileTilesUnderPlayer();
	bool HasFragileTileTimer(int col, int row) const;
	void SyncPlayerStats(const InteractableTarget& nearestInteractable);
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
