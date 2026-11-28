#include "algorithm.hpp"
#include "chess.hpp"
#include <iostream>

void Test_1()
{
    AI engine;
    ChessGame game;
    game.loadFEN("r3k2r/ppp2Npp/1b5n/4p2b/2B1P2q/BQP2P2/P5PP/RN5K w kq - 1 0");
    engine.loadGame(game);

    game.makeMove(engine.calcNextMove(30));
    game.writeToStdout();

    std::cout << std::endl;

    engine.updateDetails();

    std::cout << "Algorithm analyzed " << engine.details.treeSize << " positions and completed " << engine.details.simCount << " simulations." << std::endl;
    std::cout << "Max depth: " << engine.details.deepestNode << std::endl;
    std::cout << "Win ratio of the chosen move: " << engine.details.bestMoveRatio << std::endl;
    std::cout << "Chosen move denominator as a share of all simulations: " << engine.details.bestMoveShare << std::endl;
    std::cout << "Best path: ";
    for(auto i: engine.details.bestPath)
        std::cout << i << " ";
    std::cout << std::endl << "Desired game state:" << std::endl;
    engine.details.desiredGameState.writeToStdout();
    std::cout << std::endl << "Did the game end? " << engine.details.desiredGameState.ended();
}

void Test_2()
{
    AI engine;
    ChessGame game;
    game.loadFEN("rnbqkbnr/8/8/pppppppp/PPPPPPPP/8/8/RNBQKBNR w KQkq - 0 1");
    engine.loadGame(game);

    for(int i=0; i<10; ++i)
    {
        engine.calcNextMove(10);
        engine.updateDetails();

        std::cout << "Current number of nodes " << engine.details.treeSize << std::endl;
        std::cout << "Total number of nodes deleted " << engine.details.nodesDeleted << std::endl;
        std::cout << std::endl;
    }
}

int main()
{
    //Test_1();
    //Test_2();
    AI engine;
    engine.selfPlay(30, 100);
    std::cout << "Current number of nodes " << engine.details.treeSize << std::endl;
    std::cout << "Total number of nodes deleted " << engine.details.nodesDeleted << std::endl;
}
