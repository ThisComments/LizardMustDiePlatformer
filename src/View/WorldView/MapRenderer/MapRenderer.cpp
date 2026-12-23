#include "View/WorldView/MapRenderer/MapRenderer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

#include <SFML/Graphics/Color.hpp>

#include "Domain/Model/Map/TileProperties.h"
#include "Infrastructure/ResourceManager/AssetPaths.h"

namespace
{
	constexpr sf::Color BACKGROUND_TILE_TINT(145, 145, 165, 255);

	constexpr std::array<const char*, TILE_TYPE_COUNT> TEXTURE_PATHS = {
		nullptr,
		AssetPaths::GROUND_TEXTURE,
		AssetPaths::STONE_TEXTURE,
		AssetPaths::WOOD_PLANKS_TEXTURE,
		AssetPaths::WATER_TEXTURE,
		AssetPaths::ICE_TEXTURE,
		AssetPaths::LAVA_TEXTURE,
		AssetPaths::SNOW_TEXTURE,
		AssetPaths::SNOW_BRICK_TEXTURE,
		AssetPaths::LIZARD_TECH_TEXTURE,
		AssetPaths::WOOD_WALL_BG_TEXTURE,
		AssetPaths::STONE_WALL_BG_TEXTURE,
		nullptr,
		AssetPaths::WOOD_WINDOW_TEXTURE,
		AssetPaths::LIZARD_TECH_BG_TEXTURE,
		AssetPaths::FLOATING_ICE_SPIKE_TEXTURE,
		AssetPaths::FRAGILE_TILE_TEXTURE,
		AssetPaths::ATLANTIS_PLATFORM_TEXTURE,
		AssetPaths::ATLANTIS_BRICK_TEXTURE
	};

	const char* ResolveTexturePath(const TileType tileType)
	{
		const std::size_t index = static_cast<std::size_t>(tileType);
		if (index < TEXTURE_PATHS.size())
		{
			return TEXTURE_PATHS[index];
		}

		return nullptr;
	}
}

MapRenderer::MapRenderer(ResourceManager& resources)
{
	for (std::size_t index = 0; index < m_tileSprites.size(); ++index)
	{
		const TileType tileType = static_cast<TileType>(index);
		const char* texturePath = ResolveTexturePath(tileType);
		if (texturePath == nullptr)
		{
			continue;
		}

		const TileProperties& properties = GetTileProperties(tileType);
		const sf::Texture* texture = resources.TryGetTexture(texturePath);
		if (texture == nullptr)
		{
			continue;
		}
		const sf::Vector2f textureSize(texture->getSize());

		sf::Sprite sprite(*texture);
		sprite.setScale({
			static_cast<float>(TILE_SIZE) / textureSize.x,
			static_cast<float>(TILE_SIZE) / textureSize.y
		});
		if (properties.collision.type == TileCollisionType::Background)
		{
			sprite.setColor(BACKGROUND_TILE_TINT);
		}
		m_tileSprites[index] = sprite;
	}
}

void MapRenderer::DrawBackground(
	sf::RenderTarget& target,
	const Map& map,
	const sf::View& view
) const
{
	DrawPass(target, map, view, MapTilePass::Background);
}

void MapRenderer::DrawSolids(
	sf::RenderTarget& target,
	const Map& map,
	const sf::View& view
) const
{
	DrawPass(target, map, view, MapTilePass::Solids);
}

void MapRenderer::DrawLiquids(
	sf::RenderTarget& target,
	const Map& map,
	const sf::View& view
) const
{
	DrawPass(target, map, view, MapTilePass::Liquids);
}

void MapRenderer::DrawPass(
	sf::RenderTarget& target,
	const Map& map,
	const sf::View& view,
	const MapTilePass pass
) const
{
	const float tileSize = static_cast<float>(TILE_SIZE);
	const sf::Vector2f topLeft = view.getCenter() - view.getSize() / 2.f;
	const sf::Vector2f bottomRight = view.getCenter() + view.getSize() / 2.f;

	const int firstCol = std::max(0, static_cast<int>(std::floor(topLeft.x / tileSize)));
	const int firstRow = std::max(0, static_cast<int>(std::floor(topLeft.y / tileSize)));
	const int lastCol = std::min(map.GetWidth() - 1, static_cast<int>(std::floor(bottomRight.x / tileSize)));
	const int lastRow = std::min(map.GetHeight() - 1, static_cast<int>(std::floor(bottomRight.y / tileSize)));

	for (int row = firstRow; row <= lastRow; ++row)
	{
		for (int col = firstCol; col <= lastCol; ++col)
		{
			const TileType tile = (pass == MapTilePass::Background)
				? map.GetBackgroundTileAtCell(col, row)
				: map.GetTileAtCell(col, row);

			if (tile == TileType::Empty)
			{
				continue;
			}

			const TileProperties& properties = GetTileProperties(tile);
			if (pass == MapTilePass::Solids && properties.liquid)
			{
				continue;
			}
			if (pass == MapTilePass::Liquids && !properties.liquid)
			{
				continue;
			}

			const std::optional<sf::Sprite>& prototype = m_tileSprites[static_cast<std::size_t>(tile)];
			if (!prototype)
			{
				continue;
			}

			sf::Sprite sprite = *prototype;
			sprite.setPosition({ static_cast<float>(col) * tileSize, static_cast<float>(row) * tileSize });
			target.draw(sprite);
		}
	}
}
