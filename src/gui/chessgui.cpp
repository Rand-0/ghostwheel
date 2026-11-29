#include "chessgui.hpp"
#include "chess.hpp"
#include <QQmlComponent>
#include <QDebug>
#include <QQuickItem>
#include <QVector>
#include <QtQuick>
#include <set>

void printQmlComponentErrors(QQmlComponent* component)
{
    auto errors = component->errors();
    qDebug() << "Error with QQmlComponent: " << component->objectName();

    for (auto& e : errors)
    {
        qDebug() << e.toString();
        qDebug() << e.description();
    }
}

inline QByteArray pieceTypeToString(ChessGame::Piece type)
{
    switch (type)
    {
    case ChessGame::Piece::knight:
        return "knight";
    case ChessGame::Piece::bishop:
        return "bishop";
    case ChessGame::Piece::rook:
        return "rook";
    case ChessGame::Piece::queen:
        return "queen";
    case ChessGame::Piece::pawn:
        return "pawn";
    case ChessGame::Piece::king:
        return "king";
    default:
        qDebug() << "pieceTypeToString(): invalid piece type";
        return "";
    }
}

ChessGui::ChessGui(QQmlEngine *engine, QQuickItem *parent)
{
    pieceComponent_ = new QQmlComponent(
                engine, QUrl("qrc:/resources/Piece.qml"), parent);
    highlightComponent_ = new QQmlComponent(
                engine, QUrl("qrc:/resources/MoveHighlight.qml"), parent);
    promotionComponent_ = new QQmlComponent(
                engine, QUrl("qrc:/resources/PromotionPicker.qml"), parent);

    if (pieceComponent_->isError())
    {
        printQmlComponentErrors(pieceComponent_);
    }
    if (highlightComponent_->isError())
    {
        printQmlComponentErrors(highlightComponent_);
    }
    if (promotionComponent_->isError())
    {
        printQmlComponentErrors(promotionComponent_);
    }

    auto pieces = piecesList();
    for (auto p : pieces)
    {
        addPiece(pieceTypeToString(std::get<2>(p)), std::get<0>(p), std::get<1>(p));
    }
}

void ChessGui::addPiece(const QByteArray &type, int square_id, bool is_black)
{
    QObject* object_instance = pieceComponent_->createWithInitialProperties(
                {{"is_black", is_black}});
    if (!object_instance)
    {
        qDebug() << "Error creating object from component";
        return;
    }

    QQuickItem* item_instance = qobject_cast<QQuickItem*>(object_instance);
    if (!item_instance)
    {
        qDebug() << "Error casting to QQuickItem";
        return;
    }

    item_instance->setParentItem(qobject_cast<QQuickItem*>(pieceComponent_->parent()));

    // start on-behavior animation by setting initial properties
    item_instance->setProperty("type", type);
    item_instance->setProperty("square_id", square_id);

    QObject::connect(
                item_instance, SIGNAL(selected(int)),
                this, SLOT(pieceSelected(int)));

    pieceVector_.push_back(item_instance);
}

void ChessGui::setPosition(const std::string& fen_position)
{
    ChessGame new_position;
    new_position.loadFEN(fen_position);
    updatePosition(new_position, true);
}

void ChessGui::makeMove(int from, int to)
{
    if (!humanCanMove())
    {
        return;
    }

    const auto& moves = possibleMoves();

    for (unsigned i = 0; i < moves.size(); ++i)
    {
        if (moves[i].src_square == from && moves[i].trg_square == to)
        {
            if (moves[i].promotion)
            {
                openPromotionPicker(from, to);
            }
            else
            {
                playMove(i);
                emit humanMoved();
            }
            return;
        }
    }
}

void ChessGui::promote(int piece)
{
    if (!promotionPicker_)
    {
        return;
    }

    closePromotionPicker();
    const auto& moves = possibleMoves();

    for (unsigned i = 0; i < moves.size(); ++i)
    {
        if (moves[i].src_square == promotionFrom_
            && moves[i].trg_square == promotionTo_
            && moves[i].promotion
            && static_cast<int>(moves[i].promotion_piece) == piece)
        {
            playMove(i);
            emit humanMoved();
            return;
        }
    }
}

void ChessGui::cancelPromotion()
{
    closePromotionPicker();
    clearMoveHighlights();
}

void ChessGui::playMove(unsigned n)
{
    ChessGame new_position = *this;
    new_position.makeMove(n);
    updatePosition(new_position, false);
    clearMoveHighlights();
}

void ChessGui::setInputEnabled(bool enabled)
{
    inputEnabled_ = enabled;

    if (!enabled)
    {
        closePromotionPicker();
        clearMoveHighlights();
    }

    updateInteractivePieces();
}

void ChessGui::removePiece(int square_id, bool play_animation)
{
    for (auto it = pieceVector_.cbegin(); it != pieceVector_.cend(); ++it)
    {
        auto curr_elem = *it;

        if (curr_elem->property("square_id") == square_id)
        {
            if (play_animation)
            {
                // move piece to a square offscreen and start animation
                int offscreen_square_id = 
                    curr_elem->property("is_black").toBool() ? -13 : 76;

                curr_elem->setProperty("square_id", offscreen_square_id);


                // remove object after the animation has finished
                toRemoveQueue_.push(curr_elem);
                QObject::connect(
                            curr_elem, SIGNAL(animationFinished()),
                            this, SLOT(pieceDelayedDelete()));
            }
            else
            {
                curr_elem->deleteLater();
            }

            pieceVector_.erase(it);
            return;
        }
    }

    qDebug() << "No piece found with 'square_id' == " << square_id;
}

ChessGui::~ChessGui()
{
    delete promotionPicker_;

    for (auto piece : pieceVector_)
    {
        delete piece;
    }
}

void ChessGui::pieceSelected(int square_id)
{
    clearMoveHighlights();

    if (!humanCanMove())
    {
        return;
    }

    auto move_list = ChessGame::possibleMoves();
    for (auto& move : move_list)
    {
        // display only one of the possible promotion-moves to avoid duplicate
        // move highlights
        if (move.src_square == square_id && int(move.promotion_piece) == 0)
        {
            addMoveHighlight(
                move.src_square, move.trg_square, move.capture, move.promotion);
        }
    }
}

void ChessGui::pieceSelectionCancelled()
{
    clearMoveHighlights();
}

void ChessGui::pieceDelayedDelete()
{
    toRemoveQueue_.front()->deleteLater();
    toRemoveQueue_.pop();
}

QQuickItem *ChessGui::pieceAt(int square_id)
{
    for (auto it = pieceVector_.cbegin(); it != pieceVector_.cend(); ++it)
    {
        if ((*it)->property("square_id") == square_id)
        {
            return *it;
        }
    }

    return nullptr;
}

void ChessGui::addMoveHighlight(int from, int to, bool is_capture, bool is_promotion)
{
    auto piece = pieceAt(from);
    auto piece_source = piece->property("source");

    auto highlight_item = qobject_cast<QQuickItem*>(
                highlightComponent_->createWithInitialProperties(
                    {{"square_id", to},
                     {"selected_square", from},
                     {"source", piece_source},
                     {"capture", is_capture},
                     {"promotion", is_promotion}}));

    if (!highlight_item)
    {
        qDebug() << "Error creating instance of MoveHighlight";
        return;
    }

    highlight_item->setProperty("square_id", to);

    highlight_item->setParentItem(qobject_cast<QQuickItem*>(highlightComponent_->parent()));
    highlightsVector_.push_back(highlight_item);
}

void ChessGui::clearMoveHighlights()
{
    for (auto h : highlightsVector_)
    {
        h->deleteLater();
    }
    highlightsVector_.clear();
}

bool ChessGui::humanCanMove() const
{
    return inputEnabled_ && !blackMoves();
}

void ChessGui::updateInteractivePieces()
{
    for (auto piece : pieceVector_)
    {
        piece->setProperty(
                    "interactive",
                    humanCanMove() && !piece->property("is_black").toBool());
    }
}

void ChessGui::openPromotionPicker(int from, int to)
{
    closePromotionPicker();

    auto picker = qobject_cast<QQuickItem*>(
                promotionComponent_->createWithInitialProperties(
                    {{"square_id", to}, {"is_black", blackMoves()}}));

    if (!picker)
    {
        qDebug() << "Error creating instance of PromotionPicker";
        return;
    }

    picker->setParentItem(qobject_cast<QQuickItem*>(promotionComponent_->parent()));
    promotionPicker_ = picker;
    promotionFrom_ = from;
    promotionTo_ = to;
}

void ChessGui::closePromotionPicker()
{
    if (promotionPicker_)
    {
        // deletion is delayed because the picker may be handling a click right now
        promotionPicker_->setVisible(false);
        promotionPicker_->deleteLater();
        promotionPicker_ = nullptr;
    }
}

void ChessGui::movePiece(int from, int to)
{
    pieceAt(from)->setProperty("square_id", to);
}

void ChessGui::updatePosition(const ChessGame& new_position, bool animate_removal)
{
    closePromotionPicker(); // a pending promotion applies to the old position only

    auto old_masks = masks();
    auto new_masks = new_position.masks();
    uint64_t diff_mask = 0;

    // each bit set in diff_mask means that a corresponding square on the board
    // has been changed, i.e. a piece has been moved from or onto that square
    for (auto i = 0u; i < old_masks.size(); ++i)
    {
        diff_mask |= old_masks[i] ^ new_masks[i];
    }

    // the following code will try to calculate, which pieces have been moved on
    // the board, which have been removed and which need to be added

    // this is done by iterating through every changed square and looking at the
    // state of the square before and after the change

    // move_t stores data about each square change, first element stores the
    // piece type and it's color, second element is false if an element has been
    // moved from a square, true if moved onto a square
    using move_t = std::pair<int, bool>;

    // value for each key will be the square id of the move
    std::multimap<move_t, int> square_changes;

    // bit iteration
    int square_id;
    uint64_t diff_bit;
    while (diff_mask)
    {
        square_id = __builtin_ctzll(diff_mask);
        diff_bit = uint64_t(1) << square_id;

        // mask of currently occupied squares (6th and 7th masks are black and
        // white pieces, or'ed together they result in a mask of all pieces)
        auto curr_occupied = new_masks[6] | new_masks[7];

        // mask of previously occupied squares
        auto prev_occupied = old_masks[6] | old_masks[7];

        // if there is a piece right now at the square, add move TO the square
        if (diff_bit & curr_occupied)
        {
            bool color = diff_bit & new_masks[6]; // true if black, false if white
            int type = static_cast<int>(new_position.getPieceAt(square_id).value());

            // this results in a different number from 0 to 12, for each
            // combination of color and type
            int color_and_type = type + color * 6;
            square_changes.insert(std::make_pair(move_t{color_and_type, true}, square_id));
        }

        // if there was a piece before the move at the square, add move FROM the square
        if (diff_bit & prev_occupied)
        {
            bool color = diff_bit & old_masks[6];
            int type = static_cast<int>(getPieceAt(square_id).value());
            int color_and_type = type + color * 6;
            square_changes.insert(std::make_pair(move_t{color_and_type, false}, square_id));
        }

        diff_mask ^= diff_bit;
    }

    std::vector<std::pair<int, int>> moves_stack;

    while (!square_changes.empty())
    {
        // pick any move (it doesn't have to be the first one in the container)
        auto move = square_changes.begin();

        // find a corresponding 'opposite' move (if move is a move FROM a square
        // find the same move TO a square, and the other way around)
        move_t opposite_move_key = { move->first.first, !move->first.second };
        auto find_result = square_changes.find(opposite_move_key);
        if (find_result != square_changes.cend()) // if found
        {
            int from_square, to_square;

            // check which move is which
            if (move->first.second)
            {
                to_square = move->second, from_square = find_result->second;
            }
            else
            {
                to_square = find_result->second, from_square = move->second;
            }

            // before we can make the move we need to make sure that it occurs
            // after all the piece removals, this prevents a situation where
            // two pieces end up on the same square, and then wrong one is
            // removed
            moves_stack.push_back({from_square, to_square});

            square_changes.erase(move);
            square_changes.erase(find_result);
        }
        else
        {
            // no corresponding move has been found, that means a new piece
            // has been introduced to the board, or a piece has been removed
            // from it

            // determine which of the two scenarios occured
            if (move->first.second) // piece added
            {
                // now we need to decode back the piece type and color from
                // the move_t

                bool is_black = move->first.first / 6;
                auto type = static_cast<ChessGame::Piece>(move->first.first % 6);
                addPiece(pieceTypeToString(type), move->second, is_black);

                square_changes.erase(move);
            }
            else // piece removed
            {
                removePiece(move->second, animate_removal);

                square_changes.erase(move);
            }
        }
    }

    for (auto move : moves_stack)
    {
        movePiece(move.first, move.second);
    }

    ChessGame::operator=(new_position);
    updateInteractivePieces();
}
