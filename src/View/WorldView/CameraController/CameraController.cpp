#include "View/WorldView/CameraController/CameraController.h"

#include <algorithm>

namespace
{
	constexpr float CAMERA_TRACKING_WIDTH = 600.f;
	constexpr float CAMERA_TRACKING_HEIGHT = 400.f;

	float ClampCenter(const float value, const float min, const float max)
	{
		return min > max ? (min + max) / 2.f : std::clamp(value, min, max);
	}
}

CameraController::CameraController(const sf::Vector2f viewSize, const sf::FloatRect& worldBounds)
	: 	m_view(sf::FloatRect({0.f, 0.f}, viewSize)),
	  	m_worldBounds(worldBounds)
{
	m_view.setCenter(m_worldBounds.position + m_worldBounds.size / 2.f);
}

void CameraController::Update(const sf::Vector2f targetPosition)
{
	sf::Vector2f cameraCenter = m_view.getCenter();

	const float halfTrackingWidth = CAMERA_TRACKING_WIDTH / 2.f;
	const float halfTrackingHeight = CAMERA_TRACKING_HEIGHT / 2.f;

	if (targetPosition.x < cameraCenter.x - halfTrackingWidth)
	{
		cameraCenter.x = targetPosition.x + halfTrackingWidth;
	}
	else if (targetPosition.x > cameraCenter.x + halfTrackingWidth)
	{
		cameraCenter.x = targetPosition.x - halfTrackingWidth;
	}

	if (targetPosition.y < cameraCenter.y - halfTrackingHeight)
	{
		cameraCenter.y = targetPosition.y + halfTrackingHeight;
	}
	else if (targetPosition.y > cameraCenter.y + halfTrackingHeight)
	{
		cameraCenter.y = targetPosition.y - halfTrackingHeight;
	}

	const sf::Vector2f cameraSize = m_view.getSize();

	const float halfCameraWidth = cameraSize.x / 2.f;
	const float halfCameraHeight = cameraSize.y / 2.f;

	const float minCameraX = m_worldBounds.position.x + halfCameraWidth;
	const float maxCameraX = m_worldBounds.position.x + m_worldBounds.size.x - halfCameraWidth;

	const float minCameraY = m_worldBounds.position.y + halfCameraHeight;
	const float maxCameraY = m_worldBounds.position.y + m_worldBounds.size.y - halfCameraHeight;

	cameraCenter.x = ClampCenter(cameraCenter.x, minCameraX, maxCameraX);
	cameraCenter.y = ClampCenter(cameraCenter.y, minCameraY, maxCameraY);

	m_view.setCenter(cameraCenter);
}

const sf::View& CameraController::GetView() const
{
	return m_view;
}
