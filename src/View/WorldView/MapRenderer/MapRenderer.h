#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/View.hpp>

#include "Domain/Model/Map/Map.h"
#include "Domain/Model/Map/TileType.h"
#include "Infrastructure/ResourceManager/ResourceManager.h"

class MapRenderer
{
private:
	enum class MapTilePass : std::uint8_t
	{
		Background = 0,
		Solids = 1,
		Liquids = 2
	};

	std::array<std::optional<sf::Sprite>, MapConfig::TILE_TYPE_COUNT> m_tileSprites;

	void DrawPass(
		sf::RenderTarget& target,
		const Map& map,
		const sf::View& view,
		MapTilePass pass
	) const;

public:
	explicit MapRenderer(ResourceManager& resources);

	void DrawBackground(sf::RenderTarget& target, const Map& map, const sf::View& view) const;
	void DrawSolids(sf::RenderTarget& target, const Map& map, const sf::View& view) const;
	void DrawLiquids(sf::RenderTarget& target, const Map& map, const sf::View& view) const;
};
