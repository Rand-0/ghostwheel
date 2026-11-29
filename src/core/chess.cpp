#include "config.hpp"
#include "chess.hpp"
#include "as_bytes.hpp"
#include "MurmurHash3.h"
#include <iostream>
#include <array>
#include <utility>
#include <functional>
#include <tuple>
#include <cmath>
#include <sstream>
#include <string>
#include <optional>
#include <cctype>
#include <algorithm>

/// FOR DEBUGGING
void assert(bool cond, const char* msg)
{
    if (!cond)
    {
#ifdef THROW_ON_FAILED_ASSERTS
        throw std::logic_error(msg);
#else
        std::clog << msg << std::endl;
#endif
    }
}

void printMask(uint64_t mask)
{
    for (int y = 7; y >= 0; --y)
    {
        for (int x = 7; x >= 0; --x)
        {
            int i = y * 8 + x;
            if (mask & (uint64_t(1) << i))
            {
                std::clog << "1";
            }
            else
            {
                std::clog << "0";
            }
        }
        std::cout << std::endl;
    }
}
///

inline auto __attribute__((always_inline)) popcount(uint64_t x)
{
    return __builtin_popcountll(x);
}

inline auto __attribute__((always_inline)) clz(uint64_t x)
{
    return __builtin_clzll(x);
}

inline auto __attribute__((always_inline)) ctz(uint64_t x)
{
    return __builtin_ctzll(x);
}

// checks if the given variable has only one bit set
inline bool __attribute__((always_inline)) oneBitSet(uint64_t x)
{
    return x && !(x & (x - 1));
}

/* board squares and their corresponding bits in masks
63 62 61 60 59 58 57 56 
55 54 53 52 51 50 49 48 
47 46 45 44 43 42 41 40 
39 38 37 36 35 34 33 32 
31 30 29 28 27 26 25 24 
23 22 21 20 19 18 17 16 
15 14 13 12 11 10  9  8 
 7  6  5  4  3  2  1  0 
*/

struct vector_t
{
    int x, y;
    
    constexpr vector_t operator+(vector_t rhs)
    {
        return vector_t{x + rhs.x, y + rhs.y};
    }
    
    constexpr vector_t operator-(vector_t rhs)
    {
        return vector_t{x - rhs.x, y - rhs.y};
    }
};

// checks if board coordinates are within bounds
constexpr bool withinBounds(vector_t v)
{
    return v.x >= 0 && v.x < 8 && v.y >= 0 && v.y < 8;
}

// move directions - N is top of the board (where black starts), E right, W left,
// S down
enum Direction : unsigned char
{
    N = 0, NE, E, SE, S, SW, W, NW, NULL_DIR
};

// returns opposite direction
constexpr Direction operator~(Direction k)
{
    constexpr Direction opposite_direction[] =
            { S, SW, W, NW, N, NE, E, SE, NULL_DIR };
    return opposite_direction[k];
}

// returns the mask of all the squares which lie on a ray starting from a square
// and going in a specified direction
constexpr uint64_t ray(unsigned char square, Direction d)
{
    int x = square % 8;
    int y = square / 8;
    
    constexpr vector_t mov_vec[8] = {
        {0,  1}, {-1,  1}, {-1,  0}, {-1, -1},
        {0, -1}, { 1, -1}, { 1,  0}, { 1,  1} 
    };
    
    uint64_t ray_mask = 0;
    vector_t curr_pos = vector_t{x, y} + mov_vec[d];
    
    while (curr_pos.x >= 0 && curr_pos.x < 8 &&
            curr_pos.y >= 0 && curr_pos.y < 8)
    {
        uint64_t square_bit = 1;
        square_bit <<= curr_pos.x + curr_pos.y * 8;
        ray_mask |= square_bit;
        curr_pos = curr_pos + mov_vec[d];
    }
    
    return ray_mask;
}

constexpr std::array<uint64_t, 64> calculateRays(Direction d)
{
    std::array<uint64_t, 64> rays{};
    for (int i = 0; i < 64; ++i)
    {
        rays[i] = ray(i, d);
    }
    return rays;
}

// lookup table for all possible rays - one ray for every direction and every
// square, giving a total of 512 different ray masks
constexpr std::array<uint64_t, 64> RAYS[8] = {
    calculateRays(N), calculateRays(NE), calculateRays(E), calculateRays(SE),
    calculateRays(S), calculateRays(SW), calculateRays(W), calculateRays(NW),
};

// returns an array of 64 masks - n-th mask corresponds to two squares attacked
// by a pawn standing on the n-th square on the board
// color - if true masks are calculated for black pawns, else for white pawns
constexpr std::array<uint64_t, 64> calculatePawnCaptureMasks(bool color)
{
    std::array<uint64_t, 64> movement_masks = {};
    
    for (int y = 7; y >= 0; --y)
    {
        for (int x = 7; x >= 0; --x)
        {
            int i = y * 8 + x;
            
            const vector_t OFFSETS[2] = { {-1, 1}, {1, 1} };
            
            for (int j = 0; j < 2; ++j)
            {
                auto offset = OFFSETS[j];
                offset.y *= color ? -1 : 1;
                auto v = vector_t{x, y} + offset;
                
                if (withinBounds(v))
                {
                    movement_masks[i] |= uint64_t(1) << (v.y * 8 + v.x);
                }
            }
        }
    }
    
    return movement_masks;
}

// returns an array of 64 masks - n-th integer masks those
// squares on which a knight standing on the n-th square can move into
constexpr std::array<uint64_t, 64> calculateKnightMovementMasks()
{
    std::array<uint64_t, 64> movement_masks = {};
    
    for (int y = 7; y >= 0; --y)
    {
        for (int x = 7; x >= 0; --x)
        {
            int i = y * 8 + x;
            
            const vector_t OFFSETS[8] = {
                {-1,  2}, {-2,  1}, {-2, -1}, {-1, -2},
                { 1, -2}, { 2, -1}, { 2,  1}, { 1,  2}
            };
            
            for (int j = 0; j < 8; ++ j)
            {
                auto v = vector_t{x, y} + OFFSETS[j];
                if (withinBounds(v))
                {
                    movement_masks[i] |= uint64_t(1) << (v.y * 8 + v.x);
                }
            }
        }
    }
    
    return movement_masks;
}

// same as above but for king
constexpr std::array<uint64_t, 64> calculateKingMovementMasks()
{
    std::array<uint64_t, 64> movement_masks = {};
    
    for (int y = 7; y >= 0; --y)
    {
        for (int x = 7; x >= 0; --x)
        {
            int i = y * 8 + x;
            
            const vector_t OFFSETS[8] = {
                { 0,  1}, {-1,  1}, {-1,  0}, {-1, -1},
                { 0, -1}, { 1, -1}, { 1,  0}, { 1,  1}
            };
            
            for (int j = 0; j < 8; ++ j)
            {
                auto v = vector_t{x, y} + OFFSETS[j];
                if (withinBounds(v))
                {
                    movement_masks[i] |= uint64_t(1) << (v.y * 8 + v.x);
                }
            }
        }
    }
    
    return movement_masks;
}

// returns a 64x64 array of different Direction objects, element at index [i][j]
// corresponds to a direction of a ray which starts from square i and points
// towards square j
// if such a ray would not be a perfect vertical, horizontal or diagonal line
// that element is set to NULL_DIR instead
constexpr std::array<std::array<Direction, 64>, 64> calcMoveDirectionLookupTable()
{
    std::array<std::array<Direction, 64>, 64> directions = {};
    
    for (int i = 0; i < 64; ++i)
    {
        for (int j = 0; j < 64; ++j)
        {
            directions[i][j] = NULL_DIR;
        }
    }
    
    for (int i = 0; i < 64; ++i)
    {
        for (int j = 0; j < 64; ++j)
        {
            uint64_t square_mask = uint64_t(1) << j;
            
            for (int k = 0; k < 8; ++k)
            {
                if (RAYS[k][i] & square_mask)
                {
                    directions[i][j] = static_cast<Direction>(k);
                    break;
                }
            }
        }
    }
    
    return directions;
}

// piece movements lookup tables

constexpr std::array<uint64_t, 64> PAWN_CAPTURE_MASKS[2] = {
    calculatePawnCaptureMasks(false), calculatePawnCaptureMasks(true)
};

constexpr std::array<uint64_t, 64> KNIGHT_MOVEMENT_MASKS = calculateKnightMovementMasks();

constexpr std::array<uint64_t, 64> KING_MOVEMENT_MASKS = calculateKingMovementMasks();

constexpr std::array<std::array<Direction, 64>, 64> MOVE_DIRECTION_LOOKUP_TABLE =
        calcMoveDirectionLookupTable();

// half-moves without a capture or pawn move before a draw (50 moves each)
constexpr unsigned FIFTY_MOVE_RULE_HALFMOVES = 100;

// occurrences of the same position before a draw
constexpr unsigned REPETITION_RULE_OCCURRENCES = 3;

// random numbers used to calculate Zobrist keys of positions
struct ZobristTable
{
    uint64_t pieces[2][6][64]; // [is black][piece type][square]
    uint64_t castling[16]; // every combination of castling rights
    uint64_t en_passant[8]; // column of the pawn which can be captured
    uint64_t black_moves;
};

// the numbers are generated with the SplitMix64 algorithm
constexpr ZobristTable calculateZobristTable()
{
    ZobristTable table{};
    uint64_t state = 3042458145;

    auto next = [&state]() constexpr
    {
        state += 0x9E3779B97F4A7C15;
        uint64_t x = state;
        x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9;
        x = (x ^ (x >> 27)) * 0x94D049BB133111EB;
        return x ^ (x >> 31);
    };

    for (auto& player : table.pieces)
    {
        for (auto& piece : player)
        {
            for (auto& square : piece)
            {
                square = next();
            }
        }
    }

    for (auto& rights : table.castling)
    {
        rights = next();
    }

    for (auto& column : table.en_passant)
    {
        column = next();
    }

    table.black_moves = next();
    return table;
}

constexpr ZobristTable ZOBRIST = calculateZobristTable();

inline uint64_t __attribute__((always_inline)) pieceKey(
bool is_black, ChessGame::Piece piece, unsigned square)
{
    return ZOBRIST.pieces[is_black][static_cast<unsigned>(piece)][square];
}

// determine if, to find the first piece, which blocks the movement of bishop,
// rook or queen (sliding pieces), the mask must be scanned from the least or
// most significant bit?
inline bool __attribute__((always_inline)) isScanForward(Direction direction)
{
    // for E, SE, S and SW direction one needs to use clz() function and ctz()
    // for the rest
    constexpr bool CTZ[] = { 0, 0, 1, 1, 1, 1, 0, 0};
    return CTZ[direction];
}

// calculates a single movement ray for bishop, rook or queen
inline uint64_t __attribute__((always_inline)) slidingMoveMask(
Direction direction, int piece_square, uint64_t blocking_pieces_mask)
{
    uint64_t move_mask = RAYS[direction][piece_square];
    
    // clz(0) and ctz(0) is undefined, need to check if the following is non-zero:
    if (RAYS[direction][piece_square] & blocking_pieces_mask)
    {
        if (isScanForward(direction))
        {
            move_mask &= ~uint64_t(0) << (64 - clz(RAYS[direction][piece_square] & blocking_pieces_mask) - 1);
        }
        else
        {
            move_mask &= ~uint64_t(0) >> (64 - ctz(RAYS[direction][piece_square] & blocking_pieces_mask) - 1);
        }
    }

    return move_mask;
}

// calculates a single movement ray for opponent's bishop, rook or queen
// updates pinned pieces and valid non-check moves mask
inline uint64_t __attribute__((always_inline)) calculateSlidingMove(
Direction direction, int piece_square, int king_square, uint64_t piece_mask, uint64_t king_mask,
uint64_t occupied_mask, uint64_t curr_player_mask, uint64_t& pinned_mask, uint64_t& no_check_mask)
{
    uint64_t piece_ray_mask = RAYS[direction][piece_square];
    uint64_t king_ray_mask  = RAYS[~direction][king_square];

    // if there's a piece between the piece ray and the king ray, it's pinned
    if (oneBitSet(piece_ray_mask & king_ray_mask & occupied_mask))
    {
        pinned_mask |= piece_ray_mask & king_ray_mask & curr_player_mask;
    }
    
    // don't include player's king as a blocking piece, otherwise the king could
    // 'hide' behind itself
    uint64_t move_mask = slidingMoveMask(
            direction, piece_square, occupied_mask & ~(king_mask & curr_player_mask));
    
    // if it's check...
    if (move_mask & king_mask)
    {
        // ...only valid moves are to block the attack or capture the attacking
        // piece
        no_check_mask &= (piece_ray_mask & king_ray_mask) | piece_mask;
    }
    
    return move_mask;
}

// checks if a pawn can be promoted
inline bool __attribute__((always_inline)) promotionAvailable(
uint64_t piece_mask, uint64_t square_mask, uint64_t pawns_mask)
{
    constexpr uint64_t LAST_ROW_MASK =  0xFF000000000000FF;
    return (piece_mask & pawns_mask) && (square_mask & LAST_ROW_MASK);
}

// returns index of the first square in square_mask, which lies on a ray pointing
// towards given direction
inline short __attribute__((always_inline)) getIntersectingSquare(
unsigned short square_index, Direction direction, uint64_t square_mask)
{
    uint64_t ray = RAYS[direction][square_index] & square_mask;
    
    if (!ray)
    {
        return -1;
    }
    
    return isScanForward(direction) ?
            64 - clz(ray) - 1 : ctz(ray);
}

// check en passant legality in current board position
inline bool __attribute__((always_inline)) isEnPassantValid(
bool pawn_to_the_right, unsigned short king_square, unsigned short pawn_square,
uint64_t blocking_pawns_mask, uint64_t queens_mask, uint64_t rooks_mask, uint64_t bishops_mask,
uint64_t opponents_mask, bool is_blacks_move)
{
    // because, during en passant the captured piece is on a different square
    // than the moved piece, extra caution is required when checking if the move
    // is legal (most importantly if the king is not exposed to attack after the
    // move)

    Direction direction = MOVE_DIRECTION_LOOKUP_TABLE[king_square][pawn_square];
    
    if (direction == NULL_DIR)
    {
        return true;
    }
        
    // to check if the king is not in danger after the move, one needs to check
    // three straight lines, on which a potential attack is possible
    
    // two straight rays are always the same:
    constexpr bool PERPENDICUAL_DIRECTION_LOOKUP[8] = { 1, 0, 1, 0, 1, 0, 1, 0 };
    
    // for diagonals there's two possibilities, depending on which square the
    // pawn is being moved (left or right)
    constexpr bool DIAGONAL_DIRECTION_LOOKUP_R[8] = { 0, 1, 0, 0, 0, 1, 0, 0 };
    constexpr bool DIAGONAL_DIRECTION_LOOKUP_L[8] = { 0, 0, 0, 1, 0, 0, 0, 1 };
    
    // get the first piece, intersecting the ray, cast from king and towards pawn square
    auto first_piece_square = getIntersectingSquare(king_square, direction, blocking_pawns_mask);
    uint64_t first_piece_mask = first_piece_square >= 0 ? uint64_t(1) << first_piece_square : 0;

    // check if the piece is a queen or a rook, if it is, the king is going to
    // be exposed after the move, therefore en passant is invalid
    if (PERPENDICUAL_DIRECTION_LOOKUP[direction] && first_piece_mask & (queens_mask | rooks_mask) & opponents_mask)
    {
        return false;
    }
    
    // choosing the right diagonal depending on whether black or white moves and
    // which side of the player's pawn is the captured piece
    auto DIAGONAL_DIRECTION_LOOKUP =
            pawn_to_the_right ^ is_blacks_move ? DIAGONAL_DIRECTION_LOOKUP_R : DIAGONAL_DIRECTION_LOOKUP_L;
    
    if (DIAGONAL_DIRECTION_LOOKUP[direction] && first_piece_mask & (queens_mask | bishops_mask) & opponents_mask)
    {
        return false;
    }
    
    return true;
}

bool ChessGame::update()
{
    uint64_t player_mask = isBlacksMove_ ? black_ : white_;
    uint64_t opponent_mask = isBlacksMove_ ? white_ : black_;
    uint64_t occupied_mask = white_ | black_;
    uint64_t king_mask = kings_ & player_mask;
    int king_square = ctz(king_mask);
    
    // ------------------------------------------------------------------------
    //           calculate squares under attack by the opponent
    // ------------------------------------------------------------------------
    
    uint64_t under_attack_mask = 0; // squares under attack mask
    uint64_t pinned_mask = 0; // squares pinned by the opponent
    uint64_t no_check_mask = ~0; // mask of squares on which you can move your
    // piece onto, without exposing your king
    
    // iterate over every bit of 'opponent_mask'
    // 'iterator' has its least signifant bit unset on every iteration
    // 'piece_square' in every iteration is set to the square of next opponent's piece
    // 'piece_mask' is a mask of the piece square
    uint64_t iterator = opponent_mask;
    int piece_square;
    uint64_t piece_mask;
    while (iterator)
    {
        piece_square = ctz(iterator);
        piece_mask = uint64_t(1) << piece_square;
        
        uint64_t move_mask = 0; // mask of all squares on which the currently
        // iterated piece can move onto

        // branch for pieces which captures can't be blocked
        if (piece_mask & (pawns_ | knights_ | kings_))
        {
            if (piece_mask & pawns_)
            {
                move_mask = PAWN_CAPTURE_MASKS[!isBlacksMove_][piece_square];
            }
            else if (piece_mask & knights_)
            {
                move_mask = KNIGHT_MOVEMENT_MASKS[piece_square];
            }
            else
            {
                move_mask = KING_MOVEMENT_MASKS[piece_square];
            }

            // if one of these pieces is checking the king, only valid move is
            // to capture it
            if (move_mask & king_mask)
            {
                no_check_mask &= piece_mask;
            }
        }
        // branches for pieces which captures can be blocked
        else if (piece_mask & rooks_)
        {
            const Direction MOVE_DIRECTIONS[] = { N, E, S, W };
            for (int i = 0; i < 4; ++i)
            {
                move_mask |= calculateSlidingMove(
                        MOVE_DIRECTIONS[i], piece_square, king_square,
                        piece_mask, king_mask, occupied_mask, player_mask, pinned_mask,
                        no_check_mask);
            }
        }
        else if (piece_mask & bishops_)
        {
            const Direction MOVE_DIRECTIONS[] = { NE, SE, SW, NW };
            for (int i = 0; i < 4; ++i)
            {
                move_mask |= calculateSlidingMove(
                        MOVE_DIRECTIONS[i], piece_square, king_square,
                        piece_mask, king_mask, occupied_mask, player_mask, pinned_mask,
                        no_check_mask);
            }
        }
        else // piece must be a queen
        {
            const Direction MOVE_DIRECTIONS[] = { N, NE, E, SE, S, SW, W, NW };
            for (int i = 0; i < 8; ++i)
            {
                move_mask |= calculateSlidingMove(
                        MOVE_DIRECTIONS[i], piece_square, king_square,
                        piece_mask, king_mask, occupied_mask, player_mask, pinned_mask,
                        no_check_mask);
            }
        }

        under_attack_mask |= move_mask;
        
        iterator ^= piece_mask;
    }
    
#ifdef MOVE_CHECK_LOG
    std::clog << "Attacked squares mask:" << std::endl;
    printMask(under_attack_mask);
    
    std::clog << "Pinned pieces mask:" << std::endl;
    printMask(pinned_mask);
    
    std::clog << "Valid no-check moves mask:" << std::endl;
    printMask(no_check_mask);
#endif
    
    // ------------------------------------------------------------------------
    //           calculate all current player's moves
    // ------------------------------------------------------------------------
    
    enPassant_ = false;
    moves_.clear();
    
    // iterate through all player's pieces, except king - king has separate
    // move calculation logic
    iterator = player_mask & (~king_mask);
    while (iterator)
    {
        piece_square = ctz(iterator);
        piece_mask = uint64_t(1) << piece_square;
        Piece piece_type{};
        
        uint64_t move_mask = 0;

        // seperate branches for each piece type
        if (piece_mask & pawns_)
        {   
            uint64_t forward_square_mask = isBlacksMove_ ? piece_mask >> 8 : piece_mask << 8;
            
            if (!(forward_square_mask & occupied_mask))
            {
                move_mask |= forward_square_mask;
                const uint64_t STARTING_ROW =
                    isBlacksMove_ ? 0x00FF000000000000 : 0x000000000000FF00;
                
                if (piece_mask & STARTING_ROW)
                {
                    uint64_t two_forward_square_mask = isBlacksMove_ ? piece_mask >> 16 : piece_mask << 16;
                    move_mask |= two_forward_square_mask & (~occupied_mask);
                }
            }
            
            move_mask |= PAWN_CAPTURE_MASKS[isBlacksMove_][piece_square] & opponent_mask;
            piece_type = Piece::pawn;
        }
        else if (piece_mask & knights_)
        {
            move_mask |= KNIGHT_MOVEMENT_MASKS[piece_square];
            piece_type = Piece::knight;
        }
        else if (piece_mask & rooks_)
        {
            const Direction MOVE_DIRECTIONS[]= { N, E, S, W };
            for (int i = 0; i < 4; ++i)
            {
                move_mask |= slidingMoveMask(
                        MOVE_DIRECTIONS[i], piece_square, occupied_mask);
            }
            
            piece_type = Piece::rook;
        }
        else if (piece_mask & bishops_)
        {
            const Direction MOVE_DIRECTIONS[] = { NE, SE, SW, NW };
            for (int i = 0; i < 4; ++i)
            {
                move_mask |= slidingMoveMask(
                        MOVE_DIRECTIONS[i], piece_square, occupied_mask);
            }
            
            piece_type = Piece::bishop;
        }
        else // must be a queen
        {
            const Direction MOVE_DIRECTIONS[] = { N, NE, E, SE, S, SW, W, NW };
            for (int i = 0; i < 8; ++i)
            {
                move_mask |= slidingMoveMask(
                        MOVE_DIRECTIONS[i], piece_square, occupied_mask);
            }
            
            piece_type = Piece::queen;
        }
        
        // if a piece is pinned, it can move only within a ray between it and
        // the king
        if (piece_mask & pinned_mask)
        {
            move_mask &=
                    RAYS[MOVE_DIRECTION_LOOKUP_TABLE[king_square][piece_square]][king_square];
            
#ifndef NDEBUG
            assert(MOVE_DIRECTION_LOOKUP_TABLE[king_square][piece_square] != NULL_DIR,
                    "A piece is pinned, but there's no ray between it and the king.");
#endif
        }
        
        // after the move the player's king cannot be in check and you can't
        // capture your own pieces
        move_mask &= no_check_mask & (~player_mask);
        
#ifdef MOVE_CHECK_LOG
        std::clog << "Piece:" << std::endl;
        printMask(piece_mask);
        
        std::clog << "Possible moves:" << std::endl;
        printMask(move_mask);
#endif
        
        // iterate over every possible move of the current piece
        uint64_t it2 = move_mask;
        int target_square;
        uint64_t target_square_mask;
        while (it2)
        {
            target_square = ctz(it2);
            target_square_mask = uint64_t(1) << target_square;

            Move move = {
                    uint8_t(piece_square),
                    uint8_t(target_square),
                    false, 
                    false, 
                    promotionAvailable(piece_mask, target_square_mask, pawns_),
                    bool(target_square_mask & opponent_mask),
                    Piece(),
                    piece_type,
                    move.captured_piece = getPieceOnSquare(target_square_mask)
            };
            
            if (move.promotion)
            {
                // iterate over every promotion and add it as a separate move
                for (int i = 0; i < 4; ++i)
                {
                    move.promotion_piece = static_cast<Piece>(i);
                    moves_.push_back(move);
                }
            }
            else
                moves_.push_back(move);

            it2 ^= target_square_mask;
        }
        
        iterator ^= piece_mask;
    }
    
    // king moves
    {
        uint64_t move_mask = KING_MOVEMENT_MASKS[king_square];
        
        // king can move onto any non-attacked square, on which there's no other
        // player piece
        move_mask &= (~under_attack_mask) & (~player_mask);
        
#ifdef MOVE_CHECK_LOG
        std::clog << "Piece:" << std::endl;
        printMask(king_mask);
        
        std::clog << "Possible moves:" << std::endl;
        printMask(move_mask);
#endif
        
        uint64_t it = move_mask;
        int target_square;
        uint64_t target_square_mask;
        while (it)
        {
            target_square = ctz(it);
            target_square_mask = uint64_t(1) << target_square;

            Move move = {
                uint8_t(king_square),
                uint8_t(target_square),
                false, 
                false,
                false,
                bool(target_square_mask & opponent_mask),
                Piece(),
                Piece::king,
                getPieceOnSquare(target_square_mask)
            };
            
            moves_.push_back(move);
            
            it ^= target_square_mask;
        }
    }
    
    {
        Move castling = {
            0,
            0,
            true,
            false,
            false,
            false,
            Piece(),
            Piece::king,
            Piece()
        };

        constexpr bool BLACKS_CASTLING[] = { true, true, false, false };
        constexpr uint64_t MUST_UNOCCUPIED[] = { 0x0600000000000000, 0x7000000000000000, 0x6, 0x70 };
        constexpr uint64_t MUST_NOT_ATTACKED[] = { 0x0E00000000000000, 0x3800000000000000, 0xE, 0x38 };
        constexpr int SOURCE_SQUARE[] = { 59, 59, 3, 3 };
        constexpr int TARGET_SQUARE[] = { 57, 61, 1, 5 };
        const bool CASTLING_FLAG[] = { castlingSB_, castlingLB_, castlingSW_, castlingLW_ };

        for (int i = 0; i < 4; ++i)
        {
            if (isBlacksMove_ == BLACKS_CASTLING[i] && CASTLING_FLAG[i] && !(occupied_mask & MUST_UNOCCUPIED[i]) && !(under_attack_mask & MUST_NOT_ATTACKED[i]))
            {
                castling.src_square = SOURCE_SQUARE[i];
                castling.trg_square = TARGET_SQUARE[i];
                moves_.push_back(castling);
            }
        }
    }
        
    // en passant capture
    if (isPawnDoubleStep(prevMove_)
        && (uint64_t(1) << prevMove_.trg_square) & no_check_mask)
    {
        int left_square  = prevMove_.trg_square + 1;
        int right_square = prevMove_.trg_square - 1;
        int target_square = prevMove_.trg_square + (isBlacksMove_ ? -8 : 8);
        uint64_t left_mask  = uint64_t(1) << left_square;
        uint64_t right_mask = uint64_t(1) << right_square;
        uint64_t captured_piece_mask = uint64_t(1) << prevMove_.trg_square;
        
        Move en_passant = {
            0,
            uint8_t(target_square),
            false,
            true,
            false,
            true,
            Piece(),
            Piece::pawn,
            Piece::pawn
        };
        
        // player's piece to the left of opponent's piece
        if (left_square / 8 == prevMove_.trg_square / 8 && (left_mask & pawns_ & player_mask))
        {
#ifndef NDEBUG
            ChessGame simulation = *this;
            uint64_t& sim_players = isBlacksMove_ ? simulation.black_ : simulation.white_;
            uint64_t& sim_opponents = isBlacksMove_ ? simulation.white_ : simulation.black_;
            uint64_t target_mask = uint64_t(1) << target_square;
            sim_players ^= left_mask | target_mask;
            sim_opponents ^= captured_piece_mask;
            simulation.pawns_ ^= left_mask | captured_piece_mask | target_mask;
            simulation.prevMove_ = Move();
            
            assert(isEnPassantValid(
                    false, king_square, left_square,
                    occupied_mask & ~(left_mask | captured_piece_mask),
                    queens_, rooks_, bishops_, opponent_mask, isBlacksMove_)
                    == !simulation.update(),
                        "En passant legality check assert failed");
#endif
            if (isEnPassantValid(
                    false, king_square, left_square,
                    occupied_mask & ~(left_mask | captured_piece_mask),
                    queens_, rooks_, bishops_, opponent_mask, isBlacksMove_))
            {
                en_passant.src_square = left_square;
                moves_.push_back(en_passant);
                enPassant_ = true;
            }
        }
        
        // ... and to the right
        if (right_square / 8 == prevMove_.trg_square / 8 && (right_mask & pawns_ & player_mask))
        {
#ifndef NDEBUG
            ChessGame simulation = *this;
            uint64_t& sim_players = isBlacksMove_ ? simulation.black_ : simulation.white_;
            uint64_t& sim_opponents = isBlacksMove_ ? simulation.white_ : simulation.black_;
            uint64_t target_mask = uint64_t(1) << target_square;
            sim_players ^= right_mask | target_mask;
            sim_opponents ^= captured_piece_mask;
            simulation.pawns_ ^= right_mask | captured_piece_mask | target_mask;
            simulation.prevMove_ = Move();
            
            assert(isEnPassantValid(
                    true, king_square, right_square,
                    occupied_mask & ~(right_mask | captured_piece_mask),
                    queens_, rooks_, bishops_, opponent_mask, isBlacksMove_)
                    == !simulation.update(),
                    "En passant legality check assert failed");
#endif
                    
                    
            if (isEnPassantValid(
                    true, king_square, right_square,
                    occupied_mask & ~(right_mask | captured_piece_mask),
                    queens_, rooks_, bishops_, opponent_mask, isBlacksMove_))
            {
                en_passant.src_square = right_square;
                moves_.push_back(en_passant);
                enPassant_ = true;
            }
        }
    }
        
#ifndef NDEBUG
    for (Move move : moves_)
    {
        assert((uint64_t(1) << move.src_square) & occupied_mask,
                "Assert failed: there is a move from an empty square available");
    }
#endif
    
    bool check = under_attack_mask & king_mask;
    
    // if the player doesn't have any possible moves the game has ended
    if (moves_.empty())
    {
        if (check) // checkmate
        {
            end_ = isBlacksMove_ ? Status::WhiteWon : Status::BlackWon;
        }
        else // draw
        {
            end_ = Status::Draw;
        }
    }
            
    return check;
}

uint8_t ChessGame::enPassantSquare() const
{
    return enPassant_ ? prevMove_.trg_square : uint8_t(-1);
}

bool ChessGame::isDead() const
{
    uint64_t occupied = white_ | black_;
    
    // only kings left
    if (occupied == kings_)
    {
        return true;
    }
    
    // only kings and one bishop left
    if (occupied == (kings_ | bishops_) && oneBitSet(bishops_))
    {
        return true;
    }
    
    // only kings and one knight left
    if (occupied == (kings_ | knights_) && oneBitSet(knights_))
    {
        return true;
    }
    
    uint64_t black_bishops = black_ & bishops_;
    uint64_t white_bishops = white_ & bishops_;
    constexpr uint64_t WHITE_SQUARES = 0xAA55AA55AA55AA55;
    
    // only kings and two bishops left, which stand on the squares of the same color
    if (occupied == (kings_ | bishops_) &&
            oneBitSet(black_bishops) && oneBitSet(white_bishops) &&
            bool(black_bishops & WHITE_SQUARES) == bool(white_bishops & WHITE_SQUARES))
    {
        return true;
    }
    
    return false;
}

uint64_t ChessGame::calculatePlacementKey() const
{
    uint64_t key = 0;
    uint64_t iterator = white_ | black_;

    while (iterator)
    {
        const int square = ctz(iterator);
        const uint64_t square_mask = uint64_t(1) << square;
        key ^= pieceKey(square_mask & black_, getPieceOnSquare(square_mask), square);
        iterator ^= square_mask;
    }

    return key;
}

uint64_t ChessGame::placementKeyChange(const Move& move) const
{
    const Piece placed_piece = move.promotion ? move.promotion_piece : move.moved_piece;

    uint64_t change = pieceKey(isBlacksMove_, move.moved_piece, move.src_square)
        ^ pieceKey(isBlacksMove_, placed_piece, move.trg_square);

    if (move.capture)
    {
        unsigned captured_square = move.trg_square;

        if (move.en_passant)
        {
            captured_square += isBlacksMove_ ? 8 : -8;
        }

        change ^= pieceKey(!isBlacksMove_, move.captured_piece, captured_square);
    }

    if (move.castling)
    {
        const bool is_short = move.trg_square < move.src_square;
        const unsigned rook_from = is_short ? move.src_square - 3 : move.src_square + 4;
        const unsigned rook_to = is_short ? move.src_square - 1 : move.src_square + 1;

        change ^= pieceKey(isBlacksMove_, Piece::rook, rook_from)
            ^ pieceKey(isBlacksMove_, Piece::rook, rook_to);
    }

    return change;
}

uint64_t ChessGame::repetitionKey() const
{
    const unsigned castling_rights =
        castlingSB_ | (castlingSW_ << 1) | (castlingLB_ << 2) | (castlingLW_ << 3);

    uint64_t key = placementKey_ ^ ZOBRIST.castling[castling_rights];

    if (enPassant_)
    {
        key ^= ZOBRIST.en_passant[enPassantSquare() % 8];
    }

    if (isBlacksMove_)
    {
        key ^= ZOBRIST.black_moves;
    }

    return key;
}

bool ChessGame::isThreefoldRepetition() const
{
    const uint64_t current = positionHistory_.back();
    unsigned n_occurrences = 1;

    // only every second position has the same player to move
    for (std::size_t i = positionHistory_.size() - 1; i >= 2;)
    {
        i -= 2;

        if (positionHistory_[i] == current
            && ++n_occurrences == REPETITION_RULE_OCCURRENCES)
        {
            return true;
        }
    }

    return false;
}

unsigned int ChessGame::toSquareIndex(unsigned row, unsigned col)
{
    if (row >= 8 || col >= 8)
    {
        throw std::out_of_range("Square coordinates out of bounds");
    }

    return row * 8 + (7 - col);
}

unsigned int ChessGame::toSquareIndex(const std::string &algebraic_coordinates)
{
    if (algebraic_coordinates.length() != 2)
    {
        throw std::invalid_argument("Algebraic coordinates must be exactly two "
                                    "characters long");
    }

    char col_c = algebraic_coordinates[0];
    char row_c = algebraic_coordinates[1];
    int col = 7 - (int)(col_c - 'a');
    int row = row_c - '1';

    if (!(0 <= col && col <= 7) || !(0 <= row && row <= 7))
    {
        throw std::out_of_range("Algebraic coordinates out of range");
    }

    return row * 8 + col;
}

std::string ChessGame::toAlgebraicNotation(unsigned int square_index)
{
    if (square_index >= 64)
    {
        throw std::out_of_range("Square index out of bounds");
    }
    
    int row = square_index / 8;
    int col = 7 - (square_index % 8);
    char row_c = '1' + row;
    char col_c = 'a' + col;

    return {col_c, row_c};
}

bool ChessGame::isPawnDoubleStep(const Move &move)
{
    auto index_delta = abs(int(move.trg_square) - int(move.src_square));
    return move.moved_piece == Piece::pawn && index_delta == 16;
}

bool ChessGame::Hash::operator==(Hash rhs) const noexcept
{
    return hi == rhs.hi && lo == rhs.lo;
}

bool ChessGame::Hash::operator!=(Hash rhs) const noexcept
{
    return hi != rhs.hi || lo != rhs.lo;
}

bool ChessGame::Move::operator==(Move rhs) const noexcept
{
    return src_square == rhs.src_square && trg_square == rhs.trg_square &&
            castling == rhs.castling && en_passant == rhs.en_passant &&
            promotion == rhs.promotion && capture == rhs.capture &&
            promotion_piece == rhs.promotion_piece && moved_piece == rhs.moved_piece &&
            captured_piece == rhs.captured_piece;
}

bool ChessGame::Move::operator!=(Move rhs) const noexcept
{
    return !(*this == rhs);
}

ChessGame::ChessGame() :
        pawns_  (0x00FF00000000FF00),
        knights_(0x4200000000000042),
        bishops_  (0x2400000000000024),
        rooks_  (0x8100000000000081),
        queens_(0x1000000000000010),
        kings_  (0x0800000000000008),
        black_ (0xFFFF000000000000),
        white_  (0x000000000000FFFF),
        isBlacksMove_(false),
        castlingSB_(true),
        castlingSW_(true),
        castlingLB_(true),
        castlingLW_(true),
        prevMove_{uint8_t(-1)},
        enPassant_(false),
        nNonCaptures_(0),
        nFullMoves_(1),
        end_(Status::InProgress)
{
    isCheck_ = update();
    placementKey_ = calculatePlacementKey();
    positionHistory_ = {repetitionKey()};
}
        
bool ChessGame::operator==(const ChessGame& rhs) const
{
    return 
            pawns_ == rhs.pawns_ && knights_ == rhs.knights_ &&
            bishops_ == rhs.bishops_ && rooks_ == rhs.rooks_ &&
            queens_ == rhs.queens_ && kings_ == rhs.kings_ &&
            black_ == rhs.black_ && white_ == rhs.white_ &&
            isBlacksMove_ == rhs.isBlacksMove_ && enPassantSquare() == rhs.enPassantSquare() &&
            castlingSB_ == rhs.castlingSB_ && castlingSW_ == rhs.castlingSW_ &&
            castlingLB_ == rhs.castlingLB_ && castlingLW_ == rhs.castlingLW_ &&
            end_ == rhs.end_ && nNonCaptures_ == rhs.nNonCaptures_;
}

bool ChessGame::operator!=(const ChessGame& rhs) const
{
    return !(*this == rhs);
}

bool ChessGame::loadFEN(const std::string& position_string)
{
    ChessGame copy = *this;
    
    pawns_ = knights_ = bishops_ = rooks_ = queens_ = kings_ = white_ = black_ = 0;
    castlingSB_ = castlingSW_ = castlingLB_ = castlingLW_ = 0;
    prevMove_ = Move();
    end_ = Status::InProgress;
    
#ifdef MOVE_HISTORY
    moveHistory_.clear();
#endif
    
    std::stringstream sstream(position_string);
    
    std::string pieces;
    std::string color;
    std::string castling;
    std::string en_passant;
    std::string halfmoves;
    std::string moves;
    
    sstream >> pieces >> color >> castling >> en_passant >> halfmoves >> moves;
    
    if (
            !sstream ||
            pieces.size() + color.size() + castling.size() + en_passant.size() +
            halfmoves.size() + moves.size() !=
            position_string.size() - std::count(position_string.cbegin(), position_string.cend(), ' '))
    {
        *this = copy;
        return false;
    }
    
    int bit_id = 63;
    
    for (auto c : pieces)
    {
        if (std::isalpha(c))
        {
            const uint64_t bit = uint64_t(1) << bit_id;
            (std::isupper(c) ? white_ : black_) |= bit;
            
            switch (std::toupper(c))
            {
            case 'P' :
                pawns_ |= bit;
                break;
            case 'N' :
                knights_ |= bit;
                break;
            case 'B' :
                bishops_ |= bit;
                break;
            case 'R' :
                rooks_ |= bit;
                break;
            case 'Q' :
                queens_ |= bit;
                break;
            case 'K' :
                kings_ |= bit;
                break;
            default:
                break;
            }
            
            --bit_id;
        }
        else if (std::isdigit(c))
        {
            bit_id -= c - '0';
        }
    }
    
    if (bit_id != -1)
    {
        *this = copy;
        return false;
    }
    
    if (color.size() != 1 || (color[0] != 'w' && color[0] != 'b'))
    {
        *this = copy;
        return false;
    }
    
    isBlacksMove_ = color[0] == 'b';
    
    if (castling.size() != 1 || castling[0] != '-')
    {
        for (auto c : castling)
        {
            bool* flag = nullptr;

            switch (c)
            {
            case 'K' :
                flag = &castlingSW_;
                break;
            case 'Q' :
                flag = &castlingLW_;
                break;
            case 'k' :
                flag = &castlingSB_;
                break;
            case 'q' :             
                flag = &castlingLB_;
                break;
            default :
                break;
            }

            if (!flag || *flag)
            {
                *this = copy;
                return false;
            }

            *flag = true;
        }
    }

    if (en_passant.size() == 2)
    {
        // the rank of the passed square depends on which player made the double step
        const bool valid_square = en_passant[0] >= 'a' && en_passant[0] <= 'h'
            && en_passant[1] == (isBlacksMove_ ? '3' : '6');

        if (!valid_square)
        {
            *this = copy;
            return false;
        }

        const int passed_square = toSquareIndex(en_passant);
        const int step = isBlacksMove_ ? 8 : -8;
        const int src_square = passed_square - step;
        const int trg_square = passed_square + step;

        const uint64_t opponents_pawns = pawns_ & (isBlacksMove_ ? white_ : black_);
        const uint64_t must_be_empty = (uint64_t(1) << passed_square) | (uint64_t(1) << src_square);

        // capturing a pawn which isn't there would corrupt the board
        if (!(opponents_pawns & (uint64_t(1) << trg_square)) || ((white_ | black_) & must_be_empty))
        {
            *this = copy;
            return false;
        }

        prevMove_.moved_piece = Piece::pawn;
        prevMove_.src_square = src_square;
        prevMove_.trg_square = trg_square;
    }
    else if (en_passant.size() != 1 || en_passant[0] != '-')
    {
        *this = copy;
        return false;
    }
    
    if (halfmoves.empty() || !std::isdigit(halfmoves[0]) ||
            moves.empty() || !std::isdigit(moves[0]))
    {
        *this = copy;
        return false;
    }
    
    unsigned long n_halfmoves;
    unsigned long n_fullmoves;
    
    try
    {
        n_halfmoves = std::stoul(halfmoves);
        n_fullmoves = std::stoul(moves);
        if (n_fullmoves < 1 || n_halfmoves > FIFTY_MOVE_RULE_HALFMOVES)
        {
            throw std::out_of_range("");
        }
    } catch (...)
    {
        *this = copy;
        return false;
    }
    
    nNonCaptures_ = n_halfmoves;
    nFullMoves_ = n_fullmoves;
    isCheck_ = update();
    placementKey_ = calculatePlacementKey();
    positionHistory_ = {repetitionKey()};
    return true;
}

std::string ChessGame::getFEN() const
{
    std::string result;

    int empty_square_cnt = 0;
    int square_index = 63;
    for (auto bit_it = uint64_t(1) << 63; bit_it; bit_it >>= 1, --square_index)
    {
        char c;
        
        if (bit_it & knights_)
        {
            c = 'n';
        }
        else if (bit_it & bishops_)
        {
            c = 'b';
        }
        else if (bit_it & rooks_)
        {
            c = 'r';
        }
        else if (bit_it & queens_)
        {
            c = 'q';
        }
        else if (bit_it & pawns_)
        {
            c = 'p';
        }
        else if (bit_it & kings_)
        {
            c = 'k';
        }
        else
        {
            c = '\0';
        }

        if (bit_it & white_)
        {
            c = std::toupper(c);
        }        

        bool is_rank_boundary = (square_index % 8 == 7);
        bool is_occupied = (c != '\0');

        if ((is_occupied || is_rank_boundary) && empty_square_cnt)
        {
            result += std::to_string(empty_square_cnt);
            empty_square_cnt = 0;            
        }

        if (is_rank_boundary && square_index != 63)
        {
            result += '/';
        }

        if (is_occupied)
        {
            result += c;
        }
        else
        {
            empty_square_cnt += 1;
        }
    }

    if (empty_square_cnt)
    {
        result += std::to_string(empty_square_cnt);
    }

    result += ' ';

    if (isBlacksMove_)
    {
        result += 'b';
    }
    else
    {
        result += 'w';
    }

    result += ' ';

    if (castlingSW_)
    {
        result += 'K';
    }
    if (castlingLW_)
    {
        result += 'Q';
    }
    if (castlingSB_)
    {
        result += 'k';
    }
    if (castlingLB_)
    {
        result += 'q';
    }
    if (!(castlingSW_ || castlingLW_ || castlingSB_ || castlingLB_))
    {
        result += '-';
    }

    result += ' ';

    if (isPawnDoubleStep(prevMove_))
    {
        int source_square = prevMove_.src_square;
        int target_square = prevMove_.trg_square;
        int passed_square_index = (source_square + target_square) / 2;
        result += toAlgebraicNotation(passed_square_index);
    }
    else
    {
        result += '-';
    }

    result += ' ';

    result += std::to_string(nNonCaptures_);

    result += ' ';

    result += std::to_string(nFullMoves_);

    return result;
}

std::optional<ChessGame::Piece> ChessGame::getPieceAt(unsigned square) const
{
    uint64_t square_mask = uint64_t(1) << square;

    if ((white_ | black_) & square_mask)
    {
        return getPieceOnSquare(square_mask);
    }
    else
    {
        return std::nullopt;
    }
}

std::optional<bool> ChessGame::getColorAt(unsigned square) const
{
    if (square >= 64)
    {
        throw std::invalid_argument("Square index out of range");
    }
    
    auto square_mask = uint64_t(1) << square;

    if (square_mask & black_)
    {
        return true;
    }
    else if (square_mask & white_)
    {
        return false;
    }
    else
    {
        return std::nullopt;
    }
}

std::optional<ChessGame::Piece> ChessGame::getPieceAt(const std::string& coordinates) const
{
    return getPieceAt(toSquareIndex(coordinates));
}

unsigned int ChessGame::countPieces(Piece type, bool black) const
{
    uint64_t mask = 0;

    switch (type)
    {
    case Piece::knight:
        mask = knights_;
        break;
    case Piece::bishop:
        mask = bishops_;
        break;
    case Piece::rook:
        mask = rooks_;
        break;
    case Piece::queen:
        mask = queens_;
        break;
    case Piece::pawn:
        mask = pawns_;
        break;
    case Piece::king:
        mask = kings_;
        break;
    default:
        break;
    }

    if (black)
    {
        mask &= black_;
    }
    else
    {
        mask &= white_;
    }

    return popcount(mask);
}

const std::vector<std::tuple<unsigned, bool, ChessGame::Piece>> ChessGame::piecesList() const
{
    std::vector<std::tuple<unsigned, bool, ChessGame::Piece>> pieces_list;

    // iterate through all occupied squares
    uint64_t iterator = white_ | black_;
    int piece_square;
    uint64_t piece_mask;
    while (iterator)
    {
        piece_square = ctz(iterator);
        piece_mask = uint64_t(1) << piece_square;

        pieces_list.push_back({
            piece_square,
            piece_mask & black_,
            getPieceOnSquare(piece_mask)});

        iterator ^= piece_mask;
    }

    return pieces_list;
}

const std::vector<ChessGame::Move>& ChessGame::possibleMoves() const
{
    return moves_;
}

const std::vector<std::string> ChessGame::possibleMovesUCI() const
{
    std::vector<std::string> moves_list;
    
    for (const auto& move : moves_)
    {
        moves_list.push_back(asUCI(move));
    }

    return moves_list;
}

std::array<uint64_t, 8> ChessGame::masks() const
{
    return
        { pawns_, knights_, bishops_, rooks_, queens_, kings_, black_, white_ };
}

inline void __attribute__((always_inline)) doCastling(
uint64_t rook_from, uint64_t rook_to, uint64_t& player_mask, uint64_t& rooks_mask)
{
#ifndef NDEBUG
    assert(rooks_mask & rook_from, "Castling: invalid rook position");
    assert(player_mask & rook_from, "Castling: there is an opponent's piece at the rook position");
#endif
    
    player_mask ^= rook_from;
    player_mask ^= rook_to;
    rooks_mask ^= rook_from;
    rooks_mask ^= rook_to;
}

ChessGame::Status ChessGame::makeMove(unsigned move_index)
{
    if (end_ != Status::InProgress)
    {
        throw std::logic_error("Game has already ended");
    }
    
    if (move_index >= moves_.size())
    {
        throw std::out_of_range("Invalid move index");
    }
    
    Move move = moves_[move_index];
    uint64_t from  = uint64_t(1) << move.src_square;
    uint64_t to = uint64_t(1) << move.trg_square;
    
    uint64_t& players      = isBlacksMove_ ? black_ : white_;
    uint64_t& opponents = isBlacksMove_ ? white_ : black_;
    
#ifndef NDEBUG
    assert(!(to & kings_),
            "Assert failed: move is capturing king");
    assert(!(move.capture && !move.en_passant) || (to & opponents),
            "Assert failed: move is supposed to capture but does not capture any piece");
#endif
    
    placementKey_ ^= placementKeyChange(move);

    // capturing opponent's pieces
    opponents &= ~to;
    pawns_ &= ~to;
    knights_ &= ~to;
    bishops_ &= ~to;
    rooks_ &= ~to;
    queens_ &= ~to;
            
    // move player's piece
    if (from & pawns_)
    {
        pawns_ ^= from;
        pawns_ ^= to;
    }
    else if (from & knights_)
    {
        knights_ ^= from;
        knights_ ^= to;
    }
    else if (from & bishops_)
    {
        bishops_ ^= from;
        bishops_ ^= to;
    }
    else if (from & rooks_)
    {
        rooks_ ^= from;
        rooks_ ^= to;
    }    
    else if (from & queens_)
    {
        queens_ ^= from;
        queens_ ^= to;
    }
    else
    {
        kings_ ^= from;
        kings_ ^= to;
    }
    
    players ^= from;
    players ^= to;
        
    if (move.promotion)
    {        
        pawns_ ^= to;
        switch (move.promotion_piece)
        {
        case Piece::knight:
            knights_ ^= to;
            break;
        case Piece::bishop:
            bishops_ ^= to;
            break;            
        case Piece::rook:
            rooks_ ^= to;
            break;
        case Piece::queen:
            queens_ ^= to;
            break;
        default:
#ifndef NDEBUG
            assert(false, "Assert failed: promoting to invalid piece type");
#endif
            break;
        }
    }
    
    if (from & (uint64_t(1) << 3))
    {
        castlingSW_ = false;
        castlingLW_ = false;
    }
    else if (from & (uint64_t(1) << 59))
    {
        castlingSB_ = false;
        castlingLB_ = false;
    }
    
    if ((from | to) & (uint64_t(1) << 0))
    {
        castlingSW_ = false;
    }
    
    if ((from | to) & (uint64_t(1) << 7))
    {
        castlingLW_ = false;
    }
    
    if ((from | to) & (uint64_t(1) << 56))
    {
        castlingSB_ = false;
    }
    
    if ((from | to) & (uint64_t(1) << 63))
    {
        castlingLB_ = false;
    }
    
    if (move.castling)
    {
        switch (to)
        {
        case 0x0200000000000000: // short, black
            doCastling(0x0100000000000000, 0x0400000000000000, players, rooks_);
            break;
        case 0x0000000000000002: // short, white
            doCastling(0x0000000000000001, 0x0000000000000004, players, rooks_);
            break;
        case 0x2000000000000000: // long,  black
            doCastling(0x8000000000000000, 0x1000000000000000, players, rooks_);
            break;
        case 0x0000000000000020: // long,  white
            doCastling(0x0000000000000080, 0x0000000000000010, players, rooks_);
            break;
        default:
            break;
        }
    }
    
#ifdef CASTLING_LOG
    std::clog << "Castling rights: " << castlingSB_ << castlingSW_ << castlingLB_;
    std::clog << castlingLW_ << std::endl;
#endif
    
    if (move.en_passant)
    {
        uint64_t bity_pionek = 
                uint64_t(1) << (move.trg_square + (isBlacksMove_ ? 8 : -8));
        
#ifndef NDEBUG
        assert(bity_pionek & pawns_ & opponents,
                "Assert failed: there is no piece on the captured en-passant square");
#endif
        opponents ^= bity_pionek;
        pawns_ ^= bity_pionek;
    }
  
#ifndef NDEBUG
    assert(popcount(kings_) == 2,
            "Number of kings on the board is not two");
    assert((pawns_ | knights_ | bishops_ | rooks_ | queens_ | kings_) ==
            (black_ | white_),
        "Color masks do not match piece type masks");
    assert(placementKey_ == calculatePlacementKey(),
        "Incrementally updated placement key is invalid");
#endif
    
#ifdef MOVE_HISTORY
    moveHistory_.push_back(move_index);
#endif
    
    if (isBlacksMove_)
    {
        nFullMoves_ += 1;
    }

    prevMove_ = move;
    isBlacksMove_ = !isBlacksMove_;
    isCheck_ = update();
    
    if (end_ != Status::InProgress)
    {
        return end_;
    }
    
    // checking the 50-move rule
    if (move.capture || move.moved_piece == Piece::pawn)
    {
        nNonCaptures_ = 0;
        // none of the previous positions can occur again
        positionHistory_.clear();
    }
    else if (++nNonCaptures_ >= FIFTY_MOVE_RULE_HALFMOVES)
    {
        moves_.clear();
        return end_ = Status::Draw;
    }
    
    positionHistory_.push_back(repetitionKey());

    if (isDead() || isThreefoldRepetition())
    {
        moves_.clear();
        return end_ = Status::Draw;
    }
    
    return Status::InProgress;
}

bool ChessGame::makeMove(unsigned from, unsigned to)
{
    for (unsigned i = 0; i < moves_.size(); ++i)
    {
        if (moves_[i].src_square == from && moves_[i].trg_square == to)
        {
            makeMove(i);
            return true;
        }
    }

    return false;
}

bool ChessGame::makeMove(const std::string &uci_long_algebraic_notation)
{
    auto move_str = uci_long_algebraic_notation;
    
    if (!(4 <= move_str.size() && move_str.size() <= 5))
    {
        return false;
    }

    for (auto& c : move_str)
    {
        c = std::tolower(c);
    }

    if (   !('a' <= move_str[0] && move_str[0] <= 'h')
        || !('1' <= move_str[1] && move_str[1] <= '8')
        || !('a' <= move_str[2] && move_str[2] <= 'h')
        || !('1' <= move_str[3] && move_str[3] <= '8'))
    {
        return false;
    }

    if (move_str.size() == 5 && !(move_str[4] == 'q' || move_str[4] == 'r'
                                  || move_str[4] == 'b' || move_str[4] == 'n'))
    {
        return false;
    }

    auto from = toSquareIndex(move_str.substr(0, 2));
    auto to = toSquareIndex(move_str.substr(2, 2));
    bool is_promotion = move_str.length() == 5;

    Piece promotion_piece;
    if (is_promotion)
    {
        switch (move_str[4])
        {
            case 'q':
                promotion_piece = Piece::queen;
                break;
            case 'r':
                promotion_piece = Piece::rook;
                break;
            case 'b':
                promotion_piece = Piece::bishop;
                break;
            case 'n':
                promotion_piece = Piece::knight;
                break;
        }
    }

    for (unsigned i = 0; i < moves_.size(); ++i)
    {
        if (moves_[i].src_square == from && moves_[i].trg_square == to
            && moves_[i].promotion == is_promotion)
        {
            if (is_promotion && promotion_piece != moves_[i].promotion_piece)
            {
                continue;
            }

            makeMove(i);
            return true;
        }
    }

    return false;
}

ChessGame::Move ChessGame::lastMove() const
{
    return prevMove_;
}

ChessGame::Status ChessGame::status() const
{
    return end_;
}

bool ChessGame::ended() const
{
    return end_ != Status::InProgress;
}

bool ChessGame::blackMoves() const
{
    return isBlacksMove_;
}

bool ChessGame::isCheck() const
{
    return isCheck_;
}

bool ChessGame::canBlackCastleQueenside() const
{
    return castlingLB_;
}

bool ChessGame::canBlackCastleKingside() const
{
    return castlingSB_;
}

bool ChessGame::canWhiteCastleQueenside() const
{
    return castlingLW_;
}

bool ChessGame::canWhiteCastleKingside() const
{
    return castlingSW_;
}

void ChessGame::writeToStdout() const
{
    uint64_t occupied = white_ | black_;
    
    for (int y = 7; y >= 0; --y)
    {
        std::cout << y + 1;
        
        for (int x = 7; x >= 0; --x)
        {
            int i = y * 8 + x; // bit index
            uint64_t this_square = uint64_t(1) << i;

            char c = ' ';

            if (occupied & this_square)
            {
                if (this_square & pawns_)
                {
                    c = 'p';
                }
                else if (this_square & knights_)
                {
                    c = 'n';
                }
                else if (this_square & bishops_)
                {
                    c = 'b';
                }
                else if (this_square & rooks_)
                {
                    c = 'r';
                }
                else if (this_square & queens_)
                {
                    c = 'q';
                }
                else if (this_square & kings_)
                {
                    c = 'k';
                }
                else
                {
                    assert(false, "Invalid game state.");
                }

                if (this_square & white_)
                {
                    c = toupper(c);
                }
            }

            std::cout << c;
        }
        std::cout << std::endl;
    }
    std::cout << "*abcdefgh" << std::endl;
}

ChessGame::Hash ChessGame::hash() const
{
    constexpr uint32_t HASH_SEED = 3042458145;
    auto hash_key = asBytes(
        pawns_, knights_, bishops_, rooks_, queens_, kings_, black_, white_,
        (int)end_, nNonCaptures_, castlingSB_, castlingSW_, castlingLB_,
        castlingLW_, enPassantSquare(), isBlacksMove_);
    uint64_t hash[2] = {};
    MurmurHash3_x64_128(&hash_key[0], hash_key.size(), HASH_SEED, hash);
    return Hash{hash[0], hash[1]};
}

unsigned long ChessGame::fullMoveCounter() const
{
    return nFullMoves_;
}

unsigned long ChessGame::nonCaptureCounter() const
{
    return nNonCaptures_;
}

std::string ChessGame::asUCI(const Move &move)
{
    std::string uci_string;
    uci_string += toAlgebraicNotation(move.src_square);
    uci_string += toAlgebraicNotation(move.trg_square);
    if (move.promotion)
    {
        switch (move.promotion_piece)
        {
            case Piece::knight:
                uci_string += 'n';
                break;
            case Piece::bishop:
                uci_string += 'b';
                break;
            case Piece::rook:
                uci_string += 'r';
                break;
            case Piece::queen:
                uci_string += 'q';
                break;
            default:
                throw std::invalid_argument("`move` has invalid promotion piece");
                break;
        }
    }
    return uci_string;
}
