#include "gamecontroller.hpp"
#include "chessgui.hpp"
#include "engineworker.hpp"
#include <QDebug>

GameController::GameController(ChessGui& gui) : gui_(gui)
{
    auto worker = new EngineWorker;
    worker->moveToThread(&engineThread_);

    connect(&engineThread_, &QThread::finished, worker, &QObject::deleteLater);
    connect(this, &GameController::searchRequested, worker, &EngineWorker::search);
    connect(worker, &EngineWorker::moveFound, this, &GameController::engineMoveFound);
    connect(worker, &EngineWorker::failed, this, &GameController::engineFailed);
    connect(&gui_, &ChessGui::humanMoved, this, &GameController::nextTurn);

    engineThread_.start();
}

GameController::~GameController()
{
    engineThread_.quit();
    engineThread_.wait();
}

void GameController::start()
{
    nextTurn();
}

void GameController::nextTurn()
{
    switch (gui_.status())
    {
    case ChessGame::Status::WhiteWon:
        gui_.setInputEnabled(false);
        emit titleChanged("Checkmate, White wins");
        return;
    case ChessGame::Status::BlackWon:
        gui_.setInputEnabled(false);
        emit titleChanged("Checkmate, Black wins");
        return;
    case ChessGame::Status::Draw:
        gui_.setInputEnabled(false);
        emit titleChanged("Draw");
        return;
    case ChessGame::Status::InProgress:
        break;
    }

    if (gui_.blackMoves())
    {
        gui_.setInputEnabled(false);
        emit titleChanged("Thinking...");
        emit searchRequested(gui_);
    }
    else
    {
        gui_.setInputEnabled(true);
        emit titleChanged("Your move");
    }
}

void GameController::engineMoveFound(unsigned n, ChessGame::Hash position)
{
    // the position has changed since the search was requested
    if (position != gui_.hash())
    {
        return;
    }

    gui_.playMove(n);
    nextTurn();
}

void GameController::engineFailed(const QString& reason)
{
    qWarning() << "Engine error:" << reason;
    gui_.setInputEnabled(false);
    emit titleChanged("Engine error");
}
