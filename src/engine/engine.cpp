#include "engine.hpp"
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

Engine::IDnMove::IDnMove(Node* pointToKid, unsigned char nm)
{
    pointer = pointToKid;
    nMove = nm;
}

Engine::Node::Node(Engine* parent, ChessGame::Hash NodeID, bool col, bool isNEnd)
{
    ref = parent;
    ID = NodeID;
    numerator = 0;
    denominator = 0;
    colour = col;
    canExpand = isNEnd;
}

Engine::Node::Node()
{
    ref = NULL;
    numerator = 0;
    denominator = 0;
    canExpand = false;
}

Engine::Node& Engine::Node::operator=(const Node& rhs)
{
    ref = rhs.ref;
    kids = rhs.kids;
    ID = rhs.ID;
    numerator = rhs.numerator;
    denominator = rhs.denominator;
    colour = rhs.colour;
    canExpand = rhs.canExpand;
    
    return *this;
}

Engine::Engine():Engine(std::random_device{}())
{
}

Engine::Engine(std::uint32_t seed) : randnum(seed)
{
    cUCB = 1.4142;
    treePreparation();
}

const Engine::Node* Engine::findNode(ChessGame::Hash ID) const
{
    auto it = MCTStree.find(ID);
    return it == MCTStree.end() ? nullptr : &it->second;
}

std::size_t Engine::treeSize() const
{
    return MCTStree.size();
}

void Engine::loadGame(ChessGame game)
{
    currentGameState = game;
    MCTStree.clear();
    treePreparation();
}

///Functions
void Engine::treePreparation()
{
    ChessGame::Hash currentID = currentGameState.hash();
    ///adding current node if it's not in tree

    if(MCTStree.find(currentID) == MCTStree.end())
        MCTStree[currentID] = Node(this, currentID, !currentGameState.blackMoves(), !currentGameState.ended());
}

void Engine::makeMove(unsigned int nMove)
{
    currentGameState.makeMove(nMove);
    treePreparation();
}

int Engine::checkmateInOne() ///there is no point to use the algorithm if the game ends in the next move
{
    ChessGame gamecopy = currentGameState;

    for(int i=0;i<(int)currentGameState.possibleMoves().size();++i)
    {
        gamecopy.makeMove(i);

        if(gamecopy.status() == ChessGame::Status::WhiteWon || gamecopy.status() == ChessGame::Status::BlackWon)
            return i;

        gamecopy = currentGameState;
    }

    return -1;
}

void Engine::Node::saveResult(unsigned char result)
{
    ///result: 0 if white won and 1 if black
    if(result == 2) ///if draw it counts as 1 no matter the colour
    {
        ++numerator;
        ++denominator;
    }
    else if(result == colour) ///if the result matches the colour of the node it counts as a win
    {
        numerator+=2;
        ++denominator;
    }
    else ///otherwise it's a lose
    {
        ++denominator;
    }
}

void Engine::Node::addChild(Node* pointToKid, unsigned char nmove)
{
    kids.emplace_back(Engine::IDnMove(pointToKid, nmove));
}

float Engine::Node::calcUCB(unsigned int nSim) const
{
    return (denominator ? 
           ((numerator/(2.0f*denominator)) + ref->cUCB*sqrt(log((float)nSim)/denominator))
           : std::numeric_limits<float>::max());
}

int Engine::selectBestMove(ChessGame::Hash currentID)
{
    unsigned int maxDenum = 0;
    unsigned short bMove = -1;
    std::vector<IDnMove> kids = MCTStree[currentID].kids;

    for(const auto& kid: kids)
    {
        if(kid.pointer->denominator >= maxDenum)
        {
            bMove = kid.nMove;
            maxDenum = kid.pointer->denominator;
        }
    }
    
    return bMove;
}

std::pair<ChessGame::Hash, unsigned char> Engine::findBestChild(ChessGame::Hash parentID)
{
    float maxUCB = 0, curUCB;
    ChessGame::Hash bID;
    std::vector<IDnMove> kids = MCTStree[parentID].kids;
    unsigned int nSim = MCTStree[parentID].denominator;
    unsigned char bMove;

    for(const auto& kid: kids)
    {
        curUCB = kid.pointer->calcUCB(nSim);

        ///no point in checking if there is a max value
        if(curUCB == std::numeric_limits<float>::max())
            return std::make_pair(kid.pointer->ID, kid.nMove);

        if(curUCB >= maxUCB)
        {
            maxUCB = curUCB;
            bID = kid.pointer->ID;
            bMove = kid.nMove;
        }
    }

    return std::make_pair(bID, bMove);
}

///Step 4 - Backpropagation
void Engine::backPropagation(std::vector<ChessGame::Hash> history, unsigned char simResult)
{
    while (!history.empty())
    {
        MCTStree[history.back()].saveResult(simResult);
        history.pop_back();
    }
    
}

///Step 3 - Simulation
unsigned char Engine::simulation(ChessGame game)
{
    unsigned short movesCount = 0; ///moves done in this simulation
    while(!game.ended())
    {
        std::uniform_int_distribution<> possibleMoves(0, game.possibleMoves().size()-1); ///generating random number from possible moves
        ++movesCount;
        game.makeMove(possibleMoves(randnum));

        if(movesCount > 200) ///if more than 200 moves -> draw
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

///Step 2 - Expansion
unsigned char Engine::leafExpansion(ChessGame game, ChessGame::Hash parentID)
{
    ChessGame gamecopy = game;
    ChessGame::Hash currentID;

    MCTStree[parentID].kids.reserve(gamecopy.possibleMoves().size());

    for(int i=0;i<(int)gamecopy.possibleMoves().size();++i)
    {
        game.makeMove(i);
        currentID = game.hash();

        ///node will be added only if it doesnt exists already
        if(MCTStree.find(currentID) == MCTStree.end())
        {
            ///if the game ends we can no longer expand the leaf
            MCTStree[currentID] = Node(this, currentID, !MCTStree[parentID].colour, !game.ended());
        }

        //adding child to parent
        MCTStree[parentID].addChild(&MCTStree[currentID], i);

        game = gamecopy;
    }

    ///chosing random leaf
    std::uniform_int_distribution<> possibleMoves(0, game.possibleMoves().size()-1); ///generating the random number
    game.makeMove(possibleMoves(randnum));
    ChessGame::Hash randomID = game.hash();

    unsigned char simResult = MCTStree[randomID].colour; ///if this node ends the game then the simulation is a win

    if(MCTStree[randomID].canExpand)
        simResult = simulation(game);
    else if(game.status() == ChessGame::Status::Draw)
        simResult = 2;


    ///Updating the leaf, rest will be handled by propagation
    MCTStree[randomID].saveResult(simResult);

    return simResult;
}

///Step 1 - Selection of the best leaf
void Engine::nodeSelection(ChessGame game, ChessGame::Hash currentID)
{
    ///history for propagation
    std::vector<ChessGame::Hash> history = {currentID};

    unsigned char nextMove;

    ///The same node can be reached by different moves, and whether the game is drawn by repetition depends on them
    ///That's why only the game itself can tell if it has ended, not the node
    while(!game.ended() && !MCTStree[currentID].kids.empty())
    {
        std::tie(currentID, nextMove) = findBestChild(currentID);
        history.push_back(currentID);
        game.makeMove(nextMove);
    }

    unsigned char simResult;

    ///Since there is no kids of this node, we expand the leaf
    if(!game.ended())
        simResult = leafExpansion(game, currentID);
    else if(game.status() == ChessGame::Status::Draw)
        simResult = 2;
    else
        simResult = MCTStree[currentID].colour;
        
    ///Propagation of the result
    backPropagation(history, simResult);
}

///Main function

template <typename Predicate>
int Engine::search(Predicate keepSearching)
{
    ///Firstly checking if the game ends in one move
    int isCheckmate = checkmateInOne();

    if(isCheckmate != -1)
    {
        makeMove(isCheckmate); ///keeping the internal game state in sync with the returned move
        return isCheckmate;
    }

    ChessGame::Hash currentID = currentGameState.hash();

    ///Main loop
    while(keepSearching())
    {
        nodeSelection(currentGameState, currentID);
    }

    ///when the search ends, choosing the best move
    int bestMove = selectBestMove(currentID);
    makeMove(bestMove);
    return bestMove;
}

int Engine::calcNextMove(unsigned short nSec) ///return the best move in the game, on the level after nSec
{
    if(nSec == 0)
        throw std::invalid_argument("Search time must be at least 1 second");

    auto endTime = std::chrono::high_resolution_clock::now() + std::chrono::seconds(nSec);

    return search([endTime] { return std::chrono::high_resolution_clock::now() < endTime; });
}

int Engine::calcNextMoveIterations(unsigned int nIterations)
{
    if(nIterations == 0)
        throw std::invalid_argument("Number of iterations must be at least 1");

    return search([&nIterations] { return nIterations-- > 0; });
}