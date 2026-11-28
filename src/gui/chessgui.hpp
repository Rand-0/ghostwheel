#pragma once
#include "chess.hpp"
#include <QObject>
#include <QByteArray>
#include <vector>
#include <queue>
#include <string>

class QQmlEngine;
class QQuickItem;
class QQmlComponent;

class ChessGui : public QObject, public ChessGame
{
    Q_OBJECT

public:
    ChessGui(QQmlEngine* engine, QQuickItem* parent);

    void addPiece(const QByteArray& type, int square_id, bool is_black);
    void setPosition(const std::string& fen_position);

    // Checks if a move is valid, and if it is changes the gamestate and
    // animates the position change. If the move is not a valid move does
    // nothing.
    // 'from' and 'to' need to be valid square indices (<0, 63>)
    Q_INVOKABLE void makeMove(int from, int to);

    // If play_animation is set to true, plays the removal animation of the
    // piece at square_id and then removes it after it has finished playing.
    // If play_animation is set to false, removes the piece immediately.
    void removePiece(int square_id, bool play_animation = true);

    virtual ~ChessGui();

public slots:

    void pieceSelected(int square_id);
    void pieceSelectionCancelled();

private slots:

    void pieceDelayedDelete();

private:

    QQuickItem* pieceAt(int square_id);
    void addMoveHighlight(int from, int to, bool is_capture, bool is_promotion);
    void clearMoveHighlights();

    // Same as makeMove but does not check the move for validity.
    void movePiece(int from, int to);

    void updatePosition(const ChessGame& new_position, bool animate_removal);

    QQmlComponent* pieceComponent_;
    QQmlComponent* highlightComponent_;
    std::vector<QQuickItem*> pieceVector_;
    std::vector<QQuickItem*> highlightsVector_;
    std::queue<QQuickItem*> toRemoveQueue_;
};
