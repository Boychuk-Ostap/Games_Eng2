#include "../include/earth.h"
#include "../include/protocol.h"
#include "../include/rocket.h"
#include "../include/moon.h"

#include <cmath>
#include <iostream>
#include <string>
#include <windows.h>
#include <iterator>


bool Near(double actual, double expected)
{
    return std::abs(actual - expected) <= 1e-9;
}

bool SameVector(const Vec2d& actual, const Vec2d& expected)
{
    return actual.x == expected.x && actual.y == expected.y;
}

bool GravityFollowsInverseSquareLaw()
{
    const CelestialBody earth = CreateEarth();
    const Vec2d nearEarth = CalculateGravityAcceleration({ earth.radius, 0.0 }, earth);
    const Vec2d fartherAway = CalculateGravityAcceleration({ earth.radius * 2.0, 0.0 }, earth);
    const Vec2d atCentre = CalculateGravityAcceleration(earth.position, earth);

    return nearEarth.x < 0.0 && Near(nearEarth.y, 0.0) &&
        Near(fartherAway.x, nearEarth.x / 4.0) && Near(fartherAway.y, 0.0) &&
        SameVector(atCentre, { 0.0, 0.0 });
}

bool RocketLaunchesAndReturnsToPad()
{
    const CelestialBody earth = CreateEarth();
    const LaunchPad pad = CreateLaunchPad(earth);
    Rocket rocket = CreateRocketOnPad(pad);
    const double restingHeight = pad.position.y + pad.height + rocket.height / 2.0;
    constexpr double timeStep = 0.1;

    UpdateRocketFlight(rocket, earth, pad, timeStep);
    if (!rocket.isGrounded || !Near(rocket.position.y, restingHeight)) {
        return false;
    }

    rocket.engine.throttle = 1.0;
    UpdateRocketFlight(rocket, earth, pad, timeStep);
    if (rocket.isGrounded || rocket.position.y <= restingHeight || rocket.velocity.y <= 0.0) {
        return false;
    }

    rocket.engine.throttle = 0.0;
    for (int step = 0; step < 30 && !rocket.isGrounded; ++step) {
        UpdateRocketFlight(rocket, earth, pad, timeStep);
    }

    return rocket.isGrounded && Near(rocket.position.y, restingHeight) &&
        Near(rocket.velocity.y, 0.0);
}

bool OverlappingRocketsSeparate()
{
    const CelestialBody earth = CreateEarth();
    const LaunchPad pad = CreateLaunchPad(earth);
    std::vector<Rocket> rockets{
        CreateRocketOnPad(pad, 1, -4.0),
        CreateRocketOnPad(pad, 2, 4.0)
    };

    for (Rocket& rocket : rockets) {
        rocket.position.y += 100.0;
    }
    rockets[0].velocity.x = 2.0;
    rockets[1].velocity.x = -2.0;

    ResolveRocketCollisions(rockets, earth, pad);
    const double separation = rockets[1].position.x - rockets[0].position.x;
    return Near(separation, 10.0) &&
        Near(rockets[0].velocity.x, -0.7) && Near(rockets[1].velocity.x, 0.7);
}

bool SnapshotRoundTripPreservesAllFields()
{
    const WorldSnapshotMessage sent{
        10.0,{ 100.0, 200.0 },{ 3.0, 4.0 },
        {
            { 1,{ 10.0, 20.0 },{ 1.0, 2.0 }, 0.25, 0.5, 0.75, -0.125, false },
            { 2,{ 30.0, 40.0 },{ 0.0, 0.0 }, 0.0, 0.0, 0.0, 0.0, true }
        }
    };
    const auto packet = SerialiseWorldSnapshot(sent);
    WorldSnapshotMessage received{};

    if (!DeserialiseWorldSnapshot(packet.data(), packet.size(), received) ||
        received.timeScale != sent.timeScale ||
        !SameVector(received.moonPosition, sent.moonPosition) ||
        !SameVector(received.moonVelocity, sent.moonVelocity) ||
        received.rockets.size() != sent.rockets.size()) {
        return false;
    }

    for (std::size_t i = 0; i < sent.rockets.size(); ++i) {
        const auto& actual = received.rockets[i];
        const auto& expected = sent.rockets[i];
        if (actual.playerId != expected.playerId ||
            !SameVector(actual.position, expected.position) ||
            !SameVector(actual.velocity, expected.velocity) ||
            actual.angle != expected.angle || actual.angularVelocity != expected.angularVelocity ||
            actual.throttle != expected.throttle || actual.gimbalAngle != expected.gimbalAngle ||
            actual.isGrounded != expected.isGrounded) {
            return false;
        }
    }
    return true;
}

bool TruncatedSnapshotIsRejected()
{
    WorldSnapshotMessage sent{};
    sent.rockets.push_back({});
    auto packet = SerialiseWorldSnapshot(sent);
    packet.pop_back(); // Remove the rocket's grounded flag.

    WorldSnapshotMessage received{};
    return !DeserialiseWorldSnapshot(packet.data(), packet.size(), received);
}

bool MoonOrbitStaysWithinDistanceBand()
{
    const CelestialBody earth = CreateEarth();
    CelestialBody moon = CreateMoon();
    const double startingDistance = Distance(moon.position, earth.position);
    constexpr double allowedDrift = 0.03; // Regression tolerance for this test.
    constexpr int timeStep = 60;
    constexpr int simulationDuration = 30 * 24 * 60 * 60;
    bool reachedFarSide = false;

    for (int elapsedSeconds = 0; elapsedSeconds < simulationDuration; elapsedSeconds += timeStep) {
        UpdateOrbit(moon, earth, timeStep);
        const double currentDistance = Distance(moon.position, earth.position);

        if (!std::isfinite(currentDistance) ||
            std::abs(currentDistance - startingDistance) > startingDistance * allowedDrift) {
            return false;
        }

        if (moon.position.x < earth.position.x) {
            reachedFarSide = true;
        }
    }

    return reachedFarSide && moon.position.x > earth.position.x;
}

bool NonPositiveTimeStepLeavesRocketUnchanged()
{
    const CelestialBody earth = CreateEarth();
    const LaunchPad pad = CreateLaunchPad(earth);
    Rocket rocket = CreateRocketOnPad(pad);
    rocket.position.y += 100.0;
    rocket.velocity = { 2.0, 3.0 };
    rocket.angularVelocity = 0.25;
    rocket.engine.throttle = 1.0;
    rocket.isGrounded = false;
    const Rocket initial = rocket;

    for (double timeStep : { 0.0, -0.5 }) {
        UpdateRocketFlight(rocket, earth, pad, timeStep);
        if (!SameVector(rocket.position, initial.position) ||
            !SameVector(rocket.velocity, initial.velocity) ||
            rocket.angle != initial.angle ||
            rocket.angularVelocity != initial.angularVelocity ||
            rocket.isGrounded != initial.isGrounded) {
            return false;
        }
    }

    return true;
}

bool RocketLandsOnEarthAwayFromPad()
{
    const CelestialBody earth = CreateEarth();
    const LaunchPad pad = CreateLaunchPad(earth);
    Rocket rocket = CreateRocketOnPad(pad);
    const double halfWidth = rocket.width / 2.0;

    // At the equator, the upright rocket contacts Earth side-on.
    rocket.position = { earth.position.x + earth.radius + halfWidth + 1.0, earth.position.y };
    rocket.velocity = { -20.0, 0.0 };
    rocket.isGrounded = false;
    UpdateRocketFlight(rocket, earth, pad, 0.1);

    return rocket.isGrounded &&
        Near(AltitudeAboveEarth(rocket.position, earth), halfWidth) &&
        SameVector(rocket.velocity, { 0.0, 0.0 });
}

bool ValidPlayerInputRoundTrips()
{
    constexpr int8_t validDirections[]{ -1, 0, 1 };

    for (int8_t throttleDirection : validDirections) {
        for (int8_t steerDirection : validDirections) {
            const auto packet = SerialisePlayerInput({ throttleDirection, steerDirection });
            PlayerInputMessage received{};

            if (!DeserialisePlayerInput(packet.data(), packet.size(), received) ||
                received.throttleDirection != throttleDirection ||
                received.steerDirection != steerDirection) {
                return false;
            }
        }
    }

    return true;
}

bool OutOfRangePlayerInputIsRejected()
{
    const PlayerInputMessage invalidInputs[]{ { -2, 0 },{ 2, 0 },{ 0, -2 },{ 0, 2 } };

    for (const PlayerInputMessage& input : invalidInputs) {
        const auto packet = SerialisePlayerInput(input);
        PlayerInputMessage received{};
        if (DeserialisePlayerInput(packet.data(), packet.size(), received)) {
            return false;
        }
    }

    return true;
}

bool CameraTargetMapsToScreenCentre();
bool CameraCoordinatesRoundTrip();
bool CameraZoomClampsAndKeepsCursorAnchor();

std::vector<Rocket> CreateAirborneRocketPair(const LaunchPad& pad, double edgeGap)
{
    std::vector<Rocket> rockets{ CreateRocketOnPad(pad, 1), CreateRocketOnPad(pad, 2) };
    rockets[1].position.x += (rockets[0].width + rockets[1].width) / 2.0 + edgeGap;

    for (Rocket& rocket : rockets) {
        rocket.position.y += 100.0;
        rocket.isGrounded = false;
    }
    return rockets;
}

bool NonOverlappingRocketsStayUnchanged(double edgeGap)
{
    const CelestialBody earth = CreateEarth();
    const LaunchPad pad = CreateLaunchPad(earth);
    auto rockets = CreateAirborneRocketPair(pad, edgeGap);
    rockets[0].velocity.x = 2.0;
    rockets[1].velocity.x = -2.0;
    const auto before = rockets;

    ResolveRocketCollisions(rockets, earth, pad);
    for (std::size_t i = 0; i < rockets.size(); ++i) {
        if (!SameVector(rockets[i].position, before[i].position) ||
            !SameVector(rockets[i].velocity, before[i].velocity)) {
            return false;
        }
    }
    return true;
}

bool RocketsMovingApartDoNotBounce()
{
    const CelestialBody earth = CreateEarth();
    const LaunchPad pad = CreateLaunchPad(earth);
    auto rockets = CreateAirborneRocketPair(pad, -2.0);
    rockets[0].velocity.x = -2.0;
    rockets[1].velocity.x = 2.0;

    ResolveRocketCollisions(rockets, earth, pad);
    const double separation = rockets[1].position.x - rockets[0].position.x;
    return Near(separation, rockets[0].width) &&
        Near(rockets[0].velocity.x, -2.0) && Near(rockets[1].velocity.x, 2.0);
}

bool WelcomePreservesPlayerId()
{
    constexpr uint32_t assignedId = 256;
    const auto packet = SerialiseWelcome(assignedId);
    uint32_t receivedId = 0;

    return DeserialiseWelcome(packet.data(), packet.size(), receivedId) &&
        receivedId == assignedId;
}

bool WelcomeIsNotAcceptedAsPlayerInput()
{
    const auto packet = SerialiseWelcome(256);
    PlayerInputMessage received{};
    return !DeserialisePlayerInput(packet.data(), packet.size(), received);
}

bool TruncatedPlayerInputIsRejected()
{
    auto packet = SerialisePlayerInput({ 1, -1 });
    packet.pop_back(); // Remove the steering byte.
    PlayerInputMessage received{};
    return !DeserialisePlayerInput(packet.data(), packet.size(), received);
}

int ReportTest(const char* name, bool passed)
{
    std::cout << (passed ? "PASS " : "FAIL ") << name << '\n';
    return passed ? 0 : 1;
}

int RunTests()
{
    struct TestCase {
        const char* name;
        bool (*run)();
    };

    const TestCase testCases[]{
        { "PH-01: Gravity", GravityFollowsInverseSquareLaw },
        { "PH-02: Moon orbit over 30 simulated days", MoonOrbitStaysWithinDistanceBand },
        { "FL-03: Launch and return to pad", RocketLaunchesAndReturnsToPad },
        { "FL-04: Non-positive flight time step", NonPositiveTimeStepLeavesRocketUnchanged },
        { "FL-05: Contact with Earth away from pad", RocketLandsOnEarthAwayFromPad },
        { "COL-01: Rocket collision", OverlappingRocketsSeparate },
        { "COL-02: Separated rockets are unchanged", [] { return NonOverlappingRocketsStayUnchanged(10.0); } },
        { "COL-03: Touching rockets do not bounce", [] { return NonOverlappingRocketsStayUnchanged(0.0); } },
        { "COL-04: Rockets moving apart do not bounce", RocketsMovingApartDoNotBounce },
        { "PRO-01: Snapshot round trip", SnapshotRoundTripPreservesAllFields },
        { "PRO-02: Truncated snapshot", TruncatedSnapshotIsRejected },
        { "PRO-03: Valid player input round trips", ValidPlayerInputRoundTrips },
        { "PRO-04: Out-of-range player input is rejected", OutOfRangePlayerInputIsRejected },
        { "PRO-05: Welcome preserves player ID", WelcomePreservesPlayerId },
        { "PRO-06: Welcome is not player input", WelcomeIsNotAcceptedAsPlayerInput },
        { "PRO-07: Truncated player input is rejected", TruncatedPlayerInputIsRejected },
        { "CAM-01: Target maps to screen centre", CameraTargetMapsToScreenCentre },
        { "CAM-02: World and screen coordinates", CameraCoordinatesRoundTrip },
        { "CAM-03: Zoom limits and cursor anchor", CameraZoomClampsAndKeepsCursorAnchor }
    };

    int failures = 0;
    for (const TestCase& testCase : testCases) {
        failures += ReportTest(testCase.name, testCase.run());
    }

    std::cout << failures << " of " << std::size(testCases) << " tests failed.\n";
    return failures == 0 ? 0 : 1;
}

bool LaunchTestsInNewConsole()
{
    std::wstring executablePath(32768, L'\0');
    const DWORD pathLength = GetModuleFileNameW(
        nullptr, executablePath.data(), static_cast<DWORD>(executablePath.size()));

    if (pathLength == 0 || pathLength >= executablePath.size()) {
        return false;
    }
    executablePath.resize(pathLength);

    std::wstring commandLine = L"\"" + executablePath + L"\" --test-console";
    wchar_t consoleTitle[] = L"Houston - Test Results";

    STARTUPINFOW startupInfo{};
    startupInfo.cb = sizeof(startupInfo);
    startupInfo.lpTitle = consoleTitle;
    PROCESS_INFORMATION processInfo{};

    if (!CreateProcessW(executablePath.c_str(), commandLine.data(),
        nullptr, nullptr, FALSE, CREATE_NEW_CONSOLE,
        nullptr, nullptr, &startupInfo, &processInfo)) {
        return false;
    }

    CloseHandle(processInfo.hThread);
    CloseHandle(processInfo.hProcess);
    return true;
}