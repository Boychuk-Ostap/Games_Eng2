#include "../include/camera.h"
#include <algorithm>

Vector2 WorldToScreen(const Vec2d& worldPosition, const GameCamera& camera, int screenWidth, int screenHeight)
{
	const double relativeX = worldPosition.x - camera.target.x;
	const double relativeY = worldPosition.y - camera.target.y;
	
	const double screenX = (screenWidth / 2.0) + relativeX * camera.pixelsPerMeter;
	const double screenY = (screenHeight / 2.0) - relativeY * camera.pixelsPerMeter;
	
	return Vector2{
		static_cast<float>(screenX),
		static_cast<float>(screenY)
	};

}

Vec2d ScreenToWorld(Vector2 screenPos, const GameCamera& camera, int screenWidth, int screenHeight)
{
	const double relativeX = (screenPos.x - screenWidth / 2.0) / camera.pixelsPerMeter;
	const double relativeY = (screenHeight / 2.0 - screenPos.y) / camera.pixelsPerMeter;
	
	return { camera.target.x + relativeX, camera.target.y + relativeY };
}

void ZoomAtScreenPos(GameCamera& camera, Vector2 screenPos, double zoomFactor, double minPPM, double maxPPM, int screenWidth, int screenHeight)
{
	const Vec2d before = ScreenToWorld(screenPos, camera, screenWidth, screenHeight);

	camera.pixelsPerMeter *= zoomFactor;
	camera.pixelsPerMeter = std::clamp(camera.pixelsPerMeter, minPPM, maxPPM);

	const Vec2d after = ScreenToWorld(screenPos, camera, screenWidth, screenHeight);

	camera.target.x += before.x - after.x;
	camera.target.y += before.y - after.y;

}
