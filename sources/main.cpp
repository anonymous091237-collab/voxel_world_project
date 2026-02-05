#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <iostream>
#include "app.h"

//int argc, char* argv[]
int main() {

    
    std::cout << "Entered main\n";
    App game;
    
    std::cout << "Game constructed succesfully\n";


    if (!game.gameInit()) {
        std::cout << "Failed initializing game\n";
        return 1;
    } else std::cout << "Game initialized usccessfully\n";

    
    if (!game.runGame()) {
        std::cout << "Error in game loop\n";
        return 1;
    }

    std::cout << "Exiting game\n";
    game.exitGame();   

    return 0;
}
