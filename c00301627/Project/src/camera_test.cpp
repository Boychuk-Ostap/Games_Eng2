#include "../include/camera.h"
#include <cmath>

namespace {
    constexpr int screenWidth = 1920;
    constexpr int screenHeight = 1080;

    bool SameWorldPoint(const Vec2d& actual, const Vec2d& expected)
    {
        constexpr double tolerance = 0.0001;
        return std::abs(actual.x - expected.x) < tolerance &&
            std::abs(actual.y - expected.y) < tolerance;
    }
}

bool CameraTargetMapsToScreenCentre()
{
    const GameCamera camera{ { 100.0, -50.0 }, 2.0, 0.0f };
    const Vector2 screen = WorldToScreen(camera.target, camera, screenWidth, screenHeight);
    return screen.x == 960.0f && screen.y == 540.0f;
}

bool CameraCoordinatesRoundTrip()
{
    const GameCamera camera{ { 100.0, -50.0 }, 2.0, 0.0f };
    const Vec2d original{ 120.0, -40.0 };
    const Vector2 screen = WorldToScreen(original, camera, screenWidth, screenHeight);

    // Check the expected pixel too: two incorrect conversions could still round-trip.
    return screen.x == 1000.0f && screen.y == 520.0f &&
        SameWorldPoint(ScreenToWorld(screen, camera, screenWidth, screenHeight), original);
}

bool CameraZoomClampsAndKeepsCursorAnchor()
{
    GameCamera camera{ { 100.0, -50.0 }, 2.0, 0.0f };
    const Vector2 cursor{ 1300.0f, 275.0f };
    constexpr double minZoom = 0.5;
    constexpr double maxZoom = 10.0;
    const Vec2d anchor = ScreenToWorld(cursor, camera, screenWidth, screenHeight);

    ZoomAtScreenPos(camera, cursor, 100.0, minZoom, maxZoom, screenWidth, screenHeight);
    if (camera.pixelsPerMeter != maxZoom ||
        !SameWorldPoint(ScreenToWorld(cursor, camera, screenWidth, screenHeight), anchor)) {
        return false;
    }

    ZoomAtScreenPos(camera, cursor, 0.001, minZoom, maxZoom, screenWidth, screenHeight);
    return camera.pixelsPerMeter == minZoom &&
        SameWorldPoint(ScreenToWorld(cursor, camera, screenWidth, screenHeight), anchor);
}