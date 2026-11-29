#pragma once
#include "config.hpp"
#include <cstdint>
#include <vector>
#include <string>
#include <tuple>
#include <array>
#include <optional>

// Implements chess game logic and stores information about the current state
// of the chessboard.
//
// Board squares are indexed from 0 to 63 like this:
// 63 62 61 60 59 58 57 56
// 55 54 53 52 51 50 49 48
// 47 46 45 44 43 42 41 40
// 39 38 37 36 35 34 33 32
// 31 30 29 28 27 26 25 24
// 23 22 21 20 19 18 17 16
// 15 14 13 12 11 10  9  8
//  7  6  5  4  3  2  1  0
// where bottom (lower numbers) is always the side where white starts and top is
// the side where black starts.
class ChessGame
{
public:
    
    struct Hash
    {
        uint64_t hi, lo;
        
        bool operator==(Hash) const noexcept;
        bool operator!=(Hash) const noexcept;
    };
    
    enum class Piece : uint8_t
    {
        knight = 0,
        bishop  = 1,
        rook   = 2,
        queen  = 3,
        pawn    = 4,
        king    = 5,
    };
    
    struct Move
    {
        uint8_t src_square; // square before the move
        uint8_t trg_square; // square after the move
        bool castling; // is this move castling?
        bool en_passant; // is this move capture 'in passing'?
        bool promotion; // is this move a promotion?
        bool capture; // is this move capturing another piece?
        Piece promotion_piece; // (only if promotion is true) what piece should the pawn be promoted to?
        Piece moved_piece; // which piece type is being moved
        Piece captured_piece; // (only if capture is true) which piece type is being captured
        
        bool operator==(Move) const noexcept;
        bool operator!=(Move) const noexcept;
    };

    enum class Status
    {
        InProgress,
        Draw,
        WhiteWon,
        BlackWon
    };
        
private:
    // piece masks
    uint64_t pawns_;
    uint64_t knights_;
    uint64_t bishops_;
    uint64_t rooks_;
    uint64_t queens_;
    uint64_t kings_;

    // players masks
    uint64_t black_;
    uint64_t white_;

    bool isBlacksMove_;

    // all possible moves in the current gamestate
    std::vector<Move> moves_;

    // castling right flags: S/L - short/long, B/W - black/white
    bool castlingSB_;
    bool castlingSW_;
    bool castlingLB_;
    bool castlingLW_;

    // for verifying if en passant is possible
    Move prevMove_;
    bool enPassant_;

    // non-capture halfmove counter
    unsigned char nNonCaptures_;
    // total fullmove counter (incremented after black's move)
    unsigned long nFullMoves_;

    // has the game ended? 0 - game is still on, 1 - white won, 2 - black won, 3 - draw
    Status end_;

    // was the last move a check?
    bool isCheck_;

    // Zobrist key of the pieces on the board, updated incrementally after each
    // move (see calculatePlacementKey())
    uint64_t placementKey_;

    // keys of all positions since the last capture or pawn move, including the
    // current one (see repetitionKey())
    std::vector<uint64_t> positionHistory_;
    
#ifdef MOVE_HISTORY
    std::vector<uint8_t> moveHistory_;
#endif
    
    // Returns what piece type currently occupies given square
    // warning: assumes that the given square is occupied, returns Piece::king
    // if it is not
    inline ChessGame::Piece __attribute__((always_inline)) getPieceOnSquare(uint64_t square_mask) const
    {
        // lookup table avoids using conditional statements, which is measurably
        // faster
        constexpr unsigned char LOOKUP_TABLE[] = {
            // all constants are at indices which are powers of two
            5, 4, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 3
        };

        unsigned char id =
        bool(square_mask & pawns_) |
        (bool(square_mask & knights_) << 1) |
        (bool(square_mask & bishops_) << 2) |
        (bool(square_mask & rooks_) << 3) |
        (bool(square_mask & queens_) << 4);

        return static_cast<ChessGame::Piece>(LOOKUP_TABLE[id]);

        // code above is equivalent to this:
        /*
        if (square_mask & pawns_)
        {
            return Piece::pawn;
        }
        else if (square_mask & knights_)
        {
            return Piece::knight;
        }
        else if (square_mask & rooks_)
        {
            return Piece::rook;
        }
        else if (square_mask & queens_)
        {
            return Piece::queen;
        }
        else
        {
            return Piece::king;
        }
        */
    }

    // Calculates all possible moves for the current position.
    // Returns true if king is in check.
    bool update();
    
    // Check if current position is dead - i.e. neither player can checkmate
    // another.
    bool isDead() const;

    // Calculates the value of placementKey_ from scratch.
    uint64_t calculatePlacementKey() const;

    // Calculates the difference (XOR) which the given move makes to
    // placementKey_. Must be called before the move is made.
    uint64_t placementKeyChange(const Move& move) const;

    // Returns Zobrist key of the current position as defined by the threefold
    // repetition rule. Unlike hash(), does not depend on the non-capture counter
    // or the game status, so it is equal for repeated positions.
    uint64_t repetitionKey() const;

    // Check if the current position has occurred for at least the third time.
    bool isThreefoldRepetition() const;

    // Convert from row and column coordinates to square index
    static unsigned int toSquareIndex(unsigned row, unsigned col);

    // Convert from algebraic coordinates (e.g. "e7") to square index (57)
    static unsigned int toSquareIndex(const std::string& algebraic_coordinates);

    // Convert from square index (e.g. 57) to algebraic coordinates ("e7")
    static std::string toAlgebraicNotation(unsigned int square_index);

    // Check if move was a pawn double-step (pawn advance).
    static bool isPawnDoubleStep(const Move& move);

    // square of the pawn which can be captured en passant, -1 if there is none
    uint8_t enPassantSquare() const;  

public:
    
    // Initializes game and sets all pieces at their starting positions.
    ChessGame();

    // Compare one position to another.
    bool operator==(const ChessGame&) const;
    bool operator!=(const ChessGame&) const;
    
    // Loads position described with Forsyth-Edwards Notation.
    // Returns false if the given string is not a valid FEN position.
    bool loadFEN(const std::string&);

    // Get a string describing the current position in Forsyth-Edwards Notation.
    std::string getFEN() const;

    // Checks what piece type is currently present on a given square.
    // Returns std::nullopt if the square is empty.
    // square_index - Number in range <0, 63>
    std::optional<Piece> getPieceAt(unsigned square) const;

    // Checks what player's piece is currently present on a given square.
    // Returns false if white's piece is on a given square, true if black's and
    // std::nullopt if the square is empty.
    // square_index - Number in range <0, 63>
    std::optional<bool> getColorAt(unsigned square) const;

    // Checks what piece type is currently present on a given square.
    // Returns std::nullopt if the square is empty.
    // alg_coordinates - Algebraic coordinates of a board square to check. For
    //                   example "e5", or "h8"
    // May throw std::invalid_argument if alg_coordinates is not exactly two
    // characters long, or std::out_of_range, if coordinates are not strictly
    // in the range <a, h>/<1, 8>.
    std::optional<Piece> getPieceAt(const std::string& alg_coordinates) const;

    // Returns the number of pieces of given type and color which are currently
    // on the board.
    // black - when true returns the number of black pieces of given type, when
    // false returns the number of white pieces
    unsigned int countPieces(Piece type, bool black) const;

    // Returns a list of pieces which are currently on the board.
    // Every element in the list is a tuple consisting of:
    // square index
    // color (true - black, false - white)
    // piece type
    const std::vector<std::tuple<unsigned, bool, ChessGame::Piece>> piecesList() const;

    // Returns the list of all possible moves, in the current board position.
    const std::vector<Move>& possibleMoves() const;

    // Returns the list of all possible moves written in UCI algebraic notation.
    // The order of moves is the same as returned by the possibleMoves() function.
    const std::vector<std::string> possibleMovesUCI() const;

    // Returns eight 64-bit integers - bitmasks which uniquely describe the
    // current position. Every bit in every integer corresponds to one square on
    // the board - if that square is occupied the bit is set.
    // There's six integers which correspond to every piece type and two which
    // correspond to each player. Masks are returned in following order:
    // pawns, knights, bishops, rooks, queens, kings, black, white
    std::array<uint64_t, 8> masks() const;

    // Makes the n-th move from the list of all possible moves (as returned by
    // ChessGame::possibleMoves() function). Moves are indexed from zero. If the
    // given index is greater or equal to the number of all possible moves throws
    // std::out_of_range.
    // If the game has already ended throws std::logic_error.
    // Returns status of the game after the move.
    Status makeMove(unsigned n);

    // Makes a move from a given square onto another.
    // If there's no piece on a given square or the move is invalid, returns
    // false and the position is unchanged.
    // source_square, target_square - must be integers in range <0, 63>.
    bool makeMove(unsigned source_square, unsigned target_square);

    // Make a move according based on algebraic notation.
    // The string `uci_long_algebraic_notation` must contain a valid move
    // in the Universal Chess Interface's variant of long algebraic notation.
    // It must include the starting coordinates followed by target coordinates
    // of the move's squares and optionally the piece to promote to if the move 
    // is a promotion.
    // Example valid moves:
    // "e2e4"
    // "e7e5"
    // "e1g1" (white short castling)
    // "e7e8q" (promotion to queen)
    //
    // Returns true if the move exists and position was modified. Returns false
    // if the move is invalid/does not exit and the position is unchanged.
    bool makeMove(const std::string& uci_long_algebraic_notation);
    
    // Returns last made move.
    // If still on starting position move.src_square will be set to -1.
    Move lastMove() const;

    // Returns current game status. See ChessGame::Status enumeration type.
    Status status() const;

    // Returns true if the game has ended.
    bool ended() const;
    
    // True if its black's turn.
    bool blackMoves() const;
    
    // Returns true if king is in check.
    bool isCheck() const;

    // Returns true if castling can still be made during the game. This
    // indicates whether a player has castled before, but not whether castling
    // is possible in the current position.
    bool canBlackCastleQueenside() const;
    bool canBlackCastleKingside() const;
    bool canWhiteCastleQueenside() const;
    bool canWhiteCastleKingside() const;    
    
    // Writes current board position to stdout in a simple text format.
    void writeToStdout() const;
    
    // Calculates 128-bit hash of the current board position.
    Hash hash() const;

    // Returns the number of full moves made since the start of the game.
    unsigned long fullMoveCounter() const;

    // Returns the number of half-moves since last capture or pawn move.
    unsigned long nonCaptureCounter() const;

    // Returns a string describing the move as written in the Universal Chess
    // Interface's variant of long algebraic notation.
    static std::string asUCI(const Move& move);
};

// std::hash specialization
namespace std
{
    template <> struct hash<ChessGame::Hash>
    {
        std::size_t operator()(ChessGame::Hash h) const noexcept
        {
            return h.lo;
        }
    };
};
