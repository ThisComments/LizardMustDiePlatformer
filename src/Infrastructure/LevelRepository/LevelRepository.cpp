#include "Infrastructure/LevelRepository/LevelRepository.h"

#include <array>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "Domain/Model/Map/TileProperties.h"

namespace
{
	struct TileSymbol
	{
		char symbol;
		TileType type;
	};

	struct ParsedTileGrid
	{
		std::vector<TileType> tiles;
		std::vector<TileType> backgroundTiles;
		std::vector<std::string> objectLines;
		std::vector<int> objectLineNumbers;
		int width = 0;
		int height = 0;
	};

	constexpr std::array<TileSymbol, MapConfig::TILE_TYPE_COUNT> TILE_SYMBOLS = { {
		{ '.', TileType::Empty },
		{ 'G', TileType::Ground },
		{ 'S', TileType::Stone },
		{ 'W', TileType::Water },
		{ 'I', TileType::Ice },
		{ 'L', TileType::Lava },
		{ 'P', TileType::WoodPlanks },
		{ 'N', TileType::Snow },
		{ 'R', TileType::SnowBrick },
		{ 'T', TileType::LizardTech },
		{ 'b', TileType::WoodWallBg },
		{ 'r', TileType::StoneWallBg },
		{ 'X', TileType::Barrier },
		{ 'w', TileType::WoodWindow },
		{ 't', TileType::LizardTechBg },
		{ '^', TileType::FloatingIceSpike },
		{ 'F', TileType::FragileTile },
		{ '-', TileType::AtlantisPlatform },
		{ 'A', TileType::AtlantisBrick }
	} };

	constexpr const char* OBJECTS_SECTION = "[objects]";

	std::optional<TileType> FindTileType(const char symbol)
	{
		for (const TileSymbol& entry : TILE_SYMBOLS)
		{
			if (entry.symbol == symbol)
			{
				return entry.type;
			}
		}
		return std::nullopt;
	}

	std::optional<CollectibleType> FindCollectibleType(const std::string& name)
	{
		if (name == "coin")
		{
			return CollectibleType::Coin;
		}
		if (name == "speed_potion")
		{
			return CollectibleType::SpeedPotion;
		}
		if (name == "heal_potion")
		{
			return CollectibleType::HealPotion;
		}
		return std::nullopt;
	}

	std::optional<EnemyType> FindEnemyType(const std::string& name)
	{
		if (name == "spearman")
		{
			return EnemyType::Spearman;
		}
		if (name == "spitter")
		{
			return EnemyType::Spitter;
		}
		if (name == "boss")
		{
			return EnemyType::Boss;
		}
		return std::nullopt;
	}

	std::string Location(const std::string& sourceName, const int lineNumber)
	{
		return sourceName + ":" + std::to_string(lineNumber) + ": ";
	}

	CellCoordinates ParseCellCoordinates(
		std::istringstream& lineStream,
		const int mapWidth,
		const int mapHeight,
		const std::string& sourceName,
		const int lineNumber
	)
	{
		int col = 0;
		int row = 0;
		if (!(lineStream >> col >> row))
		{
			throw std::runtime_error(
				Location(sourceName, lineNumber) + "expected '<type> <column> <row>'"
			);
		}
		if (col < 0 || col >= mapWidth || row < 0 || row >= mapHeight)
		{
			throw std::runtime_error(
				Location(sourceName, lineNumber) + "position is outside the map"
			);
		}
		return { col, row };
	}

	EnemySpawn ParseEnemySpawn(
		const EnemyType type,
		std::istringstream& lineStream,
		const int mapWidth,
		const int mapHeight,
		const std::string& sourceName,
		const int lineNumber
	)
	{
		int col = 0;
		int row = 0;
		int patrolMinCol = 0;
		int patrolMaxCol = 0;
		if (!(lineStream >> col >> row >> patrolMinCol >> patrolMaxCol))
		{
			throw std::runtime_error(
				Location(sourceName, lineNumber) +
				"expected '<enemy> <col> <row> <patrolMinCol> <patrolMaxCol>'"
			);
		}

		if (col < 0 || col >= mapWidth || row < 0 || row >= mapHeight ||
			patrolMinCol < 0 || patrolMaxCol >= mapWidth || patrolMinCol > patrolMaxCol)
		{
			throw std::runtime_error(
				Location(sourceName, lineNumber) + "enemy spawn or patrol range is outside the map"
			);
		}

		return { type, col, row, patrolMinCol, patrolMaxCol };
	}

	TileZone ParseTileZone(
		std::istringstream& lineStream,
		const int mapWidth,
		const int mapHeight,
		const std::string& sourceName,
		const int lineNumber,
		const std::string& formatHint
	)
	{
		int col = 0;
		int row = 0;
		int width = 0;
		int height = 0;
		if (!(lineStream >> col >> row >> width >> height))
		{
			throw std::runtime_error(Location(sourceName, lineNumber) + formatHint);
		}
		if (col < 0 || row < 0 || width <= 0 || height <= 0 ||
			col + width > mapWidth || row + height > mapHeight)
		{
			throw std::runtime_error(
				Location(sourceName, lineNumber) + "zone is outside the map"
			);
		}
		return { col, row, width, height };
	}

	void FillTileRect(
		std::vector<TileType>& layerTiles,
		const int mapWidth,
		const TileZone& zone,
		const TileType tileType
	)
	{
		for (int row = zone.row; row < zone.row + zone.height; ++row)
		{
			for (int col = zone.col; col < zone.col + zone.width; ++col)
			{
				layerTiles[static_cast<std::size_t>(row) * mapWidth + col] = tileType;
			}
		}
	}

	void AppendTileRow(
		ParsedTileGrid& grid,
		const std::string& line,
		const std::string& sourceName,
		const int lineNumber
	)
	{
		if (grid.width == 0)
		{
			grid.width = static_cast<int>(line.size());
		}
		else if (static_cast<int>(line.size()) != grid.width)
		{
			throw std::runtime_error(
				Location(sourceName, lineNumber) + "row has " +
				std::to_string(line.size()) + " tiles, expected " + std::to_string(grid.width)
			);
		}

		for (const char symbol : line)
		{
			const std::optional<TileType> type = FindTileType(symbol);
			if (!type)
			{
				throw std::runtime_error(
					Location(sourceName, lineNumber) +
					"invalid tile character '" + std::string(1, symbol) + "'"
				);
			}

			if (GetTileProperties(*type).collision.type == TileCollisionType::Background)
			{
				grid.tiles.push_back(TileType::Empty);
				grid.backgroundTiles.push_back(*type);
			}
			else
			{
				grid.tiles.push_back(*type);
				grid.backgroundTiles.push_back(TileType::Empty);
			}
		}
		++grid.height;
	}

	ParsedTileGrid ParseTileGrid(std::istream& stream, const std::string& sourceName)
	{
		ParsedTileGrid grid;
		int lineNumber = 0;
		bool inObjects = false;
		std::string line;

		while (std::getline(stream, line))
		{
			++lineNumber;
			if (!line.empty() && line.back() == '\r')
			{
				line.pop_back();
			}
			if (line.empty())
			{
				continue;
			}

			if (line == OBJECTS_SECTION)
			{
				inObjects = true;
				continue;
			}
			if (inObjects)
			{
				grid.objectLines.push_back(line);
				grid.objectLineNumbers.push_back(lineNumber);
				continue;
			}

			AppendTileRow(grid, line, sourceName, lineNumber);
		}

		if (grid.height == 0)
		{
			throw std::runtime_error("Level file is empty: " + sourceName);
		}

		return grid;
	}

	void ParseBackgroundDirective(
		std::istringstream& lineStream,
		ParsedTileGrid& grid,
		const std::string& sourceName,
		const int lineNumber
	)
	{
		std::string symbolToken;
		if (!(lineStream >> symbolToken) || symbolToken.size() != 1)
		{
			throw std::runtime_error(
				Location(sourceName, lineNumber) +
				"expected 'bg <symbol> <col> <row> <width> <height>'"
			);
		}

		const std::optional<TileType> bgType = FindTileType(symbolToken[0]);
		if (!bgType ||
			(*bgType != TileType::Empty && GetTileProperties(*bgType).collision.type != TileCollisionType::Background))
		{
			throw std::runtime_error(
				Location(sourceName, lineNumber) +
				"invalid background tile '" + symbolToken + "'"
			);
		}

		const TileZone zone = ParseTileZone(
			lineStream,
			grid.width,
			grid.height,
			sourceName,
			lineNumber,
			"expected 'bg <symbol> <col> <row> <width> <height>'"
		);
		FillTileRect(grid.backgroundTiles, grid.width, zone, *bgType);
	}

	LevelData ParseObjectsSection(ParsedTileGrid& grid, const std::string& sourceName)
	{
		CellCoordinates playerSpawn = { 0, 0 };
		TileZone finishZone;
		std::vector<CollectibleSpawn> collectibles;
		std::vector<ChestSpawn> chests;
		std::vector<EnemySpawn> enemies;
		bool hasPlayerSpawn = false;
		bool hasFinishZone = false;

		for (std::size_t i = 0; i < grid.objectLines.size(); ++i)
		{
			std::istringstream lineStream(grid.objectLines[i]);
			std::string typeName;
			if (!(lineStream >> typeName) || typeName[0] == '#')
			{
				continue;
			}

			const int lineNum = grid.objectLineNumbers[i];
			if (typeName == "player")
			{
				playerSpawn = ParseCellCoordinates(lineStream, grid.width, grid.height, sourceName, lineNum);
				hasPlayerSpawn = true;
			}
			else if (typeName == "finish")
			{
				finishZone = ParseTileZone(
					lineStream,
					grid.width,
					grid.height,
					sourceName,
					lineNum,
					"expected 'finish <col> <row> <width> <height>'"
				);
				hasFinishZone = true;
			}
			else if (typeName == "bg")
			{
				ParseBackgroundDirective(lineStream, grid, sourceName, lineNum);
			}
			else if (typeName == "chest")
			{
				const CellCoordinates cell =
					ParseCellCoordinates(lineStream, grid.width, grid.height, sourceName, lineNum);
				chests.push_back({ cell.col, cell.row });
			}
			else if (const std::optional<EnemyType> enemyType = FindEnemyType(typeName))
			{
				enemies.push_back(
					ParseEnemySpawn(*enemyType, lineStream, grid.width, grid.height, sourceName, lineNum)
				);
			}
			else if (const std::optional<CollectibleType> type = FindCollectibleType(typeName))
			{
				const CellCoordinates cell =
					ParseCellCoordinates(lineStream, grid.width, grid.height, sourceName, lineNum);
				collectibles.push_back({ *type, cell.col, cell.row });
			}
			else
			{
				throw std::runtime_error(
					Location(sourceName, lineNum) + "unknown object type '" + typeName + "'"
				);
			}
		}

		if (!hasPlayerSpawn)
		{
			throw std::runtime_error(sourceName + ": missing 'player <col> <row>' in [objects]");
		}
		if (!hasFinishZone)
		{
			throw std::runtime_error(
				sourceName + ": missing 'finish <col> <row> <width> <height>' in [objects]"
			);
		}

		return LevelData{
			Map(grid.width, grid.height, std::move(grid.tiles), std::move(grid.backgroundTiles)),
			playerSpawn,
			finishZone,
			std::move(collectibles),
			std::move(chests),
			std::move(enemies)
		};
	}

	LevelData Parse(std::istream& stream, const std::string& sourceName)
	{
		ParsedTileGrid grid = ParseTileGrid(stream, sourceName);
		return ParseObjectsSection(grid, sourceName);
	}
}

namespace LevelRepository
{
	LevelData Load(const std::filesystem::path& levelFile)
	{
		std::error_code error;
		if (!std::filesystem::exists(levelFile, error))
		{
			throw std::runtime_error("Level file does not exist: " + levelFile.string());
		}

		if (!std::filesystem::is_regular_file(levelFile, error))
		{
			throw std::runtime_error("Level path is not a regular file: " + levelFile.string());
		}

		std::ifstream file(levelFile);
		if (!file)
		{
			throw std::runtime_error("Cannot open level file: " + levelFile.string());
		}

		return Parse(file, levelFile.string());
	}
}
