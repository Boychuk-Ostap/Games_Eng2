# Houston, We Have a Problem - Testing Report

## What I tested

I added 19 automated tests to my C++ game. They check gravity, rocket flight, collisions, the camera and multiplayer messages. The tests are part of the existing Houston project.

I also prepared manual tests for gameplay and multiplayer. The automated tests run quickly because they check parts of the code directly. They do not click buttons, join a server or watch the game while I play.

## How to run the tests

1. Open `Houston.slnx` in Visual Studio and select **Debug | x64**.
2. Open **Houston > Properties > Configuration Properties > Debugging**.
3. Set **Command Arguments** to `--test` to run only the tests, or `--test-and-play` to open the game and a separate test console. Leave it blank to run only the game.
4. Press **Ctrl+F5**. The console shows `PASS` or `FAIL` for each test and prints a summary at the end.

The main test code is in `src/test.cpp`. The camera tests are in `src/camera_test.cpp`.

## How to run two game windows for multiplayer tests

I use two copies of the game on the same PC. One acts as the host and the other joins as the client.

1. In Visual Studio, select **Debug | x64**. Open **Houston > Properties > Configuration Properties > Debugging**, clear **Command Arguments**, and click **Apply**. This starts the game without the test console.
2. Press **Ctrl+F5** to open the first game window. Click **Host** and leave it running.
3. Press **Alt+Tab** to return to Visual Studio, then press **Ctrl+F5** again to open the second game window.
4. In the second game window, IP should be already entered when started, if not enter `127.0.0.1` in the IP address box and click **Join**. This address connects to the host on the same PC.
5. Check that both game windows show two rockets. Switch between them and check that each player can control only their own rocket.

For **NET-05 (Full session)**, open a third copy the same way and try to join while the first two are still connected.

## Automated tests

- **PH-01 to PH-02: Gravity and Moon orbit.** I check that gravity pulls towards Earth and that doubling the distance reduces its strength to one quarter. I also simulate 30 days in 60-second steps and check that the Moon's distance from Earth stays within 3% of its starting value.
- **FL-03 to FL-05: Rocket flight.** I check that the rocket can take off and land on the pad, that zero or negative time steps do not change its movement, and that it can land on Earth away from the pad.
- **COL-01 to COL-04: Collisions.** I check that overlapping rockets separate. Rockets that are only touching or already apart should not move because of a collision. Rockets that are moving apart should not receive another bounce.
- **CAM-01 to CAM-03: Camera.** I check that the camera target appears in the centre of the screen, that the game converts between world and screen positions correctly, and that zoom stays within its limits without moving the point under the cursor.
- **PRO-01 to PRO-07: Multiplayer messages.** I check that the game can write and read rocket states, player inputs and player IDs without losing data. I also check that it rejects incomplete messages, input values outside the allowed range and messages of the wrong type.

## Manual tests

- **FL-01: Throttle limits.** Hold `W` and then `S`. The throttle should stay between 0% and 100%.
- **FL-02: Landing on the pad.** Launch straight up at `x1` and cut the throttle. The rocket should land on the pad and be able to launch again.
- **UI-01: Camera controls.** Press `M` to switch views. Pan and zoom in Space view, then switch back. Rocket view should follow the local rocket again.
- **SIM-01: Time-warp controls.** Use `+` and `-` to check that the time scale stays between `x1` and `x10000000`.
- **NET-01: Successful join.** Host in one game window and join `127.0.0.1` from another. Both players should see two rockets and control only their own. When the host changes the time scale, the client should see the change.
- **NET-02: Host closes the game.** Close the host while the client is connected. The client should return to offline play and be able to join again when the host restarts.
- **NET-03: Invalid IP address.** Try joining `999.0.0.1`. The game should show an error and let me try again.
- **NET-04: No host is running.** Try joining `127.0.0.1` with no host running. The game should show a connection error and return to offline play.
- **NET-05: Full session.** Try to join from a third game window while the host and one client are connected. The third player should not join, and the first two players should stay connected.
- **NET-06: Client leaves and rejoins.** Disconnect the client and join again. The old rocket should disappear from the host's game, and only two rockets should be visible after the client rejoins.

## Limitations

The automated message tests do not prove that two players can connect or stay in sync. I check that separately with two live game windows. The Moon orbit test checks the result at one fixed step size, so it does not replace the live time-warp tests.