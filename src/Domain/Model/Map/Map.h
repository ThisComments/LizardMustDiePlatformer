#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "Domain/Model/Map/TileType.h"

namespace MapConfig
{
	constexpr int TILE_SIZE = 50;
}

struct CellCoordinates
{
	int col = 0;
	int row = 0;
};

class Map
{
private:
	std::vector<TileType> m_tiles;
	std::vector<TileType> m_backgroundTiles;
	int m_width;
	int m_height;

	std::size_t GetIndex(int col, int row) const;

public:
	Map(
		int width,
		int height,
		std::vector<TileType> tiles,
		std::vector<TileType> backgroundTiles = {}
	);

	int GetWidth() const;
	int GetHeight() const;

	void SetTileAtCell(int col, int row, TileType type);
	std::optional<CellCoordinates> WorldToCell(float worldX, float worldY) const;
	TileType GetTileAtCell(int col, int row) const;
	TileType GetBackgroundTileAtCell(int col, int row) const;
	TileType GetTile(float worldX, float worldY) const;
	bool IsSolid(float worldX, float worldY) const;
};
