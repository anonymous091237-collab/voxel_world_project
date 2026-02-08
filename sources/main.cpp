#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <iostream>
#include "app.h"

//int argc, char* argv[]
int main() {
    try {
        std::cout << "Entered main\n";

        App game;

        std::cout << "Game constructed successfully\n";

        if (!game.gameInit()) {
            std::cerr << "Failed initializing game\n";
            return 1;
        }

        std::cout << "Game initialized successfully\n";

        if (!game.runGame()) {
            std::cerr << "Error in game loop\n";
            return 1;
        }

        std::cout << "Exiting game\n";
        game.exitGame();

        return 0;
    }
    catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
    }
    catch (...) {
        std::cerr << "Unknown fatal error occurred\n";
    }
    std::cerr << "Game existed";
    return 1;
}

