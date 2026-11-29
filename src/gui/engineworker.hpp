#pragma once
#include "chess.hpp"
#include "engine.hpp"
#include <QMetaType>
#include <QObject>
#include <QString>

Q_DECLARE_METATYPE(ChessGame)
Q_DECLARE_METATYPE(ChessGame::Hash)

// Owns the engine and runs its searches.
//
// A search blocks for several seconds, so the worker is meant to be moved to a
// separate thread and be used only through queued signals and slots.
class EngineWorker : public QObject
{
    Q_OBJECT

public:
    EngineWorker();

public slots:

    // Searches for the best move in the given position. Emits either moveFound()
    // or failed() when done.
    void search(const ChessGame& position);

signals:

    // n - index of the move in the list of all possible moves
    // position - hash of the position that has been searched
    void moveFound(unsigned n, ChessGame::Hash position);

    void failed(const QString& reason);

private:

    Engine engine_;
};
