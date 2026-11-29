#include "chess.hpp"
#include <gtest/gtest.h>
#include <vector>
#include <random>
#include <stdexcept>
#include <string>

namespace
{

class BreadthFirstSearcher
{
public:

    BreadthFirstSearcher(const ChessGame& starting_position)
    {
        nodes_.push_back(starting_position);
    }

    void expand()
    {
        std::vector<ChessGame> next_level_nodes;
        for (const auto& position : nodes_)
        {
            for (auto i = 0u; i < position.possibleMoves().size(); ++i)
            {
                auto deeper_position = position;
                deeper_position.makeMove(i);
                next_level_nodes.push_back(deeper_position);
            }
        }

        nodes_ = next_level_nodes;
    }

    const std::vector<ChessGame>& foundPositions() const
    {
        return nodes_;
    }

private:

    std::vector<ChessGame> nodes_;
};

class DepthFirstSearcher
{
public:

    DepthFirstSearcher(const ChessGame& starting_position, int depth_limit)
        : startingPosition_(starting_position), depthLimit_(depth_limit)
    {}

    void expandRandomly()
    {
        nodes_.clear();
        nodes_.push_back(startingPosition_);

        for (int depth = 0; !nodes_.back().ended() && depth <= depthLimit_; ++depth)
        {
            std::uniform_int_distribution<> d(0, nodes_.back().possibleMoves().size() - 1);
            auto random_move_id = d(generator_);
            auto new_position = nodes_.back();
            new_position.makeMove(random_move_id);
            nodes_.push_back(new_position);
        }
    }

    const std::vector<ChessGame>& foundPositions() const
    {
        return nodes_;
    }

private:

    const ChessGame startingPosition_;
    const int depthLimit_;
    std::vector<ChessGame> nodes_;
    static std::mt19937 generator_;
};

std::mt19937 DepthFirstSearcher::generator_{41843241u};

template <typename T>
void concatenate(std::vector<T>& v, const std::vector<T>& u)
{
    v.reserve(v.size() + u.size());
    v.insert(v.end(), u.cbegin(), u.cend());
}

} // anonymous namespace

TEST(ChessGame, BFSHashPropertiesTest)
{
    constexpr int MAX_DEPTH = 3;

    BreadthFirstSearcher bfs(ChessGame{});
    std::vector<ChessGame> all_positions = {ChessGame{}};

    for (int i = 0; i < MAX_DEPTH; ++i)
    {
        bfs.expand();
        concatenate(all_positions, bfs.foundPositions());
    }

    std::size_t n_conflicts = 0;

    for (int i = 0; i < all_positions.size() - 1; ++i)
    {
        for (int j = i + 1; j < all_positions.size(); ++j)
        {
            const auto& pos_a = all_positions[i];
            const auto& pos_b = all_positions[j];

            if (pos_a == pos_b)
            {
                EXPECT_EQ(pos_a.hash(), pos_b.hash()) << "positions equal, hashes not";
            }
            else
            {
                EXPECT_NE(pos_a.hash(), pos_b.hash()) << "positions not equal, hash equal";
            }

            auto pos_a_copy = pos_a;
            ChessGame::Hash pos_a_hash = pos_a.hash();
            EXPECT_EQ(pos_a_hash, pos_a.hash());
            EXPECT_EQ(pos_a.hash(), pos_a_copy.hash());
        }
    }
}

TEST(ChessGame, DFSHashPropertiesTest)
{
    constexpr int N_EXPANSIONS = 200;
    constexpr int DEPTH_LIMIT = 50;

    DepthFirstSearcher dfs(ChessGame{}, DEPTH_LIMIT);
    std::vector<ChessGame> all_positions = {ChessGame{}};

    for (int i = 0; i < N_EXPANSIONS; ++i)
    {
        dfs.expandRandomly();
        concatenate(all_positions, dfs.foundPositions());
    }

    for (int i = 0; i < all_positions.size() - 1; ++i)
    {
        for (int j = i + 1; j < all_positions.size(); ++j)
        {
            const auto& pos_a = all_positions[i];
            const auto& pos_b = all_positions[j];

            if (pos_a == pos_b)
            {
                EXPECT_EQ(pos_a.hash(), pos_b.hash()) << "positions equal, hashes not";
            }
            else
            {
                EXPECT_NE(pos_a.hash(), pos_b.hash()) << "positions not equal, hash equal";
            }

            auto pos_a_copy = pos_a;
            ChessGame::Hash pos_a_hash = pos_a.hash();
            EXPECT_EQ(pos_a_hash, pos_a.hash());
            EXPECT_EQ(pos_a.hash(), pos_a_copy.hash());
        }
    }
}

TEST(ChessGame, DFSHashOfCopyTest)
{
    constexpr int N_EXPANSIONS = 5;
    constexpr int DEPTH_LIMIT = 1000;

    DepthFirstSearcher dfs(ChessGame{}, DEPTH_LIMIT);

    for (int i = 0; i < N_EXPANSIONS; ++i)
    {
        dfs.expandRandomly();
        for (const auto& pos : dfs.foundPositions())
        {
            auto pos_hash = pos.hash();
            auto pos_copy = pos;
            auto pos_copy_hash = pos_copy.hash();
            EXPECT_EQ(pos_hash, pos.hash());
            EXPECT_EQ(pos_copy_hash, pos_copy.hash());
            EXPECT_EQ(pos_hash, pos_copy_hash);
        }
    }
}

namespace
{

    struct MoveCount
    {
        std::size_t n_total, n_captures, n_en_passants, n_castles, n_promotions;
        bool operator==(const MoveCount& rhs) const
        {
            return n_total == rhs.n_total && n_captures == rhs.n_captures &&
                   n_en_passants == rhs.n_en_passants &&
                   n_castles == rhs.n_castles && n_promotions == rhs.n_promotions;
        }
    };

    MoveCount countMoves(const ChessGame& position)
    {
        MoveCount count = {};
        count.n_total = position.possibleMoves().size();
        for (const auto& move : position.possibleMoves())
        {
            count.n_captures    += move.capture;
            count.n_en_passants += move.en_passant;
            count.n_castles     += move.castling;
            count.n_promotions  += move.promotion;
        }

        return count;
    }

    MoveCount countMoves(const std::vector<ChessGame>& positions)
    {
        MoveCount sum = {};

        for (const ChessGame& p : positions)
        {
            auto cnt = countMoves(p);
            sum.n_total       += cnt.n_total;
            sum.n_captures    += cnt.n_captures;
            sum.n_en_passants += cnt.n_en_passants;
            sum.n_castles     += cnt.n_castles;
            sum.n_promotions  += cnt.n_promotions;
        }

        return sum;
    }

} // anonymous namespace

TEST(ChessGame, PerftTestPosition1)
{
    constexpr MoveCount EXPECTED[] = {
        {20, 0, 0, 0, 0},
        {400, 0, 0, 0, 0},
        {8902, 34, 0, 0, 0},
        {197281, 1576, 0, 0, 0},
        {4865609, 82719, 258, 0, 0},
    };
    constexpr int N = sizeof EXPECTED / sizeof EXPECTED[0];

    BreadthFirstSearcher bfs(ChessGame{});

    for (int i = 0; i < N; ++i)
    {
        EXPECT_EQ(countMoves(bfs.foundPositions()), EXPECTED[i]);
        bfs.expand();
    }
}

TEST(ChessGame, PerftTestPosition2Kiwipete)
{
    constexpr MoveCount EXPECTED[] = {
        {48, 8, 0, 2, 0},
        {2039, 351, 1, 91, 0},
        {97862, 17102, 45, 3162, 0},
        {4085603, 757163, 1929, 128013, 15172},
        //{193690690, 35043416, 73365, 4993637, 8392},
    };
    constexpr int N = sizeof EXPECTED / sizeof EXPECTED[0];

    ChessGame g;
    ASSERT_TRUE(g.loadFEN(
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"));
    BreadthFirstSearcher bfs(g);

    for (int i = 0; i < N; ++i)
    {
        EXPECT_EQ(countMoves(bfs.foundPositions()), EXPECTED[i]);
        bfs.expand();
    }
}

TEST(ChessGame, PerftTestPosition3)
{
    constexpr MoveCount EXPECTED[] = {
        {14, 1, 0, 0, 0},
        {191, 14, 0, 0, 0},
        {2812, 209, 2, 0, 0},
        {43238, 3348, 123, 0, 0},
        {674624, 52051, 1165, 0, 0},
    };
    constexpr int N = sizeof EXPECTED / sizeof EXPECTED[0];

    ChessGame g;
    ASSERT_TRUE(g.loadFEN(
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1"));
    BreadthFirstSearcher bfs(g);

    for (int i = 0; i < N; ++i)
    {
        EXPECT_EQ(countMoves(bfs.foundPositions()), EXPECTED[i]);
        bfs.expand();
    }
}

TEST(ChessGame, PerftTestPosition4)
{
    constexpr MoveCount EXPECTED[] = {
        {6, 0, 0, 0, 0},
        {264, 87, 0, 6, 48},
        {9467, 1021, 4, 0, 120},
        {422333, 131393, 0, 7795, 60032},
        //{15833292, 2046173, 6512, 0, 329464},
    };
    constexpr int N = sizeof EXPECTED / sizeof EXPECTED[0];

    ChessGame g;
    ASSERT_TRUE(g.loadFEN(
        "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1"));
    BreadthFirstSearcher bfs(g);

    for (int i = 0; i < N; ++i)
    {
        EXPECT_EQ(countMoves(bfs.foundPositions()), EXPECTED[i]);
        bfs.expand();
    }
}

TEST(ChessGame, PerftTestPosition4Mirror)
{
    constexpr MoveCount EXPECTED[] = {
        {6, 0, 0, 0, 0},
        {264, 87, 0, 6, 48},
        {9467, 1021, 4, 0, 120},
        {422333, 131393, 0, 7795, 60032},
        //{15833292, 2046173, 6512, 0, 329464},
    };
    constexpr int N = sizeof EXPECTED / sizeof EXPECTED[0];

    ChessGame g;
    ASSERT_TRUE(g.loadFEN(
        "r2q1rk1/pP1p2pp/Q4n2/bbp1p3/Np6/1B3NBn/pPPP1PPP/R3K2R b KQ - 0 1"));
    BreadthFirstSearcher bfs(g);

    for (int i = 0; i < N; ++i)
    {
        EXPECT_EQ(countMoves(bfs.foundPositions()), EXPECTED[i]);
        bfs.expand();
    }
}

TEST(ChessGame, PerftTestPosition5)
{
    constexpr std::size_t EXPECTED_TOTAL[] = {
        44,
        1486,
        62379,
        2103487,
        //89941194,
    };
    constexpr int N = sizeof EXPECTED_TOTAL / sizeof EXPECTED_TOTAL[0];

    ChessGame g;
    ASSERT_TRUE(g.loadFEN(
        "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8"));
    BreadthFirstSearcher bfs(g);

    for (int i = 0; i < N; ++i)
    {
        EXPECT_EQ(countMoves(bfs.foundPositions()).n_total, EXPECTED_TOTAL[i]);
        bfs.expand();
    }
}

TEST(ChessGame, PerftTestPosition6)
{
    constexpr std::size_t EXPECTED_TOTAL[] = {
        46,
        2079,
        89890,
        3894594,
        //164075551,
    };
    constexpr int N = sizeof EXPECTED_TOTAL / sizeof EXPECTED_TOTAL[0];

    ChessGame g;
    ASSERT_TRUE(g.loadFEN(
        "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10"));
    BreadthFirstSearcher bfs(g);

    for (int i = 0; i < N; ++i)
    {
        EXPECT_EQ(countMoves(bfs.foundPositions()).n_total, EXPECTED_TOTAL[i]);
        bfs.expand();
    }
}

TEST(ChessGame, countPiecesStartingPositionTest)
{
    ChessGame g;
    EXPECT_EQ(g.countPieces(ChessGame::Piece::knight, true), 2);
    EXPECT_EQ(g.countPieces(ChessGame::Piece::bishop, true), 2);
    EXPECT_EQ(g.countPieces(ChessGame::Piece::rook,   true), 2);
    EXPECT_EQ(g.countPieces(ChessGame::Piece::queen,  true), 1);
    EXPECT_EQ(g.countPieces(ChessGame::Piece::pawn,   true), 8);
    EXPECT_EQ(g.countPieces(ChessGame::Piece::king,   true), 1);

    EXPECT_EQ(g.countPieces(ChessGame::Piece::knight, false), 2);
    EXPECT_EQ(g.countPieces(ChessGame::Piece::bishop, false), 2);
    EXPECT_EQ(g.countPieces(ChessGame::Piece::rook,   false), 2);
    EXPECT_EQ(g.countPieces(ChessGame::Piece::queen,  false), 1);
    EXPECT_EQ(g.countPieces(ChessGame::Piece::pawn,   false), 8);
    EXPECT_EQ(g.countPieces(ChessGame::Piece::king,   false), 1);
}

TEST(ChessGame, algebraicNotationMakeMoveTest)
{
    ChessGame g;
    EXPECT_TRUE(g.makeMove("c2c4"));
    EXPECT_EQ(g.getPieceAt("c4"), ChessGame::Piece::pawn);
}

TEST(ChessGame, algebraicNotationMakeMovePromotionTest)
{
    ChessGame g;
    ASSERT_TRUE(g.loadFEN("k7/5P2/8/8/8/8/8/K7 w - - 0 1"));
    EXPECT_TRUE(g.makeMove("f7f8Q"));
    EXPECT_EQ(g.getPieceAt("f8"), ChessGame::Piece::queen);
}

TEST(ChessGame, algebraicNotationMakeMoveNoPromotionTest)
{
    ChessGame g;
    ASSERT_TRUE(g.loadFEN("k7/5P2/8/8/8/8/8/K7 w - - 0 1"));
    EXPECT_FALSE(g.makeMove("f7f8"));
    EXPECT_EQ(g.getPieceAt("f7"), ChessGame::Piece::pawn);
}

TEST(ChessGame, algebraicNotationChessGameTest)
{
    ChessGame g;
    EXPECT_TRUE(g.makeMove("c2c4")); 
    EXPECT_TRUE(g.makeMove("e7e5")); 
    EXPECT_TRUE(g.makeMove("b1c3")); 
    EXPECT_TRUE(g.makeMove("g8f6")); 
    EXPECT_TRUE(g.makeMove("e2e4")); 
    EXPECT_TRUE(g.makeMove("b8c6")); 
    EXPECT_TRUE(g.makeMove("d1f3")); 
    EXPECT_TRUE(g.makeMove("d7d6")); 
    EXPECT_TRUE(g.makeMove("h2h4")); 
    EXPECT_TRUE(g.makeMove("c8g4")); 
    EXPECT_TRUE(g.makeMove("h4h5")); 
    EXPECT_TRUE(g.makeMove("g4f3"));
    EXPECT_TRUE(g.makeMove("h5h6"));
    EXPECT_TRUE(g.makeMove("d8d7")); 
    EXPECT_TRUE(g.makeMove("h6g7"));
    EXPECT_TRUE(g.makeMove("e8c8")); 
    EXPECT_TRUE(g.makeMove("g7h8q"));
    EXPECT_TRUE(g.makeMove("f8g7"));
    EXPECT_TRUE(g.makeMove("h8g7"));
    EXPECT_TRUE(g.makeMove("d8f8"));
    EXPECT_TRUE(g.makeMove("f1d3"));
    EXPECT_TRUE(g.makeMove("c6b4"));
    EXPECT_TRUE(g.makeMove("g1f3"));
    EXPECT_TRUE(g.makeMove("d7a4"));
    EXPECT_TRUE(g.makeMove("e1g1"));
    EXPECT_TRUE(g.makeMove("c8b8"));
    EXPECT_TRUE(g.makeMove("c3a4"));
    EXPECT_TRUE(g.makeMove("b4c2"));
    EXPECT_TRUE(g.makeMove("g7f8"));
    EXPECT_TRUE(g.makeMove("f6e8"));
    EXPECT_TRUE(g.makeMove("f8e8"));

    ChessGame expected_result;
    expected_result.loadFEN("1k2Q3/ppp2p1p/3p4/4p3/N1P1P3/3B1N2/PPnP1PP1/R1B2RK1 b - - 1 1");
    EXPECT_EQ(expected_result, g);
}

TEST(ChessGame, fullMoveCounterTest)
{
    ChessGame g;
    EXPECT_EQ(g.fullMoveCounter(), 1);
    g.makeMove(0);
    EXPECT_EQ(g.fullMoveCounter(), 1);
    g.makeMove(0);
    EXPECT_EQ(g.fullMoveCounter(), 2);
}

TEST(ChessGame, fullMoveCounterLoadFenBlackStartsTest)
{
    ChessGame g;
    ASSERT_TRUE(g.loadFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq - 0 1"));
    EXPECT_EQ(g.fullMoveCounter(), 1);
    g.makeMove(0);
    EXPECT_EQ(g.fullMoveCounter(), 2);
    g.makeMove(0);
    EXPECT_EQ(g.fullMoveCounter(), 2);
    g.makeMove(0);
    EXPECT_EQ(g.fullMoveCounter(), 3);        
}

TEST(ChessGame, fullMoveCounterLoadFenWhiteStartsTest)
{
    ChessGame g;
    ASSERT_TRUE(g.loadFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
    EXPECT_EQ(g.fullMoveCounter(), 1);
    g.makeMove(0);
    EXPECT_EQ(g.fullMoveCounter(), 1);
    g.makeMove(0);
    EXPECT_EQ(g.fullMoveCounter(), 2);
    g.makeMove(0);
    EXPECT_EQ(g.fullMoveCounter(), 2);
    g.makeMove(0);
    EXPECT_EQ(g.fullMoveCounter(), 3);          
}

TEST(ChessGame, fullMoveCounterLoadFenTest)
{
    ChessGame g;
    ASSERT_TRUE(g.loadFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 79"));
    EXPECT_EQ(g.fullMoveCounter(), 79);
    g.makeMove(0);
    EXPECT_EQ(g.fullMoveCounter(), 79);
    g.makeMove(0);
    EXPECT_EQ(g.fullMoveCounter(), 80);
}

TEST(ChessGame, possibleMovesUCIEquivalenceTest)
{
    ChessGame g;

    for (int i = 0; i < g.possibleMoves().size(); ++i)
    {
        EXPECT_EQ(ChessGame::asUCI(g.possibleMoves()[i]), 
                                   g.possibleMovesUCI()[i]);
        
        auto g_uci_move = g;
        auto g_normal_move = g;
        
        EXPECT_TRUE(g_uci_move.makeMove(g.possibleMovesUCI()[i]));
        g_normal_move.makeMove(i);
        EXPECT_EQ(g_normal_move, g_uci_move);
    }
}

TEST(ChessGame, getColorAtWhiteTest)
{
    ChessGame g;

    auto white_square_color = g.getColorAt(13);
    EXPECT_TRUE(white_square_color.has_value());
    if (white_square_color.has_value())
    {
        EXPECT_FALSE(white_square_color.value());
    }
}

TEST(ChessGame, getColorAtBlackTest)
{
    ChessGame g;
    
    auto black_square_color = g.getColorAt(61);
    EXPECT_TRUE(black_square_color.has_value());
    if (black_square_color.has_value())
    {
        EXPECT_TRUE(black_square_color.value());
    }
}

TEST(ChessGame, getColorAtEmptyTest)
{
    ChessGame g;
    
    auto empty_square_color = g.getColorAt(30);
    EXPECT_FALSE(empty_square_color.has_value());
}

TEST(ChessGame, nonCaptureCounterIncrementTest)
{
    ChessGame g;

    EXPECT_EQ(g.nonCaptureCounter(), 0);
    ASSERT_TRUE(g.makeMove("g1f3"));
    EXPECT_EQ(g.nonCaptureCounter(), 1);
    ASSERT_TRUE(g.makeMove("b8c6"));
    EXPECT_EQ(g.nonCaptureCounter(), 2);
}

TEST(ChessGame, nonCaptureCounterPawnResetTest)
{
    ChessGame g;
    ASSERT_TRUE(g.loadFEN("8/4k3/1p6/8/6P1/2K5/8/1R6 w - - 0 1"));

    EXPECT_EQ(g.nonCaptureCounter(), 0);
    EXPECT_TRUE(g.makeMove("c3c4"));
    EXPECT_EQ(g.nonCaptureCounter(), 1);
    EXPECT_TRUE(g.makeMove("e7f6"));
    EXPECT_EQ(g.nonCaptureCounter(), 2);
    EXPECT_TRUE(g.makeMove("g4g5"));
    EXPECT_EQ(g.nonCaptureCounter(), 0);
}

TEST(ChessGame, nonCaptureCounterCaptureResetTest)
{
    ChessGame g;
    ASSERT_TRUE(g.loadFEN("8/4k3/1p6/8/6P1/2K5/8/1R6 w - - 0 1"));

    EXPECT_EQ(g.nonCaptureCounter(), 0);
    EXPECT_TRUE(g.makeMove("c3c4"));
    EXPECT_EQ(g.nonCaptureCounter(), 1);
    EXPECT_TRUE(g.makeMove("e7f6"));
    EXPECT_EQ(g.nonCaptureCounter(), 2);
    EXPECT_TRUE(g.makeMove("b1b6"));
    EXPECT_EQ(g.nonCaptureCounter(), 0);
}

TEST(ChessGame, nonCaptureCounterCaptureLoadFENTest)
{
    ChessGame g;
    ASSERT_TRUE(g.loadFEN("8/4k3/1p6/8/6P1/2K5/8/1R6 w - - 7 1"));

    EXPECT_EQ(g.nonCaptureCounter(), 7);
}

namespace
{
    // Plays the given moves (UCI notation). Expects every move to be legal and
    // the game to be still in progress after each of them.
    void playWithoutEnding(ChessGame& game, const std::vector<std::string>& moves)
    {
        for (const auto& move : moves)
        {
            ASSERT_TRUE(game.makeMove(move)) << move;
            ASSERT_FALSE(game.ended()) << move;
        }
    }
}

TEST(ChessGame, threefoldRepetitionTest)
{
    ChessGame g;
    ASSERT_NO_FATAL_FAILURE(playWithoutEnding(g,
        {"g1f3", "g8f6", "f3g1", "f6g8", "g1f3", "g8f6", "f3g1"}));

    // the starting position occurs for the third time
    ASSERT_TRUE(g.makeMove("f6g8"));
    EXPECT_EQ(g.status(), ChessGame::Status::Draw);
    EXPECT_TRUE(g.possibleMoves().empty());
    EXPECT_THROW(g.makeMove(0u), std::logic_error);
}

// The same position can be reached by different moves each time.
TEST(ChessGame, threefoldRepetitionDifferentMovesTest)
{
    ChessGame g;
    ASSERT_NO_FATAL_FAILURE(playWithoutEnding(g,
        {"g1f3", "g8f6", "f3g1", "f6g8", "b1c3", "b8c6", "c3b1"}));

    ASSERT_TRUE(g.makeMove("c6b8"));
    EXPECT_EQ(g.status(), ChessGame::Status::Draw);
}

TEST(ChessGame, threefoldRepetitionPlayerToMoveTest)
{
    ChessGame g;
    ASSERT_TRUE(g.loadFEN("4k3/8/8/8/8/8/8/R3K3 w - - 0 1"));

    // the same squares are occupied for the third time, but by then it was black
    // to move only once
    ASSERT_NO_FATAL_FAILURE(playWithoutEnding(g,
        {"a1a2", "e8d8", "a2a1", "d8e8", "a1a3", "e8d8", "a3a2", "d8e8", "a2a1"}));
}

// The positions before and after losing castling rights are different.
TEST(ChessGame, threefoldRepetitionCastlingRightsTest)
{
    ChessGame g;
    ASSERT_TRUE(g.loadFEN("4k3/8/8/8/8/8/8/4K2R w K - 0 1"));
    ASSERT_NO_FATAL_FAILURE(playWithoutEnding(g,
        {"h1h2", "e8d8", "h2h1", "d8e8", "h1h2", "e8d8", "h2h1", "d8e8"}));

    // the position after the first move occurs for the third time
    ASSERT_TRUE(g.makeMove("h1h2"));
    EXPECT_EQ(g.status(), ChessGame::Status::Draw);
}

// The position in which capturing en passant is possible is different.
TEST(ChessGame, threefoldRepetitionEnPassantTest)
{
    ChessGame g;
    ASSERT_TRUE(g.loadFEN("4k3/8/8/8/3p4/8/4P3/4K3 w - - 0 1"));
    ASSERT_NO_FATAL_FAILURE(playWithoutEnding(g,
        {"e2e4", "e8d8", "e1d1", "d8e8", "d1e1", "e8d8", "e1d1", "d8e8", "d1e1"}));

    ASSERT_TRUE(g.makeMove("e8d8"));
    EXPECT_EQ(g.status(), ChessGame::Status::Draw);
}

// A double step does not make the position different if the pawn cannot be
// captured.
TEST(ChessGame, threefoldRepetitionNoEnPassantTest)
{
    ChessGame g;
    ASSERT_TRUE(g.loadFEN("4k3/8/8/8/7p/8/4P3/4K3 w - - 0 1"));
    ASSERT_NO_FATAL_FAILURE(playWithoutEnding(g,
        {"e2e4", "e8d8", "e1d1", "d8e8", "d1e1", "e8d8", "e1d1", "d8e8"}));

    ASSERT_TRUE(g.makeMove("d1e1"));
    EXPECT_EQ(g.status(), ChessGame::Status::Draw);
}

TEST(ChessGame, threefoldRepetitionLoadFENTest)
{
    ChessGame g;
    ASSERT_NO_FATAL_FAILURE(playWithoutEnding(g,
        {"g1f3", "g8f6", "f3g1", "f6g8", "g1f3", "g8f6"}));
    const std::string fen = g.getFEN(); // this position has occurred twice
    ASSERT_NO_FATAL_FAILURE(playWithoutEnding(g, {"f3g1"}));

    // positions from before loading do not count
    ASSERT_TRUE(g.loadFEN(fen));
    ASSERT_NO_FATAL_FAILURE(playWithoutEnding(g,
        {"f3g1", "f6g8", "g1f3", "g8f6", "f3g1", "f6g8", "g1f3"}));

    // the loaded position does
    ASSERT_TRUE(g.makeMove("g8f6"));
    EXPECT_EQ(g.status(), ChessGame::Status::Draw);
}

TEST(ChessGame, threefoldRepetitionInvalidFENTest)
{
    ChessGame g;
    ASSERT_NO_FATAL_FAILURE(playWithoutEnding(g,
        {"g1f3", "g8f6", "f3g1", "f6g8", "g1f3", "g8f6", "f3g1"}));

    // the position and its history are unchanged
    ASSERT_FALSE(g.loadFEN("invalid"));
    ASSERT_TRUE(g.makeMove("f6g8"));
    EXPECT_EQ(g.status(), ChessGame::Status::Draw);
}
