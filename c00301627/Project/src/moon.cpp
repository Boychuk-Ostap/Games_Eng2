#include "../include/moon.h"

CelestialBody CreateMoon()
{
    CelestialBody moon{};
    moon.position = { 3.844e8, 0.0 };
    moon.velocity = { 0.0, 1022.0 };
    moon.mass = 7.342e22;
    moon.radius = 1.737e6;
    return moon;
}
