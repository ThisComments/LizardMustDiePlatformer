#include "View/WorldView/MapRenderer/MapRenderer.h"

#include <algorithm>
#include <cmath>

#include <SFML/Graphics/Color.hpp>

#include "Infrastructure/ResourceManager/AssetPaths.h"
#include "Domain/Model/Map/TileProperties.h"

namespace
{
	constexpr sf::Color BACKGROUND_TILE_TINT(145, 145, 165, 255);

	const char* ResolveTexturePath(const TileType tileType)
	{
		static constexpr const char* texturePaths[TILE_TYPE_COUNT] = 
		{
			nullptr,
			AssetPaths::GroundTexture,
			AssetPaths::StoneTexture,
			AssetPaths::WoodPlanksTexture,
			AssetPaths::WaterTexture,
			AssetPaths::IceTexture,
			AssetPaths::LavaTexture,
			AssetPaths::SnowTexture,
			AssetPaths::SnowBrickTexture,
			AssetPaths::LizardTechTexture,
			AssetPaths::WoodWallBgTexture,
			AssetPaths::StoneWallBgTexture,
			nullptr,
			AssetPaths::WoodWindowTexture,
			AssetPaths::LizardTechBgTexture,
			AssetPaths::FloatingIceSpikeTexture
		};

		if (static_cast<std::size_t>(tileType) < TILE_TYPE_COUNT && static_cast<std::size_t>(tileType) >= 0)
		{
			return texturePaths[static_cast<std::size_t>(tileType)];
		}

		return nullptr;
	}
}

MapRenderer::MapRenderer(ResourceManager& resources)
{
	for (std::size_t index = 0; index < m_tileSprites.size(); ++index)
	{
		const TileProperties& properties = GetTileProperties(static_cast<TileType>(index));
		if (ResolveTexturePath(static_cast<TileType>(index)) == nullptr)
		{
			continue;
		}

		const sf::Texture& texture = resources.GetTexture(ResolveTexturePath(static_cast<TileType>(index)));
		const sf::Vector2f textureSize(texture.getSize());

		sf::Sprite sprite(texture);
		sprite.setScale({
			static_cast<float>(TILE_SIZE) / textureSize.x,
			static_cast<float>(TILE_SIZE) / textureSize.y
		});
		if (properties.visual.isBackground)
		{
			sprite.setColor(BACKGROUND_TILE_TINT);
		}
		m_tileSprites[index] = sprite;
	}
}

void MapRenderer::DrawBackground(sf::RenderTarget& target, const Map& map, const sf::View& view) const
{
	DrawPass(target, map, view, MapTilePass::Background);
}

void MapRenderer::DrawSolids(sf::RenderTarget& target, const Map& map, const sf::View& view) const
{
	DrawPass(target, map, view, MapTilePass::Solids);
}

void MapRenderer::DrawLiquids(sf::RenderTarget& target, const Map& map, const sf::View& view) const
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
