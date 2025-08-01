#include "DxLib.h"
#include "Game.h"
#include <memory>

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // Create game instance
    std::unique_ptr<Game> game = std::make_unique<Game>();

    // Initialize game
    if (!game->Initialize()) {
        return -1;
    }

    // Run game loop
    game->Run();

    // Cleanup
    game->Shutdown();

    return 0;
}