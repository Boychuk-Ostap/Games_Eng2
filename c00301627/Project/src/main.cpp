#include "../include/game.h"
#include <iostream>
#include <string_view>

int RunTests();
bool LaunchTestsInNewConsole();

int main(int argumentCount, char* arguments[])
{
    const std::string_view mode = argumentCount > 1 ? arguments[1] : "";

    if (mode == "--test" || mode == "--test-console") {
        const int result = RunTests();

        if (mode == "--test-console") {
            std::cout << "\nPress Enter to close the test console..." << std::flush;
            std::cin.get();
        }

        return result;
    }

    if (mode == "--test-and-play" && !LaunchTestsInNewConsole()) {
        std::cerr << "Could not open the test console.\n";
    }

    Game game;
    game.Run();
    return 0;
}