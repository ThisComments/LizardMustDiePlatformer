#include "View/WorldView/MapRenderer/MapRenderer.h"

#include <array>
#include <cstddef>

#include <SFML/Graphics/Color.hpp>

#include "Domain/Model/Map/TileProperties.h"
#include "Infrastructure/ResourceManager/AssetPaths.h"
#include "Domain/Systems/TileQuery.h"

namespace
{
	constexpr sf::Color BACKGROUND_TILE_TINT(145, 145, 165, 255);

	constexpr std::array<const char*, MapConfig::TILE_TYPE_COUNT> BuildTexturePaths()
	{
		std::array<const char*, MapConfig::TILE_TYPE_COUNT> paths{};
		paths[TileConfig::ToIndex(TileType::Ground)] = AssetPaths::GROUND_TEXTURE;
		paths[TileConfig::ToIndex(TileType::Stone)] = AssetPaths::STONE_TEXTURE;
		paths[TileConfig::ToIndex(TileType::WoodPlanks)] = AssetPaths::WOOD_PLANKS_TEXTURE;
		paths[TileConfig::ToIndex(TileType::Water)] = AssetPaths::WATER_TEXTURE;
		paths[TileConfig::ToIndex(TileType::Ice)] = AssetPaths::ICE_TEXTURE;
		paths[TileConfig::ToIndex(TileType::Lava)] = AssetPaths::LAVA_TEXTURE;
		paths[TileConfig::ToIndex(TileType::Snow)] = AssetPaths::SNOW_TEXTURE;
		paths[TileConfig::ToIndex(TileType::SnowBrick)] = AssetPaths::SNOW_BRICK_TEXTURE;
		paths[TileConfig::ToIndex(TileType::LizardTech)] = AssetPaths::LIZARD_TECH_TEXTURE;
		paths[TileConfig::ToIndex(TileType::WoodWallBg)] = AssetPaths::WOOD_WALL_BG_TEXTURE;
		paths[TileConfig::ToIndex(TileType::StoneWallBg)] = AssetPaths::STONE_WALL_BG_TEXTURE;
		paths[TileConfig::ToIndex(TileType::WoodWindow)] = AssetPaths::WOOD_WINDOW_TEXTURE;
		paths[TileConfig::ToIndex(TileType::LizardTechBg)] = AssetPaths::LIZARD_TECH_BG_TEXTURE;
		paths[TileConfig::ToIndex(TileType::FloatingIceSpike)] = AssetPaths::FLOATING_ICE_SPIKE_TEXTURE;
		paths[TileConfig::ToIndex(TileType::FragileTile)] = AssetPaths::FRAGILE_TILE_TEXTURE;
		paths[TileConfig::ToIndex(TileType::AtlantisPlatform)] = AssetPaths::ATLANTIS_PLATFORM_TEXTURE;
		paths[TileConfig::ToIndex(TileType::AtlantisBrick)] = AssetPaths::ATLANTIS_BRICK_TEXTURE;
		return paths;
	}

	inline constexpr auto TEXTURE_PATHS = BuildTexturePaths();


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
			static_cast<float>(MapConfig::TILE_SIZE) / textureSize.x,
			static_cast<float>(MapConfig::TILE_SIZE) / textureSize.y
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
	const float tileSize = static_cast<float>(MapConfig::TILE_SIZE);
	const sf::Vector2f topLeft = view.getCenter() - view.getSize() / 2.f;
	const sf::Vector2f bottomRight = view.getCenter() + view.getSize() / 2.f;

	const TileQuery::TileRange cols = TileQuery::ComputeTileRange(topLeft.x, bottomRight.x, map.GetWidth());
	const TileQuery::TileRange rows = TileQuery::ComputeTileRange(topLeft.y, bottomRight.y, map.GetHeight());
	if (cols.IsEmpty() || rows.IsEmpty())
	{
		return;
	}

	for (int row = rows.first; row <= rows.last; ++row)
	{
		for (int col = cols.first; col <= cols.last; ++col)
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
