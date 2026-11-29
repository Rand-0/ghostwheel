#pragma once
#include "chess.hpp"
#include <QObject>
#include <QString>
#include <QThread>

class ChessGui;

// Runs a game between a human (white) and the engine (black).
//
// The position shown by ChessGui is the only source of truth, it is sent to the
// engine as a whole with every search request.
class GameController : public QObject
{
    Q_OBJECT

public:

    // gui must outlive the controller
    explicit GameController(ChessGui& gui);

    // Blocks until the search in progress (if any) is finished.
    virtual ~GameController();

    void start();

signals:

    // description of the current state of the game
    void titleChanged(const QString& title);

    void searchRequested(const ChessGame& position);

private slots:

    // Decides what happens next in the current position: the human moves, the
    // engine moves or the game has ended.
    void nextTurn();

    void engineMoveFound(unsigned n, ChessGame::Hash position);
    void engineFailed(const QString& reason);

private:

    ChessGui& gui_;
    QThread engineThread_;
};
