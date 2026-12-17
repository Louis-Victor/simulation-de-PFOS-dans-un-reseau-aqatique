#include "Game.h"


int main(int argc, char** argv){

    Game game;
	game.setMouseType(MouseType::panParallelToGround);
	game.setMouseSensitivity(0.05f);
    return game.run(argc, argv);
}
