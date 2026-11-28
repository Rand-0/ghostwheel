#include "algorithm.hpp"
#include "chess.hpp"
#include <unordered_map>
#include <vector>
#include <random>
#include <utility>
#include <limits>
#include <stdexcept>
#include <cmath>
#include <tuple>
#include <chrono>
#include <algorithm>

///DEFINITIONS

static std::mt19937 randnum(std::random_device{}()); ///generating random number

///StateDetails

AI::StateDetails::StateDetails()
{
    deepestNode = 0;
    treeSize = 0;
    simCount = 0;
    bestMoveRatio = 0;
    bestMoveShare = 0;
    nodesDeleted = 0;
}

///MoveChr

AI::MoveChr::MoveChr(moveS cMove, bool isBlack)
{
    gMove = cMove;
    colour = isBlack;
    denominatorPrim = 0;
    numeratorPrim = 0;
}

std::pair<float, unsigned int> AI::MoveChr::returnPrimValues() ///returns RAVE characteristics for a move
{
    return std::make_pair(numeratorPrim, denominatorPrim);
}

inline float AI::MoveChr::calcRAVEValue() ///calculates the RAVE part of UCB
{
    return (denominatorPrim ? numeratorPrim/denominatorPrim : std::numeric_limits<float>::max());
}

inline void AI::MoveChr::saveResultPrim(unsigned char result) ///result: 0 if white won and 1 if black
{
    if(result == 2) ///if draw it counts as 0.5 no matter the colour
    {
        numeratorPrim+=0.5;
        ++denominatorPrim;
    }
    else if(result == colour) ///if the result matches the colour of the node it counts as a win
    {
        ++denominatorPrim;
        ++numeratorPrim;
    }
    else ///otherwise it's a lose
    {
        ++denominatorPrim;
    }
}

///NODE

AI::IDnMove::IDnMove(Node* pointToKid, unsigned char nm)
{
    pointer = pointToKid;
    nMove = nm;
}

AI::Node::Node(AI* parent, hashS NodeID, bool col, bool isNEnd, unsigned char nPaw)
{
    ref = parent;
    ID = NodeID;
    numerator = 0;
    denominator = 0;
    colour = col;
    canExpand = isNEnd;
    nPawns = nPaw;
}

AI::Node::Node()
{
    ref = NULL;
    numerator = 0;
    denominator = 0;
    canExpand = false;
    nPawns = 0;
}

AI::Node& AI::Node::operator=(const Node& rhs)
{
    ref = rhs.ref;
    kids = rhs.kids;
    ID = rhs.ID;
    numerator = rhs.numerator;
    denominator = rhs.denominator;
    colour = rhs.colour;
    canExpand = rhs.canExpand;
    nPawns = rhs.nPawns;
    
    return *this;
}

void AI::Node::addChildren(Node* pointToKid, unsigned char nmove)
{
#ifdef DEBUG_MODE
    for(int i=0;i<(int)kids.size();++i)
        if(kids[i].pointer == pointToKid)
            throw std::logic_error("This node already exists as a child of this parent!");
#endif //DEBUG

    kids.push_back(AI::IDnMove(pointToKid, nmove));
}

bool AI::Node::isKid(Node* pointToKid)
{
    for(int i=0;i<(int)kids.size();++i)
        if(kids[i].pointer == pointToKid)
            return true;

    return false;
}

float AI::Node::calcBalanceConst(int movePosition) ///returns the balance const for the algorithm
{
    return ((movePosition == -1) ? 0 :
            (ref->movesForRAVE[movePosition].denominatorPrim/
            (ref->movesForRAVE[movePosition].denominatorPrim + denominator + 4*ref->cRAVE*ref->movesForRAVE[movePosition].denominatorPrim*denominator)));
}

inline float AI::Node::calcUCB() ///calculates the node part for UCB formula
{
    return (numerator/denominator);
}

float AI::Node::calcUCBRAVE(unsigned long nSim, moveS nMove) ///algorithm chooses the node for selection process based on this value, nSim must come from the parent!
{
    int movePosition = ref->returnMovePosition(nMove, colour);
    float balanceConst = calcBalanceConst(movePosition);
    float RAVEValue = ((movePosition == -1) ? 0 : ref->movesForRAVE[movePosition].calcRAVEValue());

    return (denominator ?
           ((1-balanceConst)*calcUCB() + balanceConst*RAVEValue + ref->cUCB*sqrt(log(nSim)/denominator))
           : std::numeric_limits<float>::max());
}

inline void AI::Node::saveResult(unsigned char result) ///result: 0 if white won and 1 if black
{
    if(result == 2) ///if draw it counts as 0.5 no matter the colour
    {
        numerator+=0.5;
        ++denominator;
    }
    else if(result == colour) ///if the result matches the colour of the node it counts as a win
    {
        ++denominator;
        ++numerator;
    }
    else ///otherwise it's a lose
    {
        ++denominator;
    }
}

///FUNCTIONS

///Functions for tests and optimization purposes

void AI::updateDetails() ///updates characteristics of the current game state
{
    hashS cID = previousState.hash();
    ChessGame game = previousState;

    details.treeSize = MCTStree.size();
    details.simCount = MCTStree[cID].denominator;
    details.bestMoveRatio = MCTStree[currentGame.hash()].numerator/MCTStree[currentGame.hash()].denominator;
    details.bestMoveShare = (float)MCTStree[currentGame.hash()].denominator/details.simCount;
    details.bestPath.clear();

    while(!MCTStree[cID].kids.empty())
    {
        details.bestPath.push_back(findBestChild(cID, game).second);
        game.makeMove(details.bestPath.back());
        cID = game.hash();
    }

    details.desiredGameState = game;
}

std::vector<int> AI::selfPlay(short time, short cap)
{
    std::vector<int> movesDone;

    while(!currentGame.ended() && movesDone.size() <= cap)
    {
        movesDone.push_back(calcNextMove(time));
    } 

    return movesDone;
}

std::vector<std::pair<float, long>> AI::kidsValue(hashS ID) ///testMovesValues()
{
    std::vector<std::pair<float, long>> values;

    for(int i=0;i<(int)MCTStree[ID].kids.size();++i)
        values.push_back(std::make_pair(MCTStree[ID].kids[i].pointer->numerator, MCTStree[ID].kids[i].pointer->denominator));

    return values;
}

///Auxiliary functions

unsigned char calcPawnsCheckSum(ChessGame* game) ///Creates a checksum for pawns count xy, where x - count of black pawns and y - count of white pawns
{
    return (game->countPieces(ChessGame::Piece::pawn, false) + 10 * game->countPieces(ChessGame::Piece::pawn, true));
}

int AI::returnMovePosition(moveS nMove, bool colour) ///returns the position of the move in the moves vector
{
    for(int i=0;i<(int)movesForRAVE.size();++i)
        if(movesForRAVE[i].gMove == nMove)
            if(movesForRAVE[i].colour == colour)
                return i;

    return -1; ///otherwise it returns -1
}

bool AI::searchForNode(hashS ID) ///checks if the node exist in tree
{
    return (MCTStree.find(ID) != MCTStree.end());
}

int AI::checkmateInOne() ///there is no point to use the algorithm if the game ends in the next move
{
    ChessGame gamecopy = currentGame;

    for(int i=0;i<(int)currentGame.possibleMoves().size();++i)
    {
        gamecopy.makeMove(i);

        if(gamecopy.status() == ChessGame::Status::WhiteWon || gamecopy.status() == ChessGame::Status::BlackWon)
            return i;

        gamecopy = currentGame;
    }

    return -1;
}

void AI::loadGame(ChessGame game)
{
    currentGame = game;
    treePreparation();
}

AI::AI()
{
   cUCB = 0.8;
   cRAVE = 9;
   treePreparation();
}

void AI::loadConstants(float ncUCB, float ncRAVE)
{
    cUCB = ncUCB;
    cRAVE = ncRAVE;
}

void AI::makeMove(unsigned int nMove)
{
    currentGame.makeMove(nMove);
    treePreparation();
}

void AI::treePreparation()
{
    hashS cID = currentGame.hash();

    ///checking if the current node is in tree
    if(MCTStree.find(cID) != MCTStree.end())
        return;

    MCTStree[cID] = Node(this, cID, !currentGame.blackMoves(), !currentGame.ended(), calcPawnsCheckSum(&currentGame)); ///adding the current node to the tree

#ifdef DEBUG_MODE
    if(MCTStree.empty() || MCTStree.find(cID) == MCTStree.end())
            throw std::logic_error("Adding the starting node has failed!");
#endif // DEBUG
}

std::pair<hashS, unsigned short> AI::findBestChild(hashS pID, ChessGame game) ///returns the ID and move of the child from the parent pID with highest UCB-RAVE
{
    float maxUCB = 0, curUCB;
    hashS bID;
    unsigned short bMove;
    std::vector<IDnMove> kids = MCTStree[pID].kids;
    unsigned int nSim = MCTStree[pID].denominator; ///total simulations from their's parent

#ifdef DEBUG_MODE
    if(kids.empty())
            throw std::logic_error("This node has no kids!");
#endif // DEBUG

    for(int i=0;i<(int)kids.size();++i)
    {

#ifdef DEBUG_MODE
        if(MCTStree.find(kids[i].pointer->ID) == MCTStree.end())
            throw std::logic_error("This node does not exist in the tree!");
#endif // DEBUG

        curUCB = kids[i].pointer->calcUCBRAVE(nSim, game.possibleMoves()[kids[i].nMove]);

        if(curUCB >= maxUCB)
        {
            bID = kids[i].pointer->ID;
            bMove = kids[i].nMove;
            maxUCB = curUCB;
        }
    }

    return std::make_pair(bID, bMove);
}

unsigned short AI::selectBestMove(hashS pID) ///returns a move from the best node
{
    unsigned int maxDenum = 0;
    unsigned short bMove = -1;
    std::vector<IDnMove> kids = MCTStree[pID].kids;

#ifdef DEBUG_MODE
    if(kids.empty())
        throw std::logic_error("This node has no kids - not able to choose best move!");
#endif // DEBUG

    for(int i=0;i<(int)kids.size();++i)
    {
#ifdef DEBUG_MODE
        if(MCTStree.find(kids[i].pointer->ID) == MCTStree.end())
            throw std::logic_error("When selecting best move - this node does not exist in the tree!");
#endif // DEBUG

        if(kids[i].pointer->denominator >= maxDenum)
        {
            bMove = kids[i].nMove;
            maxDenum = kids[i].pointer->denominator;
        }
    }

    return bMove;
}

///Functions of the algorithm

///RAVE (step 4.2)

void AI::ravePropagation(std::vector<moveS> movesHistory, unsigned char simResult, bool isRootBlack)
{
    if(movesHistory.size() % 2 == 1) ///setting the colour flag accordingly to the colour of the last move
        isRootBlack = !isRootBlack;

    int movePosition;

    while(!movesHistory.empty())
    {
        movePosition = returnMovePosition(movesHistory.back(), isRootBlack);
        if(movePosition == -1) ///if the move does not exists in the vector
        {
            movesForRAVE.push_back(MoveChr(movesHistory.back(), isRootBlack));
            movesForRAVE.back().saveResultPrim(simResult);
        }
        else ///otherwise updating its result
            movesForRAVE[movePosition].saveResultPrim(simResult);

        movesHistory.pop_back();
        isRootBlack = !isRootBlack;
    }
}

///Propagation (step 4.1)

void AI::backPropagation(std::vector<hashS> history, unsigned char simResult)
{
    ///Updating the result for the nodes that has been selected earlier, except of the last leaf
    while(!history.empty())
    {
        MCTStree[history.back()].saveResult(simResult);
        history.pop_back();
    }
}

///Simulation (step 3)

int AI::simulation(ChessGame game)
{
    unsigned short moveCount = 0; ///moves done in this simulation
    while(!game.ended())
    {
        std::uniform_int_distribution<> possibleMoves(0, game.possibleMoves().size()-1); ///generating random number from possible moves
        ++moveCount;
        game.makeMove(possibleMoves(randnum));

        if(moveCount > 500) ///if more than 500 moves -> draw
            return 2;
    }

    switch (game.status()) ///returning the simulation result
    {
    case ChessGame::Status::WhiteWon:
        return 0;
    case ChessGame::Status::BlackWon:
        return 1;
    case ChessGame::Status::Draw:
        return 2;
    default:
        throw std::logic_error("Invalid game status in simulation()");
    }
}

///Expansion (step 2)

unsigned char AI::leafExpansion(ChessGame game, hashS pID) ///ID of the parent, returns the result of the simulation
{
    ChessGame gamecopy = game;
    hashS cID;

    std::uniform_int_distribution<> possibleMoves(0, game.possibleMoves().size()-1); ///generating the random number
    int rMove = (possibleMoves(randnum)); ///choosing random leaf
    hashS rID = {0, 0}; ///ID of random leaf

    for(int i=0;i<(int)gamecopy.possibleMoves().size();++i)
    {
        game.makeMove(i);
        cID = game.hash();

        ///the node will be added only if not exists on this level
        if(MCTStree.find(cID) == MCTStree.end())
        {
            ///if the game ends this leaf can no longer be expanded, otherwise it can be
            game.ended() ? (MCTStree[cID] = Node(this, cID, !MCTStree[pID].colour, false, calcPawnsCheckSum(&game))) : 
            (MCTStree[cID] = Node(this, cID, !MCTStree[pID].colour, true, calcPawnsCheckSum(&game)));
        }

#ifdef DEBUG_MODE
    if(MCTStree[cID].canExpand == game.ended())
            throw std::logic_error("The node can be expanded whereas the game has ended!");
#endif // DEBUG

        MCTStree[pID].addChildren(&MCTStree[cID], i); ///adding child to the parent

        game = gamecopy; ///resetting the game
    }

    game.makeMove(rMove); ///game after random move
    rID = game.hash(); ///random leaf ID

#ifdef DEBUG_MODE
    if(rID.hi == 0 && rID.lo == 0)
            throw std::logic_error("The node that has been selected randomly does not exist!");
#endif // DEBUG

    unsigned char simResult = MCTStree[rID].colour; ///if this node ends the game then the simulation is a win

    if(MCTStree[rID].canExpand) ///checking if the game has not ended after this move
        simResult = simulation(game); ///calling the simulation otherwise
    else if(game.status() == ChessGame::Status::Draw) ///checking if the node ends with a draw
        simResult = 2;

    ///Updating the result for this node - rest will be done during propagation
    MCTStree[rID].saveResult(simResult);

    return simResult;
}

///Selection (step 1)

void AI::nodeSelection(ChessGame game, hashS cID)
{
    ///history for propagation
    std::vector<hashS> history;
    std::vector<moveS> movesHistory;

    history.push_back(cID); ///adding the current node to the history
    unsigned short nextMove;

    short nodeDepth = 0;

    ///selecting the leaf node via loop
    while(!MCTStree[cID].kids.empty()) ///loop goes as long as the node is not a leaf
    {

#ifdef DEBUG_MODE
    if(game.ended())
            throw std::logic_error("The game has ended - this node should not have kids!");
#endif // DEBUG
        ++nodeDepth;
        std::tie(cID, nextMove) = findBestChild(cID, game);
        history.push_back(cID);
        movesHistory.push_back(game.possibleMoves()[nextMove]);
        game.makeMove(nextMove); ///the game need to be updated to match the current ID

#ifdef DEBUG_MODE
    if(game.hash() != cID)
            throw std::logic_error("Current ID does not match the game ID!");
#endif // DEBUG
    }

    if(nodeDepth >= details.deepestNode) ///for optimization purposes
        details.deepestNode = nodeDepth;

#ifdef DEBUG_MODE
    if(MCTStree[cID].canExpand == game.ended())
    {
        if(MCTStree[cID].canExpand)
            throw std::logic_error("The leaf cannot be expanded even though the game has not ended");
        else
            throw std::logic_error("The leaf can be expanded even though the game has ended");
    }
#endif // DEBUG

    unsigned char simResult; ///result of the upcoming simulation

    ///When the leaf is selected, it's time for expansion
    if(MCTStree[cID].canExpand)
        simResult = leafExpansion(game, cID); ///if the leaf can be expanded
    else if(game.status() == ChessGame::Status::Draw)
        simResult = 2; ///checking if it's a draw
    else
        simResult = MCTStree[cID].colour; ///otherwise it's a "win" for this leaf

    ///Propagation of the result
    backPropagation(history, simResult);
    ravePropagation(movesHistory, simResult, MCTStree[history.front()].colour);
}

///Main function

int AI::calcNextMove(unsigned short nSec) ///return the best move in the game, on the level after nSec
{
    ///Defining the duration of the main loop
    std::chrono::seconds time(nSec);
    auto start = std::chrono::high_resolution_clock::now();

    ///Preparing the tree if it's the first run
    hashS currentID = currentGame.hash();
    
    /// setting the previous game state
    previousState = currentGame;

    ///Firstly checking if the game ends in one move
    int isCheckmate = checkmateInOne();

    if(isCheckmate != -1)
        return isCheckmate;

    ///creating an iterator pointing to start of tree to optimize memory
    std::unordered_map<hashS, Node>::iterator it = MCTStree.begin();
    unsigned char nPawns = MCTStree[currentID].nPawns;
    std::vector<hashS>* nodesToDel = new std::vector<hashS>();

    std::for_each(MCTStree.begin(), MCTStree.end(), [nPawns, nodesToDel](std::pair<hashS, Node> i)
    {
        if(((i.second.nPawns / 10) > (nPawns / 10)) || ((i.second.nPawns % 10) > (nPawns % 10)))
            nodesToDel->push_back(i.first);
    });

    details.nodesDeleted += nodesToDel->size();

    while(nodesToDel->size())
    {
        MCTStree.erase(nodesToDel->back());
        nodesToDel->pop_back();
    }

    ///Main loop
    while(std::chrono::high_resolution_clock::now() - start < time)
    {
        nodeSelection(currentGame, currentID); ///call nodeSelection for the whole duration
    }

    movesForRAVE.clear(); ///for testing purposes

    makeMove(selectBestMove(currentID)); ///keeping the game in class updated for the next move

    ///when the time ends, choosing the best move
    return selectBestMove(currentID);
}

///Interface

void AI::startGame(unsigned short nSecTot, unsigned short nSecAdd)
{
    if(!nSecTot)
        calcNextMove(std::numeric_limits<unsigned short>::max());
}
