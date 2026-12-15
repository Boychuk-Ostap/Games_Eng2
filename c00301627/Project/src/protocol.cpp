#include "../include/protocol.h"
#include <cstring>

static void AppendBytes(std::vector<char>& buffer, const void* source, size_t byteCount)
{
	const char* bytes = reinterpret_cast<const char*>(source);
	buffer.insert(buffer.end(), bytes, bytes + byteCount);
}

static bool ReadBytes(const char* data, size_t size, size_t& offset, void* destination, size_t byteCount)
{
	if (offset + byteCount > size) {
		return false;
	}
	std::memcpy(destination, data + offset, byteCount);
	offset += byteCount;
	return true;
}

static bool ReadExpectedType(const char* data, size_t size, size_t& offset, MessageType expectedType)
{
	uint8_t rawType = 0;
	if (!ReadBytes(data, size, offset, &rawType, sizeof(rawType))) {
		return false;
	}
	return rawType == static_cast<uint8_t>(expectedType);
}

std::vector<char> SerialiseWelcome(uint32_t playerId)
{
	std::vector<char> buffer;
	const uint8_t type = static_cast<uint8_t>(MessageType::Welcome);
	AppendBytes(buffer, &type, sizeof(type));
	AppendBytes(buffer, &playerId, sizeof(playerId));
	return buffer;
}

bool DeserialiseWelcome(const char* data, size_t size, uint32_t& outPlayerId)
{
	size_t offset = 0;
	if (!ReadExpectedType(data, size, offset, MessageType::Welcome)) {
		return false;
	}
	return ReadBytes(data, size, offset, &outPlayerId, sizeof(outPlayerId));
}

std::vector<char> SerialisePlayerInput(const PlayerInputMessage& input)
{
	std::vector<char> buffer;
	const uint8_t type = static_cast<uint8_t>(MessageType::PlayerInput);
	AppendBytes(buffer, &type, sizeof(type));
	AppendBytes(buffer, &input.throttleDirection, sizeof(input.throttleDirection));
	AppendBytes(buffer, &input.steerDirection, sizeof(input.steerDirection));
	return buffer;
}

bool DeserialisePlayerInput(const char* data, size_t size, PlayerInputMessage& outInput)
{
	size_t offset = 0;
	if (!ReadExpectedType(data, size, offset, MessageType::PlayerInput)) {
		return false;
	}
	if (!ReadBytes(data, size, offset, &outInput.throttleDirection, sizeof(outInput.throttleDirection))) {
		return false;
	}
	if (!ReadBytes(data, size, offset, &outInput.steerDirection, sizeof(outInput.steerDirection))) {
		return false;
	}

	const bool validThrottle = outInput.throttleDirection >= -1 && outInput.throttleDirection <= 1;
	const bool validSteer = outInput.steerDirection >= -1 && outInput.steerDirection <= 1;
	return validThrottle && validSteer;
}

std::vector<char> SerialiseWorldSnapshot(const WorldSnapshotMessage& snapshot)
{
	std::vector<char> buffer;
	const uint8_t type = static_cast<uint8_t>(MessageType::WorldSnapshot);
	AppendBytes(buffer, &type, sizeof(type));
	AppendBytes(buffer, &snapshot.timeScale, sizeof(snapshot.timeScale));
	AppendBytes(buffer, &snapshot.moonPosition, sizeof(snapshot.moonPosition));
	AppendBytes(buffer, &snapshot.moonVelocity, sizeof(snapshot.moonVelocity));

	const uint32_t rocketCount = static_cast<uint32_t>(snapshot.rockets.size());
	AppendBytes(buffer, &rocketCount, sizeof(rocketCount));

	for (const NetworkRocketState& rocket : snapshot.rockets) {
		const uint8_t groundedFlag = rocket.isGrounded ? 1 : 0;
		AppendBytes(buffer, &rocket.playerId, sizeof(rocket.playerId));
		AppendBytes(buffer, &rocket.position, sizeof(rocket.position));
		AppendBytes(buffer, &rocket.velocity, sizeof(rocket.velocity));
		AppendBytes(buffer, &rocket.angle, sizeof(rocket.angle));
		AppendBytes(buffer, &rocket.angularVelocity, sizeof(rocket.angularVelocity));
		AppendBytes(buffer, &rocket.throttle, sizeof(rocket.throttle));
		AppendBytes(buffer, &rocket.gimbalAngle, sizeof(rocket.gimbalAngle));
		AppendBytes(buffer, &groundedFlag, sizeof(groundedFlag));
	}

	return buffer;
}

bool DeserialiseWorldSnapshot(const char* data, size_t size, WorldSnapshotMessage& outSnapshot)
{
	size_t offset = 0;
	if (!ReadExpectedType(data, size, offset, MessageType::WorldSnapshot)) {
		return false;
	}
	if (!ReadBytes(data, size, offset, &outSnapshot.timeScale, sizeof(outSnapshot.timeScale)) ||
		!ReadBytes(data, size, offset, &outSnapshot.moonPosition, sizeof(outSnapshot.moonPosition)) ||
		!ReadBytes(data, size, offset, &outSnapshot.moonVelocity, sizeof(outSnapshot.moonVelocity))) {
		return false;
	}

	uint32_t rocketCount = 0;
	if (!ReadBytes(data, size, offset, &rocketCount, sizeof(rocketCount)) || rocketCount > MAX_PLAYERS) {
		return false;
	}

	outSnapshot.rockets.clear();
	outSnapshot.rockets.reserve(rocketCount);

	for (uint32_t i = 0; i < rocketCount; ++i) {
		NetworkRocketState rocket{};
		uint8_t groundedFlag = 0;
		if (!ReadBytes(data, size, offset, &rocket.playerId, sizeof(rocket.playerId)) ||
			!ReadBytes(data, size, offset, &rocket.position, sizeof(rocket.position)) ||
			!ReadBytes(data, size, offset, &rocket.velocity, sizeof(rocket.velocity)) ||
			!ReadBytes(data, size, offset, &rocket.angle, sizeof(rocket.angle)) ||
			!ReadBytes(data, size, offset, &rocket.angularVelocity, sizeof(rocket.angularVelocity)) ||
			!ReadBytes(data, size, offset, &rocket.throttle, sizeof(rocket.throttle)) ||
			!ReadBytes(data, size, offset, &rocket.gimbalAngle, sizeof(rocket.gimbalAngle)) ||
			!ReadBytes(data, size, offset, &groundedFlag, sizeof(groundedFlag))) {
			return false;
		}
		rocket.isGrounded = (groundedFlag != 0);
		outSnapshot.rockets.push_back(rocket);
	}

	return true;
}