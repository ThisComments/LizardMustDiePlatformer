#pragma once

#include <cstddef>
#include <vector>

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/View.hpp>
#include <SFML/System/Vector2.hpp>

#include "Infrastructure/Level/LevelConfig.h"
#include "Infrastructure/ResourceManager/ResourceManager.h"

struct ParallaxLayer
{
	const sf::Texture* texture;
	float parallaxFactor;
	bool isHorizontalRepeat;
};

class ParallaxBackground
{
private:
	struct ParallaxDrawData
	{
		float scale;
		float backgroundY;
		float firstX;
		float backgroundWidth;
		std::size_t tileCount;
	};

	std::vector<ParallaxLayer> m_layers;
	sf::Vector2f m_worldSize;

	ParallaxDrawData CalculateParallax(
		const ParallaxLayer& layer,
		float cameraLeft,
		float cameraRight
	) const;

public:
	ParallaxBackground(
		ResourceManager& resources,
		const sf::Vector2f& worldSize,
		const LevelBackgroundConfig& backgroundConfig
	);

	void Draw(sf::RenderTarget& target, const sf::View& worldView) const;
};
