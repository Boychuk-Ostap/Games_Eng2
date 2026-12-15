#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "raylib.h"
#include "earth.h"
#include "moon.h"
#include "camera.h"
#include "rocket.h"
#include "protocol.h"
#include "network.h"


enum class ViewMode{Space, Rocket};

struct TimeControlLayout {
	Rectangle minusButton;
	Rectangle labelArea;
	Rectangle plusButton;
};

struct OnlinePanelLayout {
	Rectangle hostButton;
	Rectangle ipInputBox;
	Rectangle joinButton;
	Rectangle disconnectButton;
	Vector2 statusPosition;
};

class Game
{
public:
	Game();
	~Game();

	void Run();
	void TextureLoader();
private:
	void Update(float frameTime);
	void HandlePan(bool uiConsumedClick); // drag the world in Space mode 
	void HandleZoom();
	bool HandleTimeControls();
	bool HandleOnlineControls();
	void HandleViewModeToggle();
	//void HandleThrottleControls(double frameTime);
	//void HandleRotationControls();
	PlayerInputMessage ReadLocalPlayerInput() const;
	void ApplyRocketInput(Rocket& rocket, const PlayerInputMessage& input, double frameTime);

	void ResetToSinglePlayer();
	void SyncHostRockets();
	WorldSnapshotMessage BuildWorldSnapshot() const;
	void ApplyWorldSnapshot(const WorldSnapshotMessage& snapshot);
	void UpdateOfflineSimulation(const PlayerInputMessage& localInput, double frameTime, double simulationTimeStep);
	void UpdateHostSimulation(const PlayerInputMessage& localInput, double frameTime, double simulationTimeStep);
	void UpdateClientSession(const PlayerInputMessage& localInput);

	NetworkSession networkSession{};
	NetworkRole previousNetworkRole = NetworkRole::Offline;
	double snapshotSendTimer = 0.0;
	PlayerInputMessage lastSentInput{ 0, 0 };
	bool hasSentInput = false;
	std::string ipAddressInput = "127.0.0.1";
	bool isEditingIpAddress = false;

	void Draw();
	void DrawHub();
	void DrawOnlinePanel();
	void DrawMoon();
	void DrawEarth();
	void DrawTimeControls();
	void DrawLaunchPad();
	void DrawRockets();
	void DrawRocket(const Rocket& rocket, bool isLocalPlayer);
	Rocket* FindRocketByPlayerId(uint32_t playerId);
	void DrawPlanet(const Texture& texture, Color closeUpColor, Vector2 screenCentre, double screenRadius);

	Rectangle WorldRectToScreen(const Vec2d& bottomCentre, double width, double height) const;
	void SetCameraForViewMode();

	TimeControlLayout GetTimeControlLayout() const;
	OnlinePanelLayout GetOnlinePanelLayout() const;

	void TextManipulation();

	CelestialBody earth{};
	CelestialBody moon{};
	LaunchPad launchPad{};
	std::vector<Rocket> rockets;
	uint32_t localPlayerId = 1;
	Texture2D earthTexture{};
	Texture2D moonTexture{};

	GameCamera camera{};
	ViewMode viewMode = ViewMode::Rocket;
	bool isPanningSpace = false;
	Vec2d panGrabWorld{}; // world point held under the cursor while dragging 

	Font font;
	Vector2 game_title_Size;
	Vector2 game_title_Pos;

	double timeScale = 1.0;


	float screenWidth = 1920;
	float screenHeight = 1080;

	const char* game_title = "Houston, We Have a Problem";
};
