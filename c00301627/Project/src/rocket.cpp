#include "../include/rocket.h"
#include <cmath>
#include <limits>

LaunchPad CreateLaunchPad(const CelestialBody& planet)
{
	LaunchPad pad{};
	pad.width = 80.0;
	pad.height = 10.0;
	pad.position = { planet.position.x, planet.position.y + planet.radius };
	return pad;
}

Rocket CreateRocketOnPad(const LaunchPad& pad, uint32_t playerId, double horizontalOffset)
{
	Rocket rocket{};
	rocket.playerId = playerId;
	rocket.width = 10.0;
	rocket.height = 50.0;
	rocket.position = {
	pad.position.x + horizontalOffset,
	pad.position.y + pad.height + rocket.height / 2.0
	};
	rocket.velocity = { 0.0, 0.0 };
	rocket.angle = 0.0;
	rocket.angularVelocity = 0.0;
	rocket.mass = 500000.0;
	rocket.isGrounded = true;
	rocket.engine.maxThrust = 7.5e6;
	rocket.engine.throttle = 0.0;
	rocket.engine.width = 6.0;
	rocket.engine.height = 6.0;
	rocket.engine.gimbalAngle = 0.0;
	rocket.engine.maxGimbalAngle = 0.14;
	return rocket;
}

static void ResolvePlanetCollision(Rocket& rocket, const CelestialBody& planet)
{
	const double offsetX = rocket.position.x - planet.position.x;
	const double offsetY = rocket.position.y - planet.position.y;
	const double distanceFromCentre = std::sqrt(offsetX * offsetX + offsetY * offsetY);
	const double forwardX = std::sin(rocket.angle);
	const double forwardY = std::cos(rocket.angle);
	const double rightX = std::cos(rocket.angle);
	const double rightY = -std::sin(rocket.angle);
	if (distanceFromCentre == 0.0) {
		rocket.position.x = planet.position.x;
		rocket.position.y = planet.position.y + planet.radius + rocket.height / 2.0;
		rocket.velocity = { 0.0, 0.0 };
		rocket.angularVelocity = 0.0;
		rocket.isGrounded = true;
		return;
	}
	const double normalX = offsetX / distanceFromCentre;
	const double normalY = offsetY / distanceFromCentre;
	// Measure how far the rotated rocket extends toward the planet surface.
	const double forwardProjection = std::abs(forwardX * normalX + forwardY * normalY);
	const double rightProjection = std::abs(rightX * normalX + rightY * normalY);
	const double radialHalfExtent =
		forwardProjection * (rocket.height / 2.0) + rightProjection * (rocket.width / 2.0);
	const double minimumCentreDistance = planet.radius + radialHalfExtent;
	if (distanceFromCentre >= minimumCentreDistance) {
		return;
	}
	rocket.position.x = planet.position.x + normalX * minimumCentreDistance;
	rocket.position.y = planet.position.y + normalY * minimumCentreDistance;
	rocket.velocity = { 0.0, 0.0 };
	rocket.angularVelocity = 0.0;
	rocket.isGrounded = true;
}

static void ResolveLaunchPadCollision(Rocket& rocket, const LaunchPad& launchPad, const CelestialBody& planet)
{
	const double halfPadWidth = launchPad.width / 2.0;
	const double padTop = launchPad.position.y + launchPad.height;
	const bool isOverPad = std::abs(rocket.position.x - launchPad.position.x) <= halfPadWidth;
	const bool isAbovePlanetCentre = rocket.position.y > planet.position.y;
	const double verticalHalfExtent =
		std::abs(std::cos(rocket.angle)) * (rocket.height / 2.0) +
		std::abs(std::sin(rocket.angle)) * (rocket.width / 2.0);
	const double minimumCentreY = padTop + verticalHalfExtent;
	if (isOverPad && isAbovePlanetCentre && rocket.position.y < minimumCentreY) {
		rocket.position.y = minimumCentreY;
		rocket.velocity = { 0.0, 0.0 };
		rocket.angularVelocity = 0.0;
		rocket.isGrounded = true;
	}
}

void UpdateRocketFlight(Rocket& rocket, const CelestialBody& planet, const LaunchPad& launchPad, double timeStep)
{
	if (timeStep <= 0.0) {
		return;
	}
	const double maxSubStep = 1.0;
	const int stepCount = static_cast<int>(std::ceil(timeStep / maxSubStep));
	const double subStep = timeStep / stepCount;
	for (int i = 0; i < stepCount; i++) {
		const Vec2d gravityAcceleration = CalculateGravityAcceleration(rocket.position, planet);
		const double activeGimbal = rocket.isGrounded ? 0.0 : rocket.engine.gimbalAngle;
		const double thrustForce = rocket.engine.maxThrust * rocket.engine.throttle;
		Vec2d thrustAcceleration{ 0.0, 0.0 };
		if (rocket.mass > 0.0 && thrustForce > 0.0) {
			const double thrustMagnitude = thrustForce / rocket.mass;
			// Positive gimbal swings the exhaust right, pushing the tail left and pitching the nose right.
			const double thrustAngle = rocket.angle - activeGimbal;
			thrustAcceleration.x = std::sin(thrustAngle) * thrustMagnitude;
			thrustAcceleration.y = std::cos(thrustAngle) * thrustMagnitude;
			if (!rocket.isGrounded && rocket.height > 0.0) {
				const double momentOfInertia = (rocket.mass * rocket.height * rocket.height) / 12.0;
				const double leverArm = rocket.height / 2.0;
				const double sideThrustForce = thrustForce * std::sin(activeGimbal);
				const double torque = sideThrustForce * leverArm;
				const double angularAcceleration = torque / momentOfInertia;
				rocket.angularVelocity += angularAcceleration * subStep;
			}
		}
		if (!rocket.isGrounded) {
			rocket.angle += rocket.angularVelocity * subStep;
		}
		rocket.velocity.x += (gravityAcceleration.x + thrustAcceleration.x) * subStep;
		rocket.velocity.y += (gravityAcceleration.y + thrustAcceleration.y) * subStep;
		rocket.position.x += rocket.velocity.x * subStep;
		rocket.position.y += rocket.velocity.y * subStep;
		rocket.isGrounded = false;
		ResolvePlanetCollision(rocket, planet);
		ResolveLaunchPadCollision(rocket, launchPad, planet);
	}
}

static double ProjectedHalfExtent(const Rocket& rocket, const Vec2d& axis)
{
	const double forwardX = std::sin(rocket.angle);
	const double forwardY = std::cos(rocket.angle);
	const double rightX = std::cos(rocket.angle);
	const double rightY = -std::sin(rocket.angle);

	const double forwardProjection = std::abs(forwardX * axis.x + forwardY * axis.y);
	const double rightProjection = std::abs(rightX * axis.x + rightY * axis.y);
	return forwardProjection * (rocket.height / 2.0) + rightProjection * (rocket.width / 2.0);
}

static bool ResolveRocketPairCollision(Rocket& rocketA, Rocket& rocketB)
{
	const Vec2d delta{
		rocketB.position.x - rocketA.position.x,
		rocketB.position.y - rocketA.position.y
	};

	const Vec2d axes[4] = {
		{ std::cos(rocketA.angle), -std::sin(rocketA.angle) },
		{ std::sin(rocketA.angle),  std::cos(rocketA.angle) },
		{ std::cos(rocketB.angle), -std::sin(rocketB.angle) },
		{ std::sin(rocketB.angle),  std::cos(rocketB.angle) }
	};

	double minimumOverlap = std::numeric_limits<double>::max();
	Vec2d collisionNormal{ 1.0, 0.0 };

	for (const Vec2d& axis : axes) {
		const double centreDistance = delta.x * axis.x + delta.y * axis.y;
		const double extentA = ProjectedHalfExtent(rocketA, axis);
		const double extentB = ProjectedHalfExtent(rocketB, axis);
		const double overlap = (extentA + extentB) - std::abs(centreDistance);

		// A separating axis means the two rockets are not overlapping.
		if (overlap <= 0.0) {
			return false;
		}

		if (overlap < minimumOverlap) {
			minimumOverlap = overlap;
			const double directionSign = (centreDistance < 0.0) ? -1.0 : 1.0;
			collisionNormal = { axis.x * directionSign, axis.y * directionSign };
		}
	}

	const double inverseMassA = (rocketA.mass > 0.0) ? (1.0 / rocketA.mass) : 0.0;
	const double inverseMassB = (rocketB.mass > 0.0) ? (1.0 / rocketB.mass) : 0.0;
	const double inverseMassSum = inverseMassA + inverseMassB;
	if (inverseMassSum <= 0.0) {
		return false;
	}

	// Separate the two rockets proportionally to their inverse mass.
	const double separationA = minimumOverlap * (inverseMassA / inverseMassSum);
	const double separationB = minimumOverlap * (inverseMassB / inverseMassSum);
	rocketA.position.x -= collisionNormal.x * separationA;
	rocketA.position.y -= collisionNormal.y * separationA;
	rocketB.position.x += collisionNormal.x * separationB;
	rocketB.position.y += collisionNormal.y * separationB;

	const double relativeSpeedAlongNormal =
		(rocketB.velocity.x - rocketA.velocity.x) * collisionNormal.x +
		(rocketB.velocity.y - rocketA.velocity.y) * collisionNormal.y;

	if (relativeSpeedAlongNormal < 0.0) {
		constexpr double restitution = 0.35;
		const double impulseMagnitude = -(1.0 + restitution) * relativeSpeedAlongNormal / inverseMassSum;
		rocketA.velocity.x -= collisionNormal.x * impulseMagnitude * inverseMassA;
		rocketA.velocity.y -= collisionNormal.y * impulseMagnitude * inverseMassA;
		rocketB.velocity.x += collisionNormal.x * impulseMagnitude * inverseMassB;
		rocketB.velocity.y += collisionNormal.y * impulseMagnitude * inverseMassB;
	}

	return true;
}

void ResolveRocketCollisions(std::vector<Rocket>& rockets, const CelestialBody& planet, const LaunchPad& launchPad)
{
	for (size_t i = 0; i < rockets.size(); ++i) {
		for (size_t j = i + 1; j < rockets.size(); ++j) {
			if (ResolveRocketPairCollision(rockets[i], rockets[j])) {
				ResolvePlanetCollision(rockets[i], planet);
				ResolveLaunchPadCollision(rockets[i], launchPad, planet);
				ResolvePlanetCollision(rockets[j], planet);
				ResolveLaunchPadCollision(rockets[j], launchPad, planet);
			}
		}
	}
}