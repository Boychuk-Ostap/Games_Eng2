#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "protocol.h"

constexpr uint16_t DEFAULT_SERVER_PORT = 54000;
constexpr uintptr_t INVALID_SOCKET_HANDLE = ~static_cast<uintptr_t>(0);

enum class NetworkRole {
	Offline,
	Host,
	Connecting,
	Client
};

struct ClientConnection {
	uintptr_t socketHandle = INVALID_SOCKET_HANDLE;
	uint32_t playerId = 0;
	PlayerInputMessage latestInput{ 0, 0 };
	std::vector<char> receiveBuffer;
	std::vector<char> sendBuffer;
};

class NetworkSession {
public:
	NetworkSession();
	~NetworkSession();

	bool StartHost(uint16_t port = DEFAULT_SERVER_PORT);
	bool ConnectToHost(const std::string& ipAddress, uint16_t port = DEFAULT_SERVER_PORT);
	void Disconnect();
	void Update(double frameTime);

	void BroadcastSnapshot(const WorldSnapshotMessage& snapshot);
	void SendPlayerInput(const PlayerInputMessage& input);

	NetworkRole GetRole() const { return role; }
	uint32_t GetLocalPlayerId() const { return localPlayerId; }
	const std::string& GetHostAddress() const { return hostAddress; }
	const std::string& GetStatusMessage() const { return statusMessage; }
	std::vector<uint32_t> GetConnectedClientIds() const;
	PlayerInputMessage GetClientInput(uint32_t playerId) const;
	bool ConsumeLatestSnapshot(WorldSnapshotMessage& outSnapshot);

private:
	void UpdateHost();
	void UpdateConnecting(double frameTime);
	void UpdateClient();
	void ResetConnectionState();

	bool isWinsockReady = false;
	NetworkRole role = NetworkRole::Offline;
	uint32_t localPlayerId = 1;
	uint32_t nextClientId = 2;

	uintptr_t listenSocket = INVALID_SOCKET_HANDLE;
	std::vector<ClientConnection> clients;

	uintptr_t serverSocket = INVALID_SOCKET_HANDLE;
	std::vector<char> clientReceiveBuffer;
	std::vector<char> clientSendBuffer;
	double connectElapsedTime = 0.0;

	bool hasLatestSnapshot = false;
	WorldSnapshotMessage latestSnapshot{};

	std::string hostAddress;
	std::string statusMessage = "Offline";
};