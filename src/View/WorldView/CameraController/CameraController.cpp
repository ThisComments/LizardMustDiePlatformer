#include "View/WorldView/CameraController/CameraController.h"

#include <algorithm>

namespace
{
	constexpr float CAMERA_TRACKING_WIDTH = 800.f;
	constexpr float CAMERA_TRACKING_HEIGHT = 400.f;
	constexpr float HALF_DIVISOR = 2.f;

	float ClampCenter(const float value, const float min, const float max)
	{
		return min > max ? (min + max) / HALF_DIVISOR : std::clamp(value, min, max);
	}
}

CameraController::CameraController(
	const ViewConfig& viewConfig,
	const sf::FloatRect& worldBounds
)
	:	m_view(sf::FloatRect({ 0.f, 0.f }, viewConfig.logicalSize)),
		m_worldBounds(worldBounds)
{
	m_view.setViewport(viewConfig.viewport);
	m_view.setCenter(m_worldBounds.position + m_worldBounds.size / HALF_DIVISOR);
	ClampToWorldBounds();
}

void CameraController::SetViewConfig(const ViewConfig& viewConfig)
{
	m_view.setSize(viewConfig.logicalSize);
	m_view.setViewport(viewConfig.viewport);
	ClampToWorldBounds();
}

void CameraController::Update(const sf::Vector2f& targetPosition)
{
	sf::Vector2f cameraCenter = m_view.getCenter();

	const float halfTrackingWidth = CAMERA_TRACKING_WIDTH / HALF_DIVISOR;
	const float halfTrackingHeight = CAMERA_TRACKING_HEIGHT / HALF_DIVISOR;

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

	m_view.setCenter(cameraCenter);
	ClampToWorldBounds();
}

const sf::View& CameraController::GetView() const
{
	return m_view;
}

void CameraController::ClampToWorldBounds()
{
	sf::Vector2f cameraCenter = m_view.getCenter();
	const sf::Vector2f cameraSize = m_view.getSize();
	const float halfCameraWidth = cameraSize.x / HALF_DIVISOR;
	const float halfCameraHeight = cameraSize.y / HALF_DIVISOR;

	const float minCameraX = m_worldBounds.position.x + halfCameraWidth;
	const float maxCameraX = m_worldBounds.position.x + m_worldBounds.size.x - halfCameraWidth;
	const float minCameraY = m_worldBounds.position.y + halfCameraHeight;
	const float maxCameraY = m_worldBounds.position.y + m_worldBounds.size.y - halfCameraHeight;

	cameraCenter.x = ClampCenter(cameraCenter.x, minCameraX, maxCameraX);
	cameraCenter.y = ClampCenter(cameraCenter.y, minCameraY, maxCameraY);

	m_view.setCenter(cameraCenter);
}
