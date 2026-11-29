#include "engine.hpp"
#include "chess.hpp"
#include <gtest/gtest.h>
#include <chrono>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

// Tests of the Engine as a whole
// Chess rules are assumed to be correct - they are covered by chess.cpp.

namespace
{
    // Each test of move choice has to pass for all of these, and uses several
    // times more iterations than it needs, so that it does not depend on luck.
    constexpr std::uint32_t SEEDS[] = {1, 2, 3};

    ChessGame fromFEN(const std::string& fen)
    {
        ChessGame game;
        if (!game.loadFEN(fen))
        {
            throw std::invalid_argument("Invalid FEN: " + fen);
        }
        return game;
    }

    // Returns the position reached by playing the given moves (UCI notation).
    ChessGame afterMoves(ChessGame game, const std::vector<std::string>& moves)
    {
        for (const std::string& move : moves)
        {
            if (!game.makeMove(move))
            {
                throw std::invalid_argument("Invalid move: " + move);
            }
        }
        return game;
    }

    ChessGame afterMove(ChessGame game, unsigned move_index)
    {
        game.makeMove(move_index);
        return game;
    }

    bool isLegal(const ChessGame& game, int move_index)
    {
        return move_index >= 0 &&
            move_index < static_cast<int>(game.possibleMoves().size());
    }

    bool isCheckmate(const ChessGame& game)
    {
        return game.status() == ChessGame::Status::WhiteWon ||
            game.status() == ChessGame::Status::BlackWon;
    }

    bool hasMateInOne(const ChessGame& game)
    {
        for (unsigned i = 0; i < game.possibleMoves().size(); ++i)
        {
            if (isCheckmate(afterMove(game, i)))
            {
                return true;
            }
        }
        return false;
    }

    // True if the side to move gets mated by the next move whatever it plays.
    bool everyReplyAllowsMate(const ChessGame& game)
    {
        for (unsigned i = 0; i < game.possibleMoves().size(); ++i)
        {
            if (!hasMateInOne(afterMove(game, i)))
            {
                return false;
            }
        }
        return !game.ended();
    }

    // Checks that each move stored for the given position leads to the position
    // which its child node stands for.
    void expectMovesMatchChildren(const Engine& engine, const ChessGame& game)
    {
        const Engine::Node* node = engine.findNode(game.hash());
        ASSERT_NE(node, nullptr);
        ASSERT_FALSE(node->kids.empty());

        for (const Engine::IDnMove& kid : node->kids)
        {
            ASSERT_TRUE(isLegal(game, kid.nMove));
            const ChessGame::Move& move = game.possibleMoves()[kid.nMove];
            EXPECT_TRUE(afterMove(game, kid.nMove).hash() == kid.pointer->ID)
                << "move from square " << int(move.src_square) << " to "
                << int(move.trg_square) << " is stored with a different child";
        }
    }
}

/// Search statistics

TEST(Engine, rootVisitsEqualIterationsTest)
{
    for (unsigned iterations : {1u, 100u, 1000u})
    {
        SCOPED_TRACE(iterations);
        const ChessGame game;
        Engine engine(1);

        engine.calcNextMoveIterations(iterations);

        const Engine::Node* root = engine.findNode(game.hash());
        ASSERT_NE(root, nullptr);
        EXPECT_EQ(root->denominator, iterations);
    }
}

TEST(Engine, sameSeedRepeatsSearchTest)
{
    const ChessGame game;
    Engine first(42), second(42);

    EXPECT_EQ(first.calcNextMoveIterations(1000), second.calcNextMoveIterations(1000));
    EXPECT_EQ(first.treeSize(), second.treeSize());

    const Engine::Node* first_root = first.findNode(game.hash());
    const Engine::Node* second_root = second.findNode(game.hash());
    ASSERT_NE(first_root, nullptr);
    ASSERT_NE(second_root, nullptr);
    EXPECT_EQ(first_root->denominator, second_root->denominator);
    EXPECT_EQ(first_root->numerator, second_root->numerator);
}

// Every visit of a mated position is a win (2 points) of the player who gave
// the mate.
TEST(Engine, checkmateScoresAsWinTest)
{
    for (const char* fen : {
        "7k/8/5K2/8/8/8/8/3Q4 w - - 0 1",
        "3q4/8/8/8/8/5k2/8/7K b - - 0 1"})
    {
        SCOPED_TRACE(fen);
        const ChessGame game = fromFEN(fen);
        Engine engine(1);
        engine.loadGame(game);

        engine.calcNextMoveIterations(5000);

        // all positions in which the second move gives mate
        unsigned visited_mates = 0;
        for (unsigned i = 0; i < game.possibleMoves().size(); ++i)
        {
            const ChessGame first = afterMove(game, i);
            for (unsigned j = 0; j < first.possibleMoves().size(); ++j)
            {
                const ChessGame reply = afterMove(first, j);
                for (unsigned k = 0; k < reply.possibleMoves().size(); ++k)
                {
                    const ChessGame second = afterMove(reply, k);
                    const Engine::Node* node = engine.findNode(second.hash());
                    if (isCheckmate(second) && node != nullptr)
                    {
                        visited_mates += node->denominator > 0;
                        EXPECT_EQ(node->numerator, 2 * node->denominator);
                    }
                }
            }
        }
        EXPECT_GT(visited_mates, 0u);
    }
}

// Every visit of a stalemated position is a draw (1 point).
TEST(Engine, stalemateScoresAsDrawTest)
{
    // promoting to a queen is a stalemate
    const ChessGame game = fromFEN("8/k1P5/2K5/8/8/8/8/8 w - - 0 1");
    Engine engine(1);
    engine.loadGame(game);

    engine.calcNextMoveIterations(1000);

    unsigned stalemates = 0;
    for (unsigned i = 0; i < game.possibleMoves().size(); ++i)
    {
        const ChessGame next = afterMove(game, i);
        if (next.status() != ChessGame::Status::Draw)
        {
            continue;
        }

        ++stalemates;
        const Engine::Node* node = engine.findNode(next.hash());
        ASSERT_NE(node, nullptr);
        EXPECT_GT(node->denominator, 0u);
        EXPECT_EQ(node->numerator, node->denominator);
    }
    EXPECT_GT(stalemates, 0u);
}

// Random games from a position in which only one side can win have to score
// in favour of that side.
TEST(Engine, randomGamesScoreForWinnerTest)
{
    for (const char* fen : {
        "4k3/8/8/8/8/8/8/QRR1K3 w - - 0 1",
        "qrr1k3/8/8/8/8/8/8/4K3 b - - 0 1"})
    {
        SCOPED_TRACE(fen);
        const ChessGame game = fromFEN(fen);
        Engine engine(1);
        engine.loadGame(game);

        engine.calcNextMoveIterations(1000);

        // The root counts points of the player who is not to move, so it would
        // get 1 per visit if all games were drawn. Many random games do end in
        // a draw - the measured result is 0.83 to 0.87.
        const Engine::Node* root = engine.findNode(game.hash());
        ASSERT_NE(root, nullptr);
        EXPECT_LT(root->numerator, root->denominator * 0.95);
    }
}

// Positions which differ only in which pawn can be captured en passant have
// different moves, so they must not share a node.
TEST(Engine, enPassantMovesMatchChildrenTest)
{
    const ChessGame captures_f6 = afterMoves(ChessGame(), {"e2e4", "d7d5", "e4e5", "f7f5"});
    const ChessGame captures_d6 = afterMoves(ChessGame(), {"e2e4", "f7f5", "e4e5", "d7d5"});
    Engine engine(1);

    engine.loadGame(captures_f6);
    engine.calcNextMoveIterations(200);
    engine.loadGame(captures_d6);
    engine.calcNextMoveIterations(200);

    // the first position is not checked, its node is allowed to be discarded
    expectMovesMatchChildren(engine, captures_d6);
}

/// Following the game

TEST(Engine, followsBothPlayersMovesTest)
{
    ChessGame game;
    Engine engine(1);

    const int own_move = engine.calcNextMoveIterations(100);
    ASSERT_TRUE(isLegal(game, own_move));
    game.makeMove(static_cast<unsigned>(own_move));

    game.makeMove(0u);
    engine.makeMove(0);

    const int next_move = engine.calcNextMoveIterations(1000);

    EXPECT_TRUE(isLegal(game, next_move));
    const Engine::Node* node = engine.findNode(game.hash());
    ASSERT_NE(node, nullptr);
    // visits from the first search may be either kept or discarded
    EXPECT_GE(node->denominator, 1000u);
}

/// Chosen moves

TEST(Engine, playsMateInOneTest)
{
    for (const char* fen : {
        "6k1/5ppp/8/8/8/8/5PPP/R5K1 w - - 0 1",
        "r5k1/5ppp/8/8/8/8/5PPP/6K1 b - - 0 1"})
    {
        SCOPED_TRACE(fen);
        const ChessGame game = fromFEN(fen);
        Engine engine(1);
        engine.loadGame(game);

        // too few iterations to find the mate by searching
        const int move = engine.calcNextMoveIterations(1);

        ASSERT_TRUE(isLegal(game, move));
        const ChessGame mated = afterMove(game, move);
        EXPECT_TRUE(isCheckmate(mated));
        // the engine has to make the move too, not only return it
        EXPECT_NE(engine.findNode(mated.hash()), nullptr);
    }
}

TEST(Engine, findsMateInTwoTest)
{
    for (const char* fen : {
        "7k/8/5K2/8/8/8/8/3Q4 w - - 0 1",
        "3q4/8/8/8/8/5k2/8/7K b - - 0 1"})
    {
        for (std::uint32_t seed : SEEDS)
        {
            SCOPED_TRACE(std::string(fen) + " seed " + std::to_string(seed));
            const ChessGame game = fromFEN(fen);
            Engine engine(seed);
            engine.loadGame(game);

            const int move = engine.calcNextMoveIterations(5000);

            ASSERT_TRUE(isLegal(game, move));
            EXPECT_TRUE(everyReplyAllowsMate(afterMove(game, move)));
        }
    }
}

TEST(Engine, underpromotesToAvoidStalemateTest)
{
    const ChessGame game = fromFEN("8/k1P5/2K5/8/8/8/8/8 w - - 0 1");

    for (std::uint32_t seed : SEEDS)
    {
        SCOPED_TRACE(seed);
        Engine engine(seed);
        engine.loadGame(game);

        const int move = engine.calcNextMoveIterations(1000);

        ASSERT_TRUE(isLegal(game, move));
        EXPECT_TRUE(game.possibleMoves()[move].promotion);
        EXPECT_EQ(game.possibleMoves()[move].promotion_piece, ChessGame::Piece::rook);
    }
}

TEST(Engine, doesNotAllowMateInOneTest)
{
    // the rook has to keep guarding the back rank instead of taking the pawn
    const ChessGame game = fromFEN("3r2k1/5ppp/8/p7/8/8/5PPP/R5K1 w - - 0 1");

    for (std::uint32_t seed : SEEDS)
    {
        SCOPED_TRACE(seed);
        Engine engine(seed);
        engine.loadGame(game);

        const int move = engine.calcNextMoveIterations(1000);

        ASSERT_TRUE(isLegal(game, move));
        EXPECT_FALSE(hasMateInOne(afterMove(game, move)));
    }
}

/// Threefold repetition

TEST(Engine, repeatsPositionToDrawLostGameTest)
{
    // moving the knight back to a1 is the third occurrence of the first position,
    // every other move leaves black with an overwhelming advantage
    const ChessGame game = afterMoves(
        fromFEN("qrr1k3/8/8/8/8/8/7K/N7 b - - 0 1"),
        {"e8e7", "a1b3", "e7e8", "b3a1", "e8e7", "a1b3", "e7e8"});

    for (std::uint32_t seed : SEEDS)
    {
        SCOPED_TRACE(seed);
        Engine engine(seed);
        engine.loadGame(game);

        const int move = engine.calcNextMoveIterations(5000);

        ASSERT_TRUE(isLegal(game, move));
        EXPECT_EQ(ChessGame::asUCI(game.possibleMoves()[move]), "b3a1");
    }
}

// Whether a position is a draw by repetition depends on the moves which led to
// it, but the node of its parent can be shared by many sequences of moves.
TEST(Engine, searchesPositionsCloseToRepetitionTest)
{
    const ChessGame game = afterMoves(
        fromFEN("k7/8/p7/8/8/P7/8/K7 w - - 0 1"),
        {"a1a2", "a8a7", "a2a1", "a7a8", "a1b1", "a8b8", "b1a1", "b8b7"});

    for (std::uint32_t seed : SEEDS)
    {
        SCOPED_TRACE(seed);
        Engine engine(seed);
        engine.loadGame(game);

        int move = -1;
        ASSERT_NO_THROW(move = engine.calcNextMoveIterations(20000));

        EXPECT_TRUE(isLegal(game, move));
        const Engine::Node* root = engine.findNode(game.hash());
        ASSERT_NE(root, nullptr);
        EXPECT_EQ(root->denominator, 20000u);
    }
}

TEST(Engine, gameDrawnByRepetitionThrowsTest)
{
    const ChessGame game = afterMoves(ChessGame(),
        {"g1f3", "g8f6", "f3g1", "f6g8", "g1f3", "g8f6", "f3g1", "f6g8"});
    ASSERT_EQ(game.status(), ChessGame::Status::Draw);
    Engine engine(1);
    engine.loadGame(game);

    EXPECT_THROW(engine.calcNextMoveIterations(100), std::logic_error);
}

/// Contracts of the calcNextMove functions

TEST(Engine, noSearchThrowsTest)
{
    const ChessGame game;
    Engine engine(1);

    EXPECT_THROW(engine.calcNextMoveIterations(0), std::invalid_argument);
    EXPECT_THROW(engine.calcNextMove(0), std::invalid_argument);

    // the game is unchanged and the engine can still be used
    EXPECT_TRUE(isLegal(game, engine.calcNextMoveIterations(100)));
    const Engine::Node* root = engine.findNode(game.hash());
    ASSERT_NE(root, nullptr);
    EXPECT_GE(root->denominator, 100u);
}

TEST(Engine, finishedGameThrowsTest)
{
    for (const char* fen : {
        "rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w KQkq - 1 3", // checkmate
        "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1"}) // stalemate
    {
        SCOPED_TRACE(fen);
        const ChessGame game = fromFEN(fen);
        ASSERT_TRUE(game.ended());
        Engine engine(1);
        engine.loadGame(game);

        EXPECT_THROW(engine.calcNextMoveIterations(100), std::logic_error);
    }
}

TEST(Engine, timedSearchTest)
{
    using namespace std::chrono;
    const ChessGame game;
    Engine engine(1);

    const auto start = steady_clock::now();
    const int move = engine.calcNextMove(1);
    const auto duration = steady_clock::now() - start;

    EXPECT_TRUE(isLegal(game, move));
    EXPECT_GE(duration, milliseconds(990)); // the engine uses a different clock
    EXPECT_LT(duration, seconds(5));
}
