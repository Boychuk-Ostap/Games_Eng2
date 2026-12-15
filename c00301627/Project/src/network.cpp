#include "../include/network.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstring>

#pragma comment(lib, "Ws2_32.lib")

constexpr uint32_t MAX_PACKET_BODY_SIZE = 4096;
constexpr double CONNECT_TIMEOUT_SECONDS = 5.0;

static SOCKET ToSocket(uintptr_t handle)
{
	return static_cast<SOCKET>(handle);
}

static uintptr_t FromSocket(SOCKET sock)
{
	return static_cast<uintptr_t>(sock);
}

static void CloseSocketHandle(uintptr_t& handle)
{
	if (handle != INVALID_SOCKET_HANDLE) {
		closesocket(ToSocket(handle));
		handle = INVALID_SOCKET_HANDLE;
	}
}

static bool ConfigureSocket(SOCKET sock)
{
	u_long nonBlockingMode = 1;
	if (ioctlsocket(sock, FIONBIO, &nonBlockingMode) == SOCKET_ERROR) {
		return false;
	}
	// Disable Nagle's algorithm so small real-time packets are sent immediately.
	const int noDelay = 1;
	setsockopt(sock, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&noDelay), sizeof(noDelay));
	return true;
}

static std::string DetectLocalIpAddress()
{
	SOCKET probeSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (probeSocket == INVALID_SOCKET) {
		return "127.0.0.1";
	}

	// UDP connect checks the OS routing table without sending any network traffic.
	sockaddr_in remoteAddress{};
	remoteAddress.sin_family = AF_INET;
	remoteAddress.sin_port = htons(53);
	inet_pton(AF_INET, "8.8.8.8", &remoteAddress.sin_addr);

	std::string localIp = "127.0.0.1";
	if (connect(probeSocket, reinterpret_cast<const sockaddr*>(&remoteAddress), sizeof(remoteAddress)) == 0) {
		sockaddr_in localAddress{};
		int addressLength = sizeof(localAddress);
		if (getsockname(probeSocket, reinterpret_cast<sockaddr*>(&localAddress), &addressLength) == 0) {
			char ipText[INET_ADDRSTRLEN]{};
			if (inet_ntop(AF_INET, &localAddress.sin_addr, ipText, sizeof(ipText)) != nullptr) {
				localIp = ipText;
			}
		}
	}

	closesocket(probeSocket);
	return localIp;
}

static void QueueFramedPacket(std::vector<char>& sendBuffer, const std::vector<char>& body)
{
	const uint32_t bodySize = static_cast<uint32_t>(body.size());
	const char* sizeBytes = reinterpret_cast<const char*>(&bodySize);
	sendBuffer.insert(sendBuffer.end(), sizeBytes, sizeBytes + sizeof(bodySize));
	sendBuffer.insert(sendBuffer.end(), body.begin(), body.end());
}

static bool FlushSendBuffer(uintptr_t socketHandle, std::vector<char>& sendBuffer)
{
	while (!sendBuffer.empty()) {
		const int bytesSent = send(ToSocket(socketHandle), sendBuffer.data(), static_cast<int>(sendBuffer.size()), 0);
		if (bytesSent > 0) {
			sendBuffer.erase(sendBuffer.begin(), sendBuffer.begin() + bytesSent);
			continue;
		}
		if (bytesSent == SOCKET_ERROR && WSAGetLastError() == WSAEWOULDBLOCK) {
			return true; // Socket buffer is temporarily full,  retry next frame.
		}
		return false;
	}
	return true;
}

static bool ReceiveIntoBuffer(uintptr_t socketHandle, std::vector<char>& receiveBuffer)
{
	char chunk[1024];
	while (true) {
		const int bytesRead = recv(ToSocket(socketHandle), chunk, sizeof(chunk), 0);
		if (bytesRead > 0) {
			receiveBuffer.insert(receiveBuffer.end(), chunk, chunk + bytesRead);
			continue;
		}
		if (bytesRead == 0) {
			return false; // Peer closed the connection cleanly.
		}
		if (WSAGetLastError() == WSAEWOULDBLOCK) {
			return true; // No more data waiting right now.
		}
		return false;
	}
}

static bool ExtractNextPacket(std::vector<char>& receiveBuffer, std::vector<char>& outBody, bool& outInvalidPacket)
{
	outInvalidPacket = false;
	if (receiveBuffer.size() < sizeof(uint32_t)) {
		return false;
	}

	uint32_t bodySize = 0;
	std::memcpy(&bodySize, receiveBuffer.data(), sizeof(bodySize));
	if (bodySize == 0 || bodySize > MAX_PACKET_BODY_SIZE) {
		outInvalidPacket = true;
		return false;
	}

	const size_t totalPacketSize = sizeof(uint32_t) + bodySize;
	if (receiveBuffer.size() < totalPacketSize) {
		return false;
	}

	outBody.assign(receiveBuffer.begin() + sizeof(uint32_t), receiveBuffer.begin() + totalPacketSize);
	receiveBuffer.erase(receiveBuffer.begin(), receiveBuffer.begin() + totalPacketSize);
	return true;
}

NetworkSession::NetworkSession()
{
	WSADATA wsaData{};
	if (WSAStartup(MAKEWORD(2, 2), &wsaData) == 0) {
		isWinsockReady = true;
	}
	else {
		statusMessage = "Winsock initialisation failed";
	}
}

NetworkSession::~NetworkSession()
{
	ResetConnectionState();
	if (isWinsockReady) {
		WSACleanup();
	}
}

void NetworkSession::ResetConnectionState()
{
	for (ClientConnection& client : clients) {
		CloseSocketHandle(client.socketHandle);
	}
	clients.clear();

	CloseSocketHandle(listenSocket);
	CloseSocketHandle(serverSocket);
	clientReceiveBuffer.clear();
	clientSendBuffer.clear();
	hasLatestSnapshot = false;
	connectElapsedTime = 0.0;
	role = NetworkRole::Offline;
	localPlayerId = 1;
	nextClientId = 2;
	hostAddress.clear();
}

void NetworkSession::Disconnect()
{
	ResetConnectionState();
	statusMessage = "Offline";
}

bool NetworkSession::StartHost(uint16_t port)
{
	if (!isWinsockReady) {
		statusMessage = "Winsock not ready";
		return false;
	}

	ResetConnectionState();

	SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (sock == INVALID_SOCKET) {
		statusMessage = "Failed to create server socket";
		return false;
	}

	const int reuseAddress = 1;
	setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuseAddress), sizeof(reuseAddress));

	sockaddr_in bindAddress{};
	bindAddress.sin_family = AF_INET;
	bindAddress.sin_addr.s_addr = INADDR_ANY;
	bindAddress.sin_port = htons(port);

	if (bind(sock, reinterpret_cast<const sockaddr*>(&bindAddress), sizeof(bindAddress)) == SOCKET_ERROR) {
		closesocket(sock);
		statusMessage = "Port already in use";
		return false;
	}

	if (listen(sock, SOMAXCONN) == SOCKET_ERROR || !ConfigureSocket(sock)) {
		closesocket(sock);
		statusMessage = "Failed to start listening";
		return false;
	}

	listenSocket = FromSocket(sock);
	role = NetworkRole::Host;
	localPlayerId = 1;
	hostAddress = DetectLocalIpAddress() + ":" + std::to_string(port);
	statusMessage = "Hosting on " + hostAddress;
	return true;
}

bool NetworkSession::ConnectToHost(const std::string& ipAddress, uint16_t port)
{
	if (!isWinsockReady) {
		statusMessage = "Winsock not ready";
		return false;
	}

	ResetConnectionState();

	sockaddr_in targetAddress{};
	targetAddress.sin_family = AF_INET;
	targetAddress.sin_port = htons(port);
	if (inet_pton(AF_INET, ipAddress.c_str(), &targetAddress.sin_addr) != 1) {
		statusMessage = "Invalid IP address";
		return false;
	}

	SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (sock == INVALID_SOCKET || !ConfigureSocket(sock)) {
		if (sock != INVALID_SOCKET) {
			closesocket(sock);
		}
		statusMessage = "Failed to create client socket";
		return false;
	}

	const int connectResult = connect(sock, reinterpret_cast<const sockaddr*>(&targetAddress), sizeof(targetAddress));
	if (connectResult == SOCKET_ERROR && WSAGetLastError() != WSAEWOULDBLOCK) {
		closesocket(sock);
		statusMessage = "Could not reach server";
		return false;
	}

	serverSocket = FromSocket(sock);
	role = NetworkRole::Connecting;
	localPlayerId = 0;
	hostAddress = ipAddress + ":" + std::to_string(port);
	statusMessage = "Connecting to " + hostAddress + "...";
	return true;
}

void NetworkSession::Update(double frameTime)
{
	if (role == NetworkRole::Host) {
		UpdateHost();
	}
	else if (role == NetworkRole::Connecting) {
		UpdateConnecting(frameTime);
	}
	else if (role == NetworkRole::Client) {
		UpdateClient();
	}
}

void NetworkSession::UpdateHost()
{
	while (true) {
		SOCKET accepted = accept(ToSocket(listenSocket), nullptr, nullptr);
		if (accepted == INVALID_SOCKET) {
			break;
		}

		if (clients.size() + 1 >= MAX_PLAYERS || !ConfigureSocket(accepted)) {
			closesocket(accepted);
			continue;
		}

		ClientConnection connection{};
		connection.socketHandle = FromSocket(accepted);
		connection.playerId = nextClientId++;
		QueueFramedPacket(connection.sendBuffer, SerialiseWelcome(connection.playerId));
		clients.push_back(connection);
		statusMessage = "Hosting on " + hostAddress + " (" + std::to_string(clients.size() + 1) + " players)";
	}

	for (size_t i = 0; i < clients.size(); ) {
		ClientConnection& client = clients[i];
		bool isAlive = ReceiveIntoBuffer(client.socketHandle, client.receiveBuffer);

		std::vector<char> packetBody;
		bool invalidPacket = false;
		while (isAlive && ExtractNextPacket(client.receiveBuffer, packetBody, invalidPacket)) {
			PlayerInputMessage input{};
			if (DeserialisePlayerInput(packetBody.data(), packetBody.size(), input)) {
				client.latestInput = input;
			}
		}
		if (invalidPacket) {
			isAlive = false;
		}
		if (isAlive) {
			isAlive = FlushSendBuffer(client.socketHandle, client.sendBuffer);
		}

		if (!isAlive) {
			CloseSocketHandle(client.socketHandle);
			clients.erase(clients.begin() + i);
			statusMessage = "Hosting on " + hostAddress + " (" + std::to_string(clients.size() + 1) + " players)";
			continue;
		}
		++i;
	}
}

void NetworkSession::UpdateConnecting(double frameTime)
{
	connectElapsedTime += frameTime;
	if (connectElapsedTime >= CONNECT_TIMEOUT_SECONDS) {
		ResetConnectionState();
		statusMessage = "Connection timed out";
		return;
	}

	SOCKET sock = ToSocket(serverSocket);
	fd_set writeSet{};
	fd_set errorSet{};
	FD_ZERO(&writeSet);
	FD_ZERO(&errorSet);
	FD_SET(sock, &writeSet);
	FD_SET(sock, &errorSet);

	timeval immediateTimeout{ 0, 0 };
	const int readyCount = select(0, nullptr, &writeSet, &errorSet, &immediateTimeout);
	if (readyCount <= 0) {
		return;
	}

	if (FD_ISSET(sock, &errorSet)) {
		ResetConnectionState();
		statusMessage = "Server refused connection";
		return;
	}

	if (FD_ISSET(sock, &writeSet)) {
		int socketError = 0;
		int errorLength = sizeof(socketError);
		getsockopt(sock, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&socketError), &errorLength);
		if (socketError != 0) {
			ResetConnectionState();
			statusMessage = "Could not connect to server";
			return;
		}

		role = NetworkRole::Client;
		statusMessage = "Connected to " + hostAddress;
	}
}

void NetworkSession::UpdateClient()
{
	bool isAlive = ReceiveIntoBuffer(serverSocket, clientReceiveBuffer);

	std::vector<char> packetBody;
	bool invalidPacket = false;
	while (isAlive && ExtractNextPacket(clientReceiveBuffer, packetBody, invalidPacket)) {
		if (packetBody.empty()) {
			continue;
		}

		const MessageType messageType = static_cast<MessageType>(packetBody[0]);
		if (messageType == MessageType::Welcome) {
			uint32_t assignedId = 0;
			if (DeserialiseWelcome(packetBody.data(), packetBody.size(), assignedId)) {
				localPlayerId = assignedId;
				statusMessage = "Connected as Player " + std::to_string(localPlayerId);
			}
		}
		else if (messageType == MessageType::WorldSnapshot) {
			WorldSnapshotMessage snapshot{};
			if (DeserialiseWorldSnapshot(packetBody.data(), packetBody.size(), snapshot)) {
				latestSnapshot = snapshot;
				hasLatestSnapshot = true;
			}
		}
	}

	if (invalidPacket) {
		isAlive = false;
	}
	if (isAlive) {
		isAlive = FlushSendBuffer(serverSocket, clientSendBuffer);
	}

	if (!isAlive) {
		ResetConnectionState();
		statusMessage = "Disconnected from server";
	}
}

void NetworkSession::BroadcastSnapshot(const WorldSnapshotMessage& snapshot)
{
	if (role != NetworkRole::Host || clients.empty()) {
		return;
	}

	const std::vector<char> packetBody = SerialiseWorldSnapshot(snapshot);
	for (ClientConnection& client : clients) {
		QueueFramedPacket(client.sendBuffer, packetBody);
	}
}

void NetworkSession::SendPlayerInput(const PlayerInputMessage& input)
{
	if (role != NetworkRole::Client) {
		return;
	}
	QueueFramedPacket(clientSendBuffer, SerialisePlayerInput(input));
}

std::vector<uint32_t> NetworkSession::GetConnectedClientIds() const
{
	std::vector<uint32_t> ids;
	ids.reserve(clients.size());
	for (const ClientConnection& client : clients) {
		ids.push_back(client.playerId);
	}
	return ids;
}

PlayerInputMessage NetworkSession::GetClientInput(uint32_t playerId) const
{
	for (const ClientConnection& client : clients) {
		if (client.playerId == playerId) {
			return client.latestInput;
		}
	}
	return PlayerInputMessage{ 0, 0 };
}

bool NetworkSession::ConsumeLatestSnapshot(WorldSnapshotMessage& outSnapshot)
{
	if (!hasLatestSnapshot) {
		return false;
	}
	outSnapshot = latestSnapshot;
	hasLatestSnapshot = false;
	return true;
}