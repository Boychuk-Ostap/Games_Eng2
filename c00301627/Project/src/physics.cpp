#include "../include/physics.h"
#include <cmath>

const double G = 6.6743e-11;

void UpdateOrbit(CelestialBody& body, const CelestialBody& sourceBody, double timeStep)
{	
	const Vec2d acceleration = CalculateGravityAcceleration(body.position, sourceBody);

	body.velocity.x += acceleration.x * timeStep;
	body.velocity.y += acceleration.y * timeStep;
	body.position.x += body.velocity.x * timeStep;
	body.position.y += body.velocity.y * timeStep;

}

double Distance(const Vec2d& a, const Vec2d& b) {
	const double distX = a.x - b.x;
	const double distY = a.y - b.y;

	return std::sqrt(distX * distX + distY * distY);
}

Vec2d CalculateGravityAcceleration(const Vec2d& objectPositon, const CelestialBody& sourceBody)
{
	const double distX = sourceBody.position.x - objectPositon.x;
	const double distY = sourceBody.position.y - objectPositon.y;
	const double distanceSquared = distX * distX + distY * distY;

	if (distanceSquared == 0.0) {
		return Vec2d{ 0.0, 0.0 };
	}

	const double distance = std::sqrt(distanceSquared);
	const double magnitude = (G * sourceBody.mass) / distanceSquared;

	return Vec2d{
		(distX / distance) * magnitude,
		(distY / distance) * magnitude
	};
}
