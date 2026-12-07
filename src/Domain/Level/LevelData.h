#pragma once

#include <vector>

#include "Domain/Model/Collectible/CollectibleType.h"
#include "Domain/Model/Enemy/EnemyType.h"
#include "Domain/Model/Map/Map.h"

struct CollectibleSpawn
{
	CollectibleType type;
	int col;
	int row;
};

struct EnemySpawn
{
	EnemyType type;
	int col = 0;
	int row = 0;
	int patrolMinCol = 0;
	int patrolMaxCol = 0;
};

struct TileZone
{
	int col = 0;
	int row = 0;
	int width = 1;
	int height = 1;
};

struct LevelData
{
	Map map;
	CellCoordinates playerSpawn = { 0, 0 };
	TileZone finishZone;
	std::vector<CollectibleSpawn> collectibles;
	std::vector<EnemySpawn> enemies;
};
