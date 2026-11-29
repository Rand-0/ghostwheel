#include "engineworker.hpp"
#include <exception>

namespace
{
constexpr unsigned short SEARCH_SECONDS = 3;
}

EngineWorker::EngineWorker()
{
    // required for queued connections between threads
    qRegisterMetaType<ChessGame>("ChessGame");
    qRegisterMetaType<ChessGame::Hash>("ChessGame::Hash");
}

void EngineWorker::search(const ChessGame& position)
{
    unsigned n;

    // an exception leaving a slot would terminate the whole program
    try
    {
        engine_.loadGame(position);
        n = static_cast<unsigned>(engine_.calcNextMove(SEARCH_SECONDS));
    }
    catch (const std::exception& e)
    {
        emit failed(QString::fromUtf8(e.what()));
        return;
    }

    emit moveFound(n, position.hash());
}
