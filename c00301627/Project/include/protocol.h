#pragma once
#include <cstdint>
#include <vector>
#include "physics.h"

constexpr uint32_t MAX_PLAYERS = 2;

enum class MessageType : uint8_t {
	Welcome = 1,
	PlayerInput = 2,
	WorldSnapshot = 3
};

struct PlayerInputMessage {
	int8_t throttleDirection;
	int8_t steerDirection;
};

struct NetworkRocketState {
	uint32_t playerId;
	Vec2d position;
	Vec2d velocity;
	double angle;
	double angularVelocity;
	double throttle;
	double gimbalAngle;
	bool isGrounded;
};

struct WorldSnapshotMessage {
	double timeScale;
	Vec2d moonPosition;
	Vec2d moonVelocity;
	std::vector<NetworkRocketState> rockets;
};

std::vector<char> SerialiseWelcome(uint32_t playerId);
bool DeserialiseWelcome(const char* data, size_t size, uint32_t& outPlayerId);
std::vector<char> SerialisePlayerInput(const PlayerInputMessage& input);
bool DeserialisePlayerInput(const char* data, size_t size, PlayerInputMessage& outInput);
std::vector<char> SerialiseWorldSnapshot(const WorldSnapshotMessage& snapshot);
bool DeserialiseWorldSnapshot(const char* data, size_t size, WorldSnapshotMessage& outSnapshot);