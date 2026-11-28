#include <iostream>
#include <vector>
#include <sstream>
#include <fstream>
#include <string>
#include <stdexcept>
#include <tuple>

#include "algorithm.hpp"
#include "chess.hpp"
#include "config.hpp"


///For the tests data check the "MCTS_tests.txt" file!

using sMove = ChessGame::Move;

void changeUCB(float nUCB);

unsigned long returnSimCount(hashS ID);

unsigned long returnTreeSize();

std::vector<std::pair<float, long>> kidsValue(hashS ID);

bool PoprawnyRuch(ChessGame &gra, ChosenMove wej, std::vector<std::string> wyj);

std::vector<std::string> zamienNaNotacje(std::vector<sMove> druch, ChessGame gra);

std::vector<std::pair<std::string, std::string>> accuracyOutput;

std::vector<float> accuracyUCB;

short returnDeepestNode();

bool bestMoveDone(std::string position, short time)
{
    std::string fen, bMove;
    std::stringstream poz(position);

    getline(poz, fen, ';');
    getline(poz, bMove);

    ChessGame game;
    game.loadFEN(fen);
    ChessGame game2 = game;

    AI engine;
    engine.loadGame(game);

    std::vector<sMove> lMoves, aMoveVec;

    int res = engine.calcNextMove(time);

    for (int i = 0; i < (int)game.possibleMoves().size(); ++i)
    {
        lMoves.push_back(game.possibleMoves()[i]);

    }

    aMoveVec.push_back(lMoves[res]);

    std::vector<std::string> output = zamienNaNotacje(lMoves, game);

    ChosenMove bestMove, aMove;
    bestMove.notation = bMove;

    accuracyOutput.push_back(std::make_pair(zamienNaNotacje(aMoveVec, game)[0], bMove));

    if(!PoprawnyRuch(game, bestMove, output))
    {
        std::cout << bestMove.notation;
        //throw std::logic_error("Ding dong the test is wrong!");
    }

    game2.makeMove(res);

    if(game == game2)
        return true;
    else
        return false;
}

void accuracyTest(bool showResults, short time)
{
    std::ifstream configtxt;
    configtxt.open("MCTS_tests.txt", std::ios::in | std::ios::app);

    if(!configtxt.good())
        throw std::logic_error("Error reading the config file for tests!");

    std::string line;
    float totalTests = 0, doneTests = 0;

    do
    {
        getline(configtxt, line);
    } while(!configtxt.eof() && line != "accuracyTest");

    if(line != "accuracyTest")
        return;

    getline(configtxt, line);

    while(!configtxt.eof() && line.size() != 0)
    {
        ++totalTests;
        doneTests+= bestMoveDone(line, time);
        getline(configtxt, line);

        if(showResults)
            std::cout << accuracyOutput.back().first << ", should be " << accuracyOutput.back().second << std::endl;

    }

    if(showResults)
    {
        std::cout << "Algorithm made the best move in " << doneTests << " out of " << totalTests << " positions." << std::endl;


        std::cout << "Total accurancy: " << doneTests/totalTests;
    }
    else
    {
        accuracyUCB.push_back(doneTests/totalTests);
    }

    configtxt.close();
}

/*void accuracyTestForUCB()
{
    std::cout << "-------------------------------------------" << std::endl;
    std::cout << "-Accuracy test for different UCB constants-" << std::endl;
    std::cout << "-------------------------------------------" << std::endl;
    std::cout << "-----UCB constant-------------Accuracy-----" << std::endl;
    for(float i=0.2; i<=1.5; i+=0.2)
    {
        changeUCB(i);
        accuracyTest(false);
        std::cout << "-------------------------------------------" << std::endl;
        std::cout << "--------- ";
        printf("%.1f",i);
        std::cout << " ----------------- ";
        printf("%.2f", accuracyUCB.back());
        std::cout << " ------" << std::endl;
    }
}

void speedTest()
{
    std::ifstream configtxt;
    configtxt.open("MCTS_tests.txt", std::ios::in | std::ios::app);

    if(!configtxt.good())
        throw std::logic_error("Error reading the config file for tests!");

    std::string line;

    do
    {
        getline(configtxt, line);
    } while(!configtxt.eof() && line != "speedTest");

    if(line != "speedTest")
        return;


    ChessGame game;
    long simCount=0;
    short pozCount=0;
    getline(configtxt, line);

    if(line.size() == 0)
        return;

    do
    {
        game.loadFEN(line);
        calcNextMove(game, testingTime);
        ++pozCount;
        getline(configtxt, line);

    } while(!configtxt.eof() && line.size() != 0);

    simCount = returnSimCount(game.hash());

    std::cout << "The algorithm analyzed " << pozCount << " positions and completed " << simCount << " playouts in total " << returnTreeSize() << " different nodes.";
    std::cout << std::endl << "It equals to " << (float)returnTreeSize()/(pozCount*testingTime) << " nodes and " << (float)simCount/(pozCount*testingTime) << " playouts per second.";
    std::cout << std::endl << "S/N Ratio: " << (float)simCount/returnTreeSize() << " (Simulation per Node on average)";
    std::cout << std::endl << "Max depth: " << returnDeepestNode();
}

void testMovesValues()
{
    std::ifstream configtxt;
    configtxt.open("MCTS_tests.txt", std::ios::in | std::ios::app);

    if(!configtxt.good())
        throw std::logic_error("Error reading the config file for tests!");

    std::string line;

    do
    {
        getline(configtxt, line);
    } while(!configtxt.eof() && line != "testMovesValues");

    if(line != "testMovesValues")
        return;


    ChessGame game;
    getline(configtxt, line);

    game.loadFEN(line);

    short nextMove = calcNextMove(game, testingTime);

    std::cout << "Algorythm has chosen the " << nextMove+1 << ". move." << std::endl;
    std::cout << "Values of the other moves: " << std::endl;

    std::vector<sMove> second;
    std::vector<std::pair<float, long>> movesValues;

    movesValues = kidsValue(game.hash());

    for (int i=0;i<(int)game.possibleMoves().size(); ++i)
    {
        second.push_back(game.possibleMoves()[i]);
    }

    std::vector<std::string> output = zamienNaNotacje(second, game);

    for(int i=0; i<(int)output.size(); ++i)
    {
        std::cout << i+1 << ". " << output[i] << " -> numerator: " << movesValues[i].first << ", denominator: " << movesValues[i].second << std::endl;
    }

}

void liabilityTest()
{
    std::ifstream configtxt;
    configtxt.open("MCTS_tests.txt", std::ios::in | std::ios::app);

    if(!configtxt.good())
        throw std::logic_error("Error reading the config file for tests!");

    std::string line;
    short aTime=0;

    do
    {
        getline(configtxt, line);
    } while(!configtxt.eof() && line != "liabilityTest");

    if(line != "liabilityTest")
        return;

    getline(configtxt, line);

    do
    {
        aTime+=1;

    } while(!bestMoveDone(line, aTime));

    std::cout << "Algorithm returned best move after " << aTime+testingTime << " seconds of working duration.";
}*/
