#pragma once
#include "chess.hpp"
#include <utility>
#include <vector>
#include <string>
#include <unordered_map>
#include <random>
#include <cstdint>
#include <cstddef>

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

    std::mt19937 randnum; ///random number generator used for expansion and simulation

    ///runs MCTS iterations for as long as keepSearching() returns true, then makes and returns the best move
    template <typename Predicate>
    int search(Predicate keepSearching);

public:

    ///searches for nSec seconds, makes the best move and returns its index
    int calcNextMove(unsigned short nSec);

    ///searches for exactly nIterations MCTS iterations, makes the best move and returns its index
    ///together with a fixed seed this makes the search fully repeatable
    int calcNextMoveIterations(unsigned int nIterations);

    ///returns the node of the given position or nullptr if it is not in the tree
    const Node* findNode(ChessGame::Hash ID) const;

    ///number of positions stored in the tree
    std::size_t treeSize() const;

    int checkmateInOne();

    void nodeSelection(ChessGame game, ChessGame::Hash currentID);

    unsigned char leafExpansion(ChessGame game, ChessGame::Hash parentID);

    unsigned char simulation(ChessGame game);

    void backPropagation(std::vector<ChessGame::Hash> history, unsigned char simResult);

    std::pair<ChessGame::Hash, unsigned char> findBestChild(ChessGame::Hash parentID);

    int selectBestMove(ChessGame::Hash currentID);

    void makeMove(unsigned int nMove);

    ///replaces the current game and discards the whole tree, so that it does not grow throughout the game
    void loadGame(ChessGame game);

    void treePreparation();
    
    Engine(); ///seeds the random number generator from std::random_device

    explicit Engine(std::uint32_t seed); ///fixed seed - repeatable results
};