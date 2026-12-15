#pragma once
#include <cstdint>
#include "physics.h"
#include <vector>

struct LaunchPad {
	Vec2d position;
	double width;
	double height;
};

struct Engine {
	double maxThrust;
	double throttle;
	double width;
	double height;
	double gimbalAngle;
	double maxGimbalAngle;
};

struct Rocket
{
	uint32_t playerId;
	Vec2d position;
	Vec2d velocity;
	double angle;
	double angularVelocity;
	double width;
	double height;
	double mass;
	bool isGrounded;
	Engine engine;
};

LaunchPad CreateLaunchPad(const CelestialBody& planet);
Rocket CreateRocketOnPad(const LaunchPad& pad, uint32_t playerId = 1, double horizontalOffset = 0.0);
void UpdateRocketFlight(Rocket& rocket, const CelestialBody& planet, const LaunchPad& launchPad, double timeStep);
void UpdateRocketFlight(Rocket& rocket, const CelestialBody& planet, const LaunchPad& launchPad, double timeStep);
void ResolveRocketCollisions(std::vector<Rocket>& rockets, const CelestialBody& planet, const LaunchPad& launchPad);