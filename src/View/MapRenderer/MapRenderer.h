#pragma once

#include <array>
#include <optional>

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/View.hpp>

#include "Model/Map/Map.h"
#include "Model/Map/TileType.h"
#include "Resources/ResourceManager.h"

class MapRenderer
{
private:
	enum MapTilePass
	{
		PASS_BACKGROUND,
		PASS_SOLIDS,
		PASS_LIQUIDS,
	};

	std::array<std::optional<sf::Sprite>, TILE_TYPE_COUNT> m_tileSprites;

	void DrawPass(
		sf::RenderTarget& target,
		const Map& map,
		const sf::View& view,
		MapTilePass pass
	) const;

public:
	MapRenderer(ResourceManager& resources);

	void DrawBackground(sf::RenderTarget& target, const Map& map, const sf::View& view) const;
	void DrawSolids(sf::RenderTarget& target, const Map& map, const sf::View& view) const;
	void DrawLiquids(sf::RenderTarget& target, const Map& map, const sf::View& view) const;
};
