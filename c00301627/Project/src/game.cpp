#include "../include/game.h"
#include <algorithm>
#include <cmath>

Game::Game()
{
	InitWindow(static_cast<int>(screenWidth), static_cast<int>(screenHeight), game_title);
	SetTargetFPS(60);
	TextManipulation();

	earth = CreateEarth();
	moon = CreateMoon();
	launchPad = CreateLaunchPad(earth);
	ResetToSinglePlayer();

	TextureLoader();
	SetCameraForViewMode();
}

Game::~Game()
{
	UnloadFont(font);
	UnloadTexture(earthTexture);
	UnloadTexture(moonTexture);
	CloseWindow();
}

void Game::Run() {
	while (!WindowShouldClose()) {
		Update(GetFrameTime());
		Draw();
	}
}

void Game::TextureLoader()
{
	earthTexture = LoadTexture("../assets/textures/planetTex/planets/planet03.png");
	moonTexture = LoadTexture("../assets/textures/planetTex/planets/planet04.png");

	GenTextureMipmaps(&earthTexture);
	GenTextureMipmaps(&moonTexture);

	SetTextureFilter(earthTexture, TEXTURE_FILTER_TRILINEAR);
	SetTextureFilter(moonTexture, TEXTURE_FILTER_TRILINEAR);
}

void Game::DrawTimeControls()
{
	const TimeControlLayout layout = GetTimeControlLayout();
	DrawRectangleRec(layout.minusButton, LIGHTGRAY);
	DrawRectangleRec(layout.plusButton, LIGHTGRAY);
	DrawRectangleLinesEx(layout.minusButton, 2, DARKGRAY);
	DrawRectangleLinesEx(layout.plusButton, 2, DARKGRAY);
	DrawTextEx(font, "-", Vector2{ layout.minusButton.x + 12, layout.minusButton.y + 4 }, 28, 1, BLACK);
	DrawTextEx(font, "+", Vector2{ layout.plusButton.x + 10, layout.plusButton.y + 4 }, 28, 1, BLACK);
	const char* speedLabel = TextFormat("x%.0f", timeScale);
	const Vector2 speedLabelSize = MeasureTextEx(font, speedLabel, 22, 1);
	const Vector2 speedLabelPosition{
		layout.labelArea.x + (layout.labelArea.width - speedLabelSize.x) * 0.5f,
		layout.labelArea.y + 6
	};
	DrawTextEx(font, speedLabel, speedLabelPosition, 22, 1, BLACK);
}

void Game::DrawLaunchPad()
{
	const Rectangle padRect = WorldRectToScreen(launchPad.position, launchPad.width, launchPad.height);
	DrawRectangleRec(padRect, DARKGRAY);
}

void Game::DrawRockets()
{
	for (const Rocket& currentRocket : rockets) {
		const bool isLocalPlayer = (currentRocket.playerId == localPlayerId);
		DrawRocket(currentRocket, isLocalPlayer);
	}
}

void Game::DrawRocket(const Rocket& rocket, bool isLocalPlayer)
{
	const double halfHeight = rocket.height / 2.0;
	const double forwardX = std::sin(rocket.angle);
	const double forwardY = std::cos(rocket.angle);
	const double rightX = std::cos(rocket.angle);
	const double rightY = -std::sin(rocket.angle);

	const int viewWidth = static_cast<int>(screenWidth);
	const int viewHeight = static_cast<int>(screenHeight);
	const float rotationDegrees = static_cast<float>(rocket.angle * RAD2DEG);

	auto rocketLocalToScreen = [&](double localRight, double localUp) {
		const double upFromCentre = localUp - halfHeight;
		const Vec2d worldPoint{
			rocket.position.x + rightX * localRight + forwardX * upFromCentre,
			rocket.position.y + rightY * localRight + forwardY * upFromCentre
		};
		return WorldToScreen(worldPoint, camera, viewWidth, viewHeight);
		};

	auto drawRocketPart = [&](double bottomLocalUp, double partWidth, double partHeight, Color fillColor, Color outlineColor) {
		const Vector2 partBase = rocketLocalToScreen(0.0, bottomLocalUp);
		const Rectangle rect{
			partBase.x,
			partBase.y,
			static_cast<float>(partWidth * camera.pixelsPerMeter),
			static_cast<float>(partHeight * camera.pixelsPerMeter)
		};
		const Vector2 origin{ rect.width / 2.0f, rect.height };
		DrawRectanglePro(rect, origin, rotationDegrees, fillColor);

		if (outlineColor.a > 0) {
			const double halfPartWidth = partWidth / 2.0;
			const double topLocalUp = bottomLocalUp + partHeight;
			const Vector2 bottomLeft = rocketLocalToScreen(-halfPartWidth, bottomLocalUp);
			const Vector2 bottomRight = rocketLocalToScreen(halfPartWidth, bottomLocalUp);
			const Vector2 topLeft = rocketLocalToScreen(-halfPartWidth, topLocalUp);
			const Vector2 topRight = rocketLocalToScreen(halfPartWidth, topLocalUp);
			DrawLineV(bottomLeft, bottomRight, outlineColor);
			DrawLineV(bottomRight, topRight, outlineColor);
			DrawLineV(topRight, topLeft, outlineColor);
			DrawLineV(topLeft, bottomLeft, outlineColor);
		}
		};

	const double currentThrust = rocket.engine.maxThrust * rocket.engine.throttle;
	if (currentThrust > 0.0 && rocket.engine.maxThrust > 0.0) {
		const double thrustRatio = currentThrust / rocket.engine.maxThrust;
		const double flameHeight = (currentThrust / 1.0e6) * 3.5; // 3.5 m per meganewton
		const double flameWidth = rocket.engine.width * (0.4 + 0.5 * thrustRatio);

		const Vector2 nozzleScreen = rocketLocalToScreen(0.0, 0.0);
		const Rectangle flameRect{
			nozzleScreen.x,
			nozzleScreen.y,
			static_cast<float>(flameWidth * camera.pixelsPerMeter),
			static_cast<float>(flameHeight * camera.pixelsPerMeter)
		};
		const Vector2 flameOrigin{ flameRect.width / 2.0f, 0.0f };
		const double activeGimbal = rocket.isGrounded ? 0.0 : rocket.engine.gimbalAngle;
		const float flameRotationDegrees = static_cast<float>((rocket.angle - activeGimbal) * RAD2DEG);
		DrawRectanglePro(flameRect, flameOrigin, flameRotationDegrees, ORANGE);
	}

	drawRocketPart(0.0, rocket.engine.width, rocket.engine.height, GRAY, BLACK);

	const double noseHeightWorld = rocket.height * 0.2;
	const double bodyHeight = rocket.height - rocket.engine.height - noseHeightWorld;
	drawRocketPart(rocket.engine.height, rocket.width, bodyHeight, LIGHTGRAY, DARKGRAY);

	const double noseBaseUp = rocket.engine.height + bodyHeight;
	const Vector2 noseTip = rocketLocalToScreen(0.0, rocket.height);
	const Vector2 noseLeft = rocketLocalToScreen(-rocket.width / 2.0, noseBaseUp);
	const Vector2 noseRight = rocketLocalToScreen(rocket.width / 2.0, noseBaseUp);
	const Color noseColor = isLocalPlayer ? RED : BLUE;
	DrawTriangle(noseTip, noseLeft, noseRight, noseColor);

	const char* playerLabel = TextFormat("P%u", rocket.playerId);
	const Vector2 labelSize = MeasureTextEx(font, playerLabel, 18, 1);
	const Vector2 labelPosition{
		noseTip.x - labelSize.x * 0.5f,
		noseTip.y - labelSize.y - 6.0f
	};

	DrawTextEx(font, playerLabel, labelPosition, 18, 1, noseColor);
}

Rocket* Game::FindRocketByPlayerId(uint32_t playerId)
{
	for (Rocket& currentRocket : rockets) {
		if (currentRocket.playerId == playerId) {
			return &currentRocket;
		}
	}
	return nullptr;
}

void Game::DrawPlanet(const Texture& texture, Color closeUpColor, Vector2 screenCentre, double screenRadius)
{
	// Close up, the texture would be stretched into a blur, so draw a flat-coloured surface.
	const double maxTextureRadius = 4000.0;
	if (screenRadius > maxTextureRadius) {
		DrawCircleSector(screenCentre, static_cast<float>(screenRadius), 0.0f, 360.0f, 3600, closeUpColor);
		//return;
	}
	// In these planet images the disc fills about 80% of the image width
	const float planetDiscFraction = 0.8f;
	const float textureSizeOnScreen = static_cast<float>(screenRadius * 2.0) / planetDiscFraction;
	const Rectangle source{ 0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height) };
	const Rectangle destination{ screenCentre.x, screenCentre.y, textureSizeOnScreen, textureSizeOnScreen };
	const Vector2 origin{ textureSizeOnScreen / 2.0f, textureSizeOnScreen / 2.0f }; // place by the centre, not the corner
	DrawTexturePro(texture, source, destination, origin, 0.0f, WHITE);
}

Rectangle Game::WorldRectToScreen(const Vec2d & bottomCentre, double width, double height) const
{
	const Vec2d worldTopLeft{ bottomCentre.x - width / 2.0, bottomCentre.y + height };
	const Vector2 screenTopLeft = WorldToScreen(worldTopLeft, camera,
		static_cast<int>(screenWidth), static_cast<int>(screenHeight));
	return Rectangle{
		screenTopLeft.x,
		screenTopLeft.y,
		static_cast<float>(width * camera.pixelsPerMeter),
		static_cast<float>(height * camera.pixelsPerMeter)
	};
}

void Game::SetCameraForViewMode()
{
	if (viewMode == ViewMode::Rocket) {
		camera.pixelsPerMeter = 4.0;
	}
	else {
		camera.target = earth.position;
		camera.pixelsPerMeter = 7.0e-5;
	}
}

TimeControlLayout Game::GetTimeControlLayout() const
{
	const float buttonSize = 36.0f;
	const float gap = 8.0;
	const float labelWidth = 70.0f;
	const float top = 10.0f;
	const float rightEdge = screenWidth - 10.0f;

	TimeControlLayout layout{};
	layout.plusButton = { rightEdge - buttonSize, top, buttonSize, buttonSize };
	layout.labelArea = { layout.plusButton.x - gap - labelWidth, top, labelWidth, buttonSize };
	layout.minusButton = { layout.labelArea.x - gap - buttonSize, top, buttonSize, buttonSize };

	return layout;
}

OnlinePanelLayout Game::GetOnlinePanelLayout() const
{
	const float left = 10.0f;
	const float top = 190.0f;
	const float height = 34.0f;
	const float gap = 8.0f;
	OnlinePanelLayout layout{};
	layout.hostButton = { left, top, 95.0f, height };
	layout.ipInputBox = { layout.hostButton.x + layout.hostButton.width + gap, top, 210.0f, height };
	layout.joinButton = { layout.ipInputBox.x + layout.ipInputBox.width + gap, top, 95.0f, height };
	layout.disconnectButton = { left, top, 175.0f, height };
	layout.statusPosition = { left, top + height + 8.0f };
	return layout;
}

bool Game::HandleTimeControls()
{
	if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
		return false;
	}
	const TimeControlLayout layout = GetTimeControlLayout();
	const Vector2 mousePos = GetMousePosition();
	if (CheckCollisionPointRec(mousePos, layout.plusButton)) {
		if (timeScale < 10000000.0) timeScale *= 10.0;
		return true;
	}
	if (CheckCollisionPointRec(mousePos, layout.minusButton)) {
		if (timeScale > 1.0) timeScale /= 10.0;
		return true;
	}
	return false;
}

bool Game::HandleOnlineControls()
{
	const OnlinePanelLayout layout = GetOnlinePanelLayout();
	const NetworkRole currentRole = networkSession.GetRole();
	const Vector2 mousePosition = GetMousePosition();
	bool uiConsumedClick = false;
	if (currentRole == NetworkRole::Offline) {
		if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
			isEditingIpAddress = CheckCollisionPointRec(mousePosition, layout.ipInputBox);
			if (isEditingIpAddress) {
				uiConsumedClick = true;
			}
			else if (CheckCollisionPointRec(mousePosition, layout.hostButton)) {
				uiConsumedClick = true;
				if (networkSession.StartHost()) {
					ResetToSinglePlayer();
				}
			}
			else if (CheckCollisionPointRec(mousePosition, layout.joinButton)) {
				uiConsumedClick = true;
				networkSession.ConnectToHost(ipAddressInput);
			}
		}
		if (isEditingIpAddress) {
			int character = GetCharPressed();
			while (character > 0) {
				const bool isIpChar = (character >= '0' && character <= '9') || character == '.';
				if (isIpChar && ipAddressInput.size() < 15) {
					ipAddressInput.push_back(static_cast<char>(character));
				}
				character = GetCharPressed();
			}
			if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !ipAddressInput.empty()) {
				ipAddressInput.pop_back();
			}
			if (IsKeyPressed(KEY_ENTER)) {
				isEditingIpAddress = false;
				networkSession.ConnectToHost(ipAddressInput);
			}
			if (IsKeyPressed(KEY_ESCAPE)) {
				isEditingIpAddress = false;
			}
		}
	}
	else {
		isEditingIpAddress = false;
		if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mousePosition, layout.disconnectButton)) {
			uiConsumedClick = true;
			networkSession.Disconnect();
		}
	}
	return uiConsumedClick;
}

void Game::Update(float frameTime)
{
	const double clampedFrameTime = std::min(static_cast<double>(frameTime), 0.05);
	networkSession.Update(clampedFrameTime);

	bool uiConsumedClick = HandleOnlineControls();

	const NetworkRole currentRole = networkSession.GetRole();
	if (previousNetworkRole != NetworkRole::Offline && currentRole == NetworkRole::Offline) {
		ResetToSinglePlayer();
	}
	if (currentRole != NetworkRole::Client) {
		hasSentInput = false;
	}
	previousNetworkRole = currentRole;
	localPlayerId = networkSession.GetLocalPlayerId();

	if (currentRole == NetworkRole::Offline || currentRole == NetworkRole::Host) {
		if (HandleTimeControls()) {
			uiConsumedClick = true;
		}
	}

	if (!isEditingIpAddress) {
		HandleViewModeToggle();
	}
	HandlePan(uiConsumedClick);
	HandleZoom();

	const double simulationTimeStep = clampedFrameTime * timeScale;
	const PlayerInputMessage localInput = isEditingIpAddress ? PlayerInputMessage{ 0, 0 } : ReadLocalPlayerInput();

	if (currentRole == NetworkRole::Offline) {
		UpdateOfflineSimulation(localInput, clampedFrameTime, simulationTimeStep);
	}
	else if (currentRole == NetworkRole::Host) {
		UpdateHostSimulation(localInput, clampedFrameTime, simulationTimeStep);
	}
	else if (currentRole == NetworkRole::Client) {
		UpdateClientSession(localInput);
	}

	if (viewMode == ViewMode::Rocket) {
		if (const Rocket* localRocket = FindRocketByPlayerId(localPlayerId)) {
			camera.target = { localRocket->position.x, localRocket->position.y + localRocket->height / 2.0 };
		}
	}
}

void Game::HandlePan(bool uiConsumedClick)
{
	// dragging the world only makes sence in the Space mode 
	if (viewMode != ViewMode::Space) {
		isPanningSpace = false;
		return;
	}

	const int width = static_cast<int>(screenWidth);
	const int height = static_cast<int>(screenHeight);
	const Vector2 mousePos = GetMousePosition();

	if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !uiConsumedClick) {
		isPanningSpace = true;
		panGrabWorld = ScreenToWorld(mousePos, camera, width, height);
	}

	if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
		isPanningSpace = false;
	}

	if (isPanningSpace && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
		camera.target.x = panGrabWorld.x - (mousePos.x - width / 2.0) / camera.pixelsPerMeter;
		camera.target.y = panGrabWorld.y + (mousePos.y - height / 2.0) / camera.pixelsPerMeter;
	}
}

void Game::HandleZoom()
{
	const float wheelMovement = GetMouseWheelMove();

	if (wheelMovement == 0.0f) { return; }

	const double moonOrbitRadius = 3.844e8;
	const double minPixelsPerMeter = std::min(screenWidth, screenHeight) / (2.0 * moonOrbitRadius);
	const double maxPixelsPerMeter = 10.0;
	const double zoomFactor = (wheelMovement > 0.0f) ? 1.7 : (1.0 / 1.7);

	ZoomAtScreenPos(camera, GetMousePosition(), zoomFactor, minPixelsPerMeter, maxPixelsPerMeter, static_cast<int>(screenWidth), static_cast<int>(screenHeight));
}

void Game::HandleViewModeToggle()
{
	if (!IsKeyPressed(KEY_M)) {
		return;
	}

	viewMode = (viewMode == ViewMode::Space) ? ViewMode::Rocket : ViewMode::Space;
	SetCameraForViewMode();
}

//void Game::HandleThrottleControls(double frameTime)
//{
//	Rocket* localRocket = FindRocketByPlayerId(localPlayerId);
//	if (localRocket == nullptr) {
//		return;
//	}
//
//	const double throttleChangePerSecond = 0.35;
//
//	if (IsKeyDown(KEY_W)) {
//		localRocket->engine.throttle += throttleChangePerSecond * frameTime;
//	}
//	if (IsKeyDown(KEY_S)) {
//		localRocket->engine.throttle -= throttleChangePerSecond * frameTime;
//	}
//
//	localRocket->engine.throttle = std::clamp(localRocket->engine.throttle, 0.0, 1.0);
//}
//
//void Game::HandleRotationControls()
//{
//	Rocket* localRocket = FindRocketByPlayerId(localPlayerId);
//	if (localRocket == nullptr) {
//		return;
//	}
//
//	localRocket->engine.gimbalAngle = 0.0;
//
//	if (IsKeyDown(KEY_A)) {
//		localRocket->engine.gimbalAngle -= localRocket->engine.maxGimbalAngle;
//	}
//	if (IsKeyDown(KEY_D)) {
//		localRocket->engine.gimbalAngle += localRocket->engine.maxGimbalAngle;
//	}
//}

PlayerInputMessage Game::ReadLocalPlayerInput() const
{
	int8_t throttleDirection = 0;
	if (IsKeyDown(KEY_W)) {
		throttleDirection += 1;
	}
	if (IsKeyDown(KEY_S)) {
		throttleDirection -= 1;
	}

	int8_t steerDirection = 0;
	if (IsKeyDown(KEY_A)) {
		steerDirection -= 1;
	}
	if (IsKeyDown(KEY_D)) {
		steerDirection += 1;
	}

	return PlayerInputMessage{ throttleDirection, steerDirection };
}

void Game::ApplyRocketInput(Rocket& rocket, const PlayerInputMessage& input, double frameTime)
{
	const double throttleChangePerSecond = 0.35;
	rocket.engine.throttle += static_cast<double>(input.throttleDirection) * throttleChangePerSecond * frameTime;
	rocket.engine.throttle = std::clamp(rocket.engine.throttle, 0.0, 1.0);
	rocket.engine.gimbalAngle = static_cast<double>(input.steerDirection) * rocket.engine.maxGimbalAngle;
}

void Game::ResetToSinglePlayer()
{
	timeScale = 1.0;
	moon = CreateMoon();
	localPlayerId = 1;
	rockets.clear();
	rockets.push_back(CreateRocketOnPad(launchPad, localPlayerId, 0.0));
	snapshotSendTimer = 0.0;
	hasSentInput = false;
}

void Game::SyncHostRockets()
{
	constexpr double clientSpawnOffset = 20.0;
	const std::vector<uint32_t> connectedClientIds = networkSession.GetConnectedClientIds();
	// Remove rockets belonging to clients that have disconnected.
	rockets.erase(
		std::remove_if(rockets.begin(), rockets.end(), [&](const Rocket& currentRocket) {
			if (currentRocket.playerId == localPlayerId) {
				return false;
			}
			return std::find(connectedClientIds.begin(), connectedClientIds.end(), currentRocket.playerId) == connectedClientIds.end();
			}),
		rockets.end()
	);
	// Spawn a rocket for any newly connected client.
	for (uint32_t clientId : connectedClientIds) {
		if (FindRocketByPlayerId(clientId) == nullptr) {
			rockets.push_back(CreateRocketOnPad(launchPad, clientId, clientSpawnOffset));
		}
	}
}

WorldSnapshotMessage Game::BuildWorldSnapshot() const
{
	WorldSnapshotMessage snapshot{};
	snapshot.timeScale = timeScale;
	snapshot.moonPosition = moon.position;
	snapshot.moonVelocity = moon.velocity;
	snapshot.rockets.reserve(rockets.size());
	for (const Rocket& currentRocket : rockets) {
		NetworkRocketState state{};
		state.playerId = currentRocket.playerId;
		state.position = currentRocket.position;
		state.velocity = currentRocket.velocity;
		state.angle = currentRocket.angle;
		state.angularVelocity = currentRocket.angularVelocity;
		state.throttle = currentRocket.engine.throttle;
		state.gimbalAngle = currentRocket.engine.gimbalAngle;
		state.isGrounded = currentRocket.isGrounded;
		snapshot.rockets.push_back(state);
	}
	return snapshot;
}

void Game::ApplyWorldSnapshot(const WorldSnapshotMessage& snapshot)
{
	timeScale = snapshot.timeScale;
	moon.position = snapshot.moonPosition;
	moon.velocity = snapshot.moonVelocity;
	rockets.clear();
	rockets.reserve(snapshot.rockets.size());
	for (const NetworkRocketState& state : snapshot.rockets) {
		Rocket syncedRocket = CreateRocketOnPad(launchPad, state.playerId);
		syncedRocket.position = state.position;
		syncedRocket.velocity = state.velocity;
		syncedRocket.angle = state.angle;
		syncedRocket.angularVelocity = state.angularVelocity;
		syncedRocket.engine.throttle = state.throttle;
		syncedRocket.engine.gimbalAngle = state.gimbalAngle;
		syncedRocket.isGrounded = state.isGrounded;
		rockets.push_back(syncedRocket);
	}
}

void Game::UpdateOfflineSimulation(const PlayerInputMessage& localInput, double frameTime, double simulationTimeStep)
{
	if (Rocket* localRocket = FindRocketByPlayerId(localPlayerId)) {
		ApplyRocketInput(*localRocket, localInput, frameTime);
	}
	UpdateOrbit(moon, earth, simulationTimeStep);
	for (Rocket& currentRocket : rockets) {
		UpdateRocketFlight(currentRocket, earth, launchPad, simulationTimeStep);
	}
	ResolveRocketCollisions(rockets, earth, launchPad);
}

void Game::UpdateHostSimulation(const PlayerInputMessage& localInput, double frameTime, double simulationTimeStep)
{
	constexpr double snapshotSendInterval = 1.0 / 30.0;
	SyncHostRockets();
	for (Rocket& currentRocket : rockets) {
		const PlayerInputMessage rocketInput =
			(currentRocket.playerId == localPlayerId)
			? localInput
			: networkSession.GetClientInput(currentRocket.playerId);
		ApplyRocketInput(currentRocket, rocketInput, frameTime);
	}
	UpdateOrbit(moon, earth, simulationTimeStep);
	for (Rocket& currentRocket : rockets) {
		UpdateRocketFlight(currentRocket, earth, launchPad, simulationTimeStep);
	}
	snapshotSendTimer += frameTime;
	if (snapshotSendTimer >= snapshotSendInterval) {
		snapshotSendTimer = 0.0;
		networkSession.BroadcastSnapshot(BuildWorldSnapshot());
	}
	ResolveRocketCollisions(rockets, earth, launchPad);
}

void Game::UpdateClientSession(const PlayerInputMessage& localInput)
{
	const bool inputChanged =
		!hasSentInput ||
		localInput.throttleDirection != lastSentInput.throttleDirection ||
		localInput.steerDirection != lastSentInput.steerDirection;
	if (inputChanged) {
		networkSession.SendPlayerInput(localInput);
		lastSentInput = localInput;
		hasSentInput = true;
	}
	WorldSnapshotMessage snapshot{};
	if (networkSession.ConsumeLatestSnapshot(snapshot)) {
		ApplyWorldSnapshot(snapshot);
	}
}

void Game::Draw()
{
	BeginDrawing();
	ClearBackground(WHITE);

	DrawEarth();
	DrawLaunchPad();
	DrawRockets();
	DrawMoon();
	DrawHub();
	DrawTimeControls();
	DrawOnlinePanel();


	// top 
	DrawTextEx(font, game_title, game_title_Pos, 32, 2, BLACK); // draw text in the centre of the screen 
	DrawFPS(screenWidth - 80 , 55);
	
	EndDrawing();
}

void Game::DrawEarth()
{
	const Vector2 screenPos = WorldToScreen(earth.position, camera, static_cast<int>(screenWidth), static_cast<int>(screenHeight));
	double screenRadius = earth.radius * camera.pixelsPerMeter;
	if (screenRadius < 4.0) {
		screenRadius = 4.0; // minimum visible marker
	}
	const Color earthCloseUpColor = { 0, 140, 180, 255 }; // blue-green
	DrawPlanet(earthTexture, earthCloseUpColor, screenPos, screenRadius);
}

void Game::DrawMoon()
{
	const Vector2 screenPos = WorldToScreen(moon.position, camera, static_cast<int>(screenWidth), static_cast<int>(screenHeight));
	double screenRadius = moon.radius * camera.pixelsPerMeter;
	if (screenRadius < 3.0) {
		screenRadius = 3.0; // minimum visible marker
	}
	DrawPlanet(moonTexture, LIGHTGRAY, screenPos, screenRadius);
}

void Game::DrawHub()
{
	const double metresPerPixel = 1.0 / camera.pixelsPerMeter;
	int x = 10;
	int y = 20;

	const int line = 20;

	DrawTextEx(font, TextFormat("Earth position: (%.1f, %.1f) m", earth.position.x, earth.position.y),
		Vector2{ (float)x, (float)y}, 25, 1, BLACK);
	y += line;
	DrawTextEx(font, TextFormat("Earth radius: %.0f m", earth.radius),
		Vector2{ (float)x, (float)y }, 25, 1, BLACK);
	y += line;
	DrawTextEx(font, TextFormat("Earth mass: %.3e kg", earth.mass),
		Vector2{ (float)x, (float)y }, 25, 1, BLACK);
	y += line;
	DrawTextEx(font, TextFormat("Camera scale: 1 pixel = %.0f metres", metresPerPixel),
		Vector2{ (float)x, (float)y }, 25, 1, BLACK);
	y += line;
	const char* cameraModeName = (viewMode == ViewMode::Space) ? "Space" : "Rocket";
	DrawTextEx(font, TextFormat("Camera mode: %s", cameraModeName),
		Vector2{ (float)x, (float)y }, 25, 1, BLACK);
	y += line;
	const Rocket* localRocket = FindRocketByPlayerId(localPlayerId);
	const double throttlePercent = (localRocket != nullptr) ? (localRocket->engine.throttle * 100.0) : 0.0;
	DrawTextEx(font, TextFormat("Throttle: %.0f%%", throttlePercent),
		Vector2{ (float)x, (float)y }, 25, 1, BLACK);

	DrawTextEx(font,
		TextFormat("Moon altitude: %.0f m", AltitudeAboveEarth(moon.position, earth)),
		Vector2{ 10.0f, (float)y + 20 }, 18, 2, BLACK);
}

void Game::DrawOnlinePanel()
{
	const OnlinePanelLayout layout = GetOnlinePanelLayout();
	const NetworkRole currentRole = networkSession.GetRole();
	auto drawButton = [&](const Rectangle& rect, const char* label) {
		DrawRectangleRec(rect, LIGHTGRAY);
		DrawRectangleLinesEx(rect, 2, DARKGRAY);
		const Vector2 textSize = MeasureTextEx(font, label, 20, 1);
		const Vector2 textPos{
			rect.x + (rect.width - textSize.x) * 0.5f,
			rect.y + (rect.height - textSize.y) * 0.5f
		};
		DrawTextEx(font, label, textPos, 20, 1, BLACK);
		};
	if (currentRole == NetworkRole::Offline) {
		drawButton(layout.hostButton, "Host");
		DrawRectangleRec(layout.ipInputBox, RAYWHITE);
		DrawRectangleLinesEx(layout.ipInputBox, 2, isEditingIpAddress ? BLUE : DARKGRAY);
		const std::string displayText = isEditingIpAddress ? (ipAddressInput + "_") : ipAddressInput;
		DrawTextEx(font, displayText.c_str(), Vector2{ layout.ipInputBox.x + 8.0f, layout.ipInputBox.y + 7.0f }, 20, 1, BLACK);
		drawButton(layout.joinButton, "Join");
	}
	else {
		drawButton(layout.disconnectButton, "Disconnect");
	}
	DrawTextEx(font, networkSession.GetStatusMessage().c_str(), layout.statusPosition, 18, 1, DARKGRAY);
}

void Game::TextManipulation()
{
	font = LoadFontEx("../assets/fonts/spacex/SpaceX.ttf", 64, 0, 0);
	
	// title 
	game_title_Size = MeasureTextEx(font, game_title, 32, 2);
	game_title_Pos = {
		(screenWidth / 2) - (game_title_Size.x / 2),
		20
	};

}
