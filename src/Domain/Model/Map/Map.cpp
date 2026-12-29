#include "Domain/Model/Map/Map.h"

#include <cmath>
#include <stdexcept>
#include <utility>

#include "Domain/Model/Map/TileProperties.h"

Map::Map(
	const int width,
	const int height,
	std::vector<TileType> tiles,
	std::vector<TileType> backgroundTiles
)
	:	m_tiles(std::move(tiles)),
		m_backgroundTiles(std::move(backgroundTiles)),
		m_width(width),
		m_height(height)
{
	if (width <= 0 || height <= 0)
	{
		throw std::invalid_argument("Map dimensions must be positive");
	}

	const std::size_t expectedSize = static_cast<std::size_t>(width) * height;
	if (m_tiles.size() != expectedSize)
	{
		throw std::invalid_argument("Map tile count does not match its dimensions");
	}

	if (m_backgroundTiles.empty())
	{
		m_backgroundTiles.assign(expectedSize, TileType::Empty);
	}
	else if (m_backgroundTiles.size() != expectedSize)
	{
		throw std::invalid_argument("Map background tile count does not match its dimensions");
	}
}

int Map::GetWidth() const
{
	return m_width;
}

int Map::GetHeight() const
{
	return m_height;
}

std::size_t Map::GetIndex(const int col, const int row) const
{
	return static_cast<std::size_t>(row) * m_width + col;
}

void Map::SetTileAtCell(const int col, const int row, const TileType type)
{
	if (col < 0 || row < 0 || col >= m_width || row >= m_height)
	{
		return;
	}

	m_tiles[GetIndex(col, row)] = type;
}

std::optional<CellCoordinates> Map::WorldToCell(const float worldX, const float worldY) const
{
	if (!std::isfinite(worldX) || !std::isfinite(worldY) || worldX < 0.f || worldY < 0.f)
	{
		return std::nullopt;
	}

	const float mapWidth = static_cast<float>(m_width) * MapConfig::TILE_SIZE;
	const float mapHeight = static_cast<float>(m_height) * MapConfig::TILE_SIZE;
	if (worldX >= mapWidth || worldY >= mapHeight)
	{
		return std::nullopt;
	}

	const int col = static_cast<int>(worldX / MapConfig::TILE_SIZE);
	const int row = static_cast<int>(worldY / MapConfig::TILE_SIZE);
	if (col >= m_width || row >= m_height)
	{
		return std::nullopt;
	}

	return CellCoordinates{ col, row };
}

TileType Map::GetTileAtCell(const int col, const int row) const
{
	if (col < 0 || row < 0 || col >= m_width || row >= m_height)
	{
		return TileType::Empty;
	}

	return m_tiles[GetIndex(col, row)];
}

TileType Map::GetBackgroundTileAtCell(const int col, const int row) const
{
	if (col < 0 || row < 0 || col >= m_width || row >= m_height)
	{
		return TileType::Empty;
	}

	return m_backgroundTiles[GetIndex(col, row)];
}

TileType Map::GetTile(const float worldX, const float worldY) const
{
	const std::optional<CellCoordinates> cell = WorldToCell(worldX, worldY);
	if (!cell)
	{
		return TileType::Empty;
	}

	return m_tiles[GetIndex(cell->col, cell->row)];
}

bool Map::IsSolid(const float worldX, const float worldY) const
{
	return GetTileProperties(GetTile(worldX, worldY)).collision.type == TileCollisionType::Solid;
}
