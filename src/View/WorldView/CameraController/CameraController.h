#pragma once

#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/View.hpp>
#include <SFML/System/Vector2.hpp>

#include "View/ViewConfig.h"

class CameraController
{
private:
	sf::View m_view;
	sf::FloatRect m_worldBounds;

	void ClampToWorldBounds();

public:
	CameraController(const ViewConfig& viewConfig, const sf::FloatRect& worldBounds);

	void SetViewConfig(const ViewConfig& viewConfig);
	void Update(const sf::Vector2f& targetPosition);
	const sf::View& GetView() const;
};
