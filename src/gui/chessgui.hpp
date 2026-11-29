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

    // Makes a move on behalf of the human player.
    // Checks if a move is valid, and if it is changes the gamestate and
    // animates the position change. If the move is not a valid move or the
    // human is not allowed to move right now does nothing.
    // If the move is a promotion the gamestate is not changed yet, the promotion
    // picker is opened instead.
    // 'from' and 'to' need to be valid square indices (<0, 63>)
    Q_INVOKABLE void makeMove(int from, int to);

    // Finishes the pending promotion with the chosen piece (a value of
    // ChessGame::Piece). Does nothing if there is no pending promotion.
    Q_INVOKABLE void promote(int piece);

    // Closes the promotion picker without making a move.
    Q_INVOKABLE void cancelPromotion();

    // Makes the n-th move from the list of all possible moves and animates the
    // position change. Throws the same exceptions as ChessGame::makeMove(unsigned).
    void playMove(unsigned n);

    // Enables or disables moves made by the human player (disabled by default).
    // The human plays white, black's pieces can never be moved by them.
    void setInputEnabled(bool enabled);

    // If play_animation is set to true, plays the removal animation of the
    // piece at square_id and then removes it after it has finished playing.
    // If play_animation is set to false, removes the piece immediately.
    void removePiece(int square_id, bool play_animation = true);

    virtual ~ChessGui();

signals:

    // Emitted after the human player has made a move.
    void humanMoved();

public slots:

    void pieceSelected(int square_id);
    void pieceSelectionCancelled();

private slots:

    void pieceDelayedDelete();

private:

    QQuickItem* pieceAt(int square_id);
    void addMoveHighlight(int from, int to, bool is_capture, bool is_promotion);
    void clearMoveHighlights();
    bool humanCanMove() const;
    void updateInteractivePieces();
    void openPromotionPicker(int from, int to);
    void closePromotionPicker();

    // Same as makeMove but does not check the move for validity.
    void movePiece(int from, int to);

    void updatePosition(const ChessGame& new_position, bool animate_removal);

    QQmlComponent* pieceComponent_;
    QQmlComponent* highlightComponent_;
    QQmlComponent* promotionComponent_;
    std::vector<QQuickItem*> pieceVector_;
    std::vector<QQuickItem*> highlightsVector_;
    std::queue<QQuickItem*> toRemoveQueue_;

    // promotion picker and the move it was opened for, the picker is null if
    // there is no pending promotion
    QQuickItem* promotionPicker_ = nullptr;
    int promotionFrom_ = 0;
    int promotionTo_ = 0;

    bool inputEnabled_ = false;
};
