#include "View/WorldView/ParallaxBackground/ParallaxBackground.h"

#include <algorithm>
#include <cmath>

#include <SFML/Graphics/Sprite.hpp>

ParallaxBackground::ParallaxBackground(
	ResourceManager& resources,
	const sf::Vector2f& worldSize,
	const LevelBackgroundConfig& backgroundConfig
)
	:	m_worldSize(worldSize)
{
	const std::size_t layerCount = std::min(
		backgroundConfig.parallaxLayerCount,
		backgroundConfig.parallaxLayers.size()
	);
	m_layers.reserve(layerCount);

	for (std::size_t i = layerCount; i > 0; --i)
	{
		const ParallaxLayerConfig& layerConfig = backgroundConfig.parallaxLayers[i - 1];
		if (layerConfig.texturePath == nullptr)
		{
			continue;
		}

		m_layers.push_back({
			&resources.GetTexture(layerConfig.texturePath),
			layerConfig.parallaxFactor,
			layerConfig.isHorizontalRepeat
		});
	}
}

void ParallaxBackground::Draw(
	sf::RenderTarget& target,
	const sf::View& worldView
) const
{
	const float cameraSizeX = worldView.getSize().x;
	const float cameraLeft = worldView.getCenter().x - cameraSizeX / 2.f;
	const float cameraRight = worldView.getCenter().x + cameraSizeX / 2.f;

	for (const ParallaxLayer& layer : m_layers)
	{
		const ParallaxDrawData drawData = CalculateParallax(
			layer,
			cameraLeft,
			cameraRight
		);

		sf::Sprite sprite(*layer.texture);

		sprite.setScale({ drawData.scale, drawData.scale });
		sprite.setOrigin({
			0.f,
			static_cast<float>(layer.texture->getSize().y) / 2.f
		});

		for (std::size_t i = 0; i < drawData.tileCount; ++i)
		{
			const float x = drawData.firstX + static_cast<float>(i) * drawData.backgroundWidth;

			sprite.setPosition({ x, drawData.backgroundY });
			target.draw(sprite);
		}
	}
}

ParallaxBackground::ParallaxDrawData ParallaxBackground::CalculateParallax(
	const ParallaxLayer& layer,
	const float cameraLeft,
	const float cameraRight
) const
{
	const sf::Vector2u textureSize = layer.texture->getSize();
	const float scale = m_worldSize.y / static_cast<float>(textureSize.y);
	const float backgroundY = m_worldSize.y / 2.f;
	const float backgroundWidth = static_cast<float>(textureSize.x) * scale;

	float firstX = 0.f;
	std::size_t tileCount = 1;

	if (layer.isHorizontalRepeat)
	{
		const float cameraSizeX = cameraRight - cameraLeft;
		const float parallaxOffsetX = cameraLeft * layer.parallaxFactor;
		float phase = std::fmod(parallaxOffsetX, backgroundWidth);

		if (phase < 0.f)
		{
			phase += backgroundWidth;
		}

		firstX = cameraLeft - phase;
		tileCount = static_cast<std::size_t>(std::ceil((cameraSizeX + phase) / backgroundWidth)) + 1;
	}
	else
	{
		const float cameraSizeX = cameraRight - cameraLeft;
		float maxCameraTravel = m_worldSize.x - cameraSizeX;

		if (maxCameraTravel <= 0.f)
		{
			maxCameraTravel = 1.f;
		}

		const float travelPercent = std::clamp(cameraLeft / maxCameraTravel, 0.f, 1.f);
		const float maxBackgroundTravel = backgroundWidth - cameraSizeX;
		firstX = cameraLeft - travelPercent * maxBackgroundTravel;
	}

	return {
		scale,
		backgroundY,
		firstX,
		backgroundWidth,
		tileCount
	};
}
