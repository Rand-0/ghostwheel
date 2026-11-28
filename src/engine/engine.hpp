#pragma once
#include "chess.hpp"
#include <utility>
#include <vector>
#include <string>
#include <unordered_map>

class Engine
{
public:

    struct Node; ///declaration for IDnMove

    struct IDnMove ///list of nodes and moves that belongs to the parent node
    {
        Node* pointer; ///pointer to the kid
        unsigned char nMove;

        IDnMove(Node* pointToKid, unsigned char nm);
    };
    
    struct Node
    {
        Engine* ref; ///pointer to Engine class for accessing variables - reference cannot be used due to default constructor
        ChessGame::Hash ID;

        //kids
        std::vector<IDnMove> kids;

        ///Default MCTS characteristics
        unsigned int denominator;
        unsigned int numerator; ///since it's not likely to reach 4bln simulations, it's better to use int than float

        bool colour; ///colour of the node -> 0 if white and 1 if black
        bool canExpand; ///if the game has ended the node no longer can expand

        float calcUCB(unsigned int nSim) const; //returns the UCB value of given node
        void addChild(Node* pointToKid, unsigned char nMove); 
        void saveResult(unsigned char result);

        Node(Engine* parent, ChessGame::Hash NodeID, bool col, bool isNEnd);
        Node();

        Node& operator=(const Node& rhs);
    };

private:

    std::unordered_map<ChessGame::Hash, Node> MCTStree; ///tree for nodes

    float cUCB; //const for the UCB formula 

    ChessGame currentGameState;

public:

    int calcNextMove(unsigned short nSec);

    int checkmateInOne();

    void nodeSelection(ChessGame game, ChessGame::Hash currentID);

    unsigned char leafExpansion(ChessGame game, ChessGame::Hash parentID);

    unsigned char simulation(ChessGame game);

    void backPropagation(std::vector<ChessGame::Hash> history, unsigned char simResult);

    std::pair<ChessGame::Hash, unsigned char> findBestChild(ChessGame::Hash parentID);

    int selectBestMove(ChessGame::Hash currentID);

    void makeMove(unsigned int nMove);

    void loadGame(ChessGame game);

    void treePreparation();
    
    Engine();
};