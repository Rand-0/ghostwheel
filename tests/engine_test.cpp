#include "engine.hpp"
#include "chess.hpp"
#include <iostream>

void Test_1()
{
    Engine AI;
    ChessGame game;
    int nextMove;
    int time = 10, iter = 0; 

    std::cout << "Algorithm playing against itself untill the game ends (10 sec per move)" << std::endl << std::endl;

    while(!game.ended())
    {
        ++iter;
        std::cout << std::endl << "Move no. " << iter << std::endl << std::endl;
        nextMove = AI.calcNextMove(time);
        game.makeMove(nextMove);
        game.writeToStdout();
    }

    std::cout << "Game has ended. Final position:" << std::endl;
    game.writeToStdout();
}

int main()
{
    Test_1();
}
