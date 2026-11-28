#pragma once
#include "chess.hpp"
#include <utility>
#include <vector>
#include <string>
#include <unordered_map>

using hashS = ChessGame::Hash;
using moveS = ChessGame::Move;

///Algorithm

class AI
{
public:

    struct Node; ///declaration for IDnMove

    struct StateDetails ///contains the current state characteristics
    {
        short deepestNode;
        unsigned long treeSize;
        unsigned long simCount;
        unsigned int nodesDeleted;

        std::vector<unsigned> bestPath;
        ChessGame desiredGameState;

        float bestMoveRatio;
        float bestMoveShare;

        StateDetails();
    };

    struct MoveChr ///RAVE characteristics for the particular move
    {
        moveS gMove;
        unsigned int denominatorPrim;
        float numeratorPrim;
        bool colour; ///colour of the move -> 0 if white and 1 if black

        std::pair<float, unsigned int> returnPrimValues(); ///returns denominator and numerator for this move
        inline float calcRAVEValue(); ///calculates the RAVE part of UCB formula
        inline void saveResultPrim(unsigned char result);
        MoveChr(moveS cMove, bool isBlack);
    };

    struct IDnMove ///list of nodes and moves that belongs to the parent node
    {
        Node* pointer; ///pointer to the kid
        unsigned char nMove;

        IDnMove(Node* pointToKid, unsigned char nm);
    };

    struct Node ///base element of the algorithm's tree
    {
        AI* ref; ///pointer to AI class for accessing variables - reference cannot be used due to default constructor

        std::vector<IDnMove> kids; ///list of children and the move is need to be done to get those nodes from theirs parent
        hashS ID;

        ///Pure MCTS characteristics
        unsigned int denominator;
        float numerator;

        bool colour; ///colour of the node -> 0 if white and 1 if black
        bool canExpand; ///if the game has ended the node no longer can expand

        unsigned char nPawns; ///for optimization

        bool isKid(Node* kID);
        inline float calcUCB(); ///calculates the ucb formula for the node using the nSim from parent
        float calcUCBRAVE(unsigned long nSim, moveS nMove); ///returns the UCB-RAVE value of the position
        float calcBalanceConst(int movePosition); ///calculates the balance constant for UCB
        void addChildren(Node* pointToKid, unsigned char nmove);

        inline void saveResult(unsigned char result);

        Node(AI* parent, hashS NodeID, bool col, bool isNEnd, unsigned char nPaw);
        Node(); ///constructor for the unordered map

        Node& operator=(const Node& rhs);
    };

    struct UCIParams ///storing input and output of UCI
    {
        std::string input;
        std::string output;
        int error;

        void pushInput(std::string stream);
        UCIParams();
    };

private:
    std::unordered_map<hashS, Node> MCTStree; ///tree for nodes

    std::vector<MoveChr> movesForRAVE; ///vector of moves to calculate RAVE

    float cUCB; ///const for the UCB formula

    float cRAVE; ///square of the const for the RAVE formula

    ChessGame previousState; ///previous state of the game (matches the currentGame.hash() during AI::calcNextMove)

    ChessGame currentGame;

    UCIParams UCIQuery;

public:
    StateDetails details;

    void updateDetails();

    std::vector<std::pair<float, long>> kidsValue(hashS ID);

    int returnMovePosition(moveS nMove, bool colour);

    bool searchForNode(hashS ID);

    int checkmateInOne();

    std::pair<hashS, unsigned short> findBestChild(hashS pID, ChessGame game);

    unsigned short selectBestMove(hashS pID);

    void ravePropagation(std::vector<moveS> movesHistory, unsigned char simResult, bool isRootBlack);

    void backPropagation(std::vector<hashS> history, unsigned char simResult);

    int simulation(ChessGame game);

    unsigned char leafExpansion(ChessGame game, hashS pID);

    void nodeSelection(ChessGame game, hashS cID);

    int calcNextMove(unsigned short nSec); ///fixed time for each move

    void loadGame(ChessGame game);

    void treePreparation();

    AI();

    void loadConstants(float ncUCB, float ncRAVE);

    void makeMove(unsigned int nMove);

    std::vector<int> selfPlay(short time, short cap);

    void UCI(); ///UCI - Universal Chess Interface

    void startGame(unsigned short nSecTot, unsigned short nSecAdd); ///total time for game + additional sec after move

};

///For test purposes

struct ChosenMove
{
    std::string notation;
    unsigned index;
};
