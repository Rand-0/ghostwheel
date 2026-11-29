#include "engine.hpp"
#include "chess.hpp"
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

// Measures how strong and how fast the Engine is.
// Build in Release mode, otherwise the speed test is meaningless.

namespace
{
    // Fixed seeds and iteration counts make the accuracy test repeatable.
    constexpr unsigned ACCURACY_ITERATIONS[] = {10000, 50000};
    constexpr std::uint32_t ACCURACY_SEEDS[] = {1, 2, 3};

    constexpr unsigned SPEED_ITERATIONS = 10000;
    constexpr std::uint32_t SPEED_SEED = 1;

    struct AccuracyPosition
    {
        const char* fen;
        const char* best_move; // UCI notation
    };

    // In each position the best move is the only one giving the fastest mate.
    constexpr AccuracyPosition ACCURACY_POSITIONS[] = {
        {"1k5r/pP3ppp/3p2b1/1BN1n3/1Q2P3/P1B5/KP3P1P/7q w - - 1 1", "c5a6"},
        {"3r4/pR2N3/2pkb3/5p2/8/2B5/qP3PPP/4R1K1 w - - 1 1", "c3e5"},
        {"Q4R2/3kr3/1q3n1p/2p1p1p1/1p1bP1P1/1B1P3P/2PBK3/8 w - - 1 1", "a8c8"},
        {"r2qk2r/pb4pp/1n2Pb2/2B2Q2/p1p5/2P5/2B2PPP/RN2R1K1 w - - 1 1", "f5g6"},
        {"6k1/5p2/1p5p/p4Np1/5q2/Q6P/PPr5/3R3K w - - 1 1", "a3f8"},
        {"r1b2k1r/ppp1bppp/8/1B1Q4/5q2/2P5/PPP2PPP/R3R1K1 w - - 1 1", "d5d8"},
        {"r3k2r/ppp2Npp/1b5n/4p2b/2B1P2q/BQP2P2/P5PP/RN5K w kq - 1 1", "c4b5"},
        {"2r5/2p2k1p/pqp1RB2/2r5/PbQ2N2/1P3PP1/2P3P1/4R2K w - - 1 1", "e6e7"},
        {"rnb1kb1r/pp3ppp/2p5/4q3/4n3/3Q4/PPPB1PPP/2KR1BNR w - - 0 1", "d3d8"},
        {"8/p3q2k/1p2p1p1/r2bQ3/3P2R1/8/6P1/5R1K w - - 0 1", "f1f7"},
        {"3r1rk1/2qP1p2/p2R2pp/6b1/6P1/2pQR2P/P1B2P2/6K1 w - - 1 1", "d6g6"},
        {"4rrk1/pppb4/7p/3P2pq/3Q4/2P3P1/PP3nKP/R3RNN1 b - - 0 1", "d7h3"},
        {"r2n1rk1/1ppb2pp/1p1p4/3Ppq1n/2B3P1/2P4P/PP1N1P1K/R2Q1RN1 b - - 0 1", "f5f2"},
        {"r1b1r1kq/pppnpp1p/1n4pB/8/4N2P/1BP5/PP1PQPP1/R3K2R w KQ - 0 1", "b3f7"},
        {"5B2/6P1/1p6/8/1N6/kP6/2K5/8 w - - 0 1", "g7g8n"},
    };

    constexpr const char* SPEED_POSITIONS[] = {
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        "r2qk2r/pb4pp/1n2Pb2/2B2Q2/p1p5/2P5/2B2PPP/RN2R1K1 w - - 1 1",
        "1k1r4/p1p5/1p6/8/8/7P/5PP1/4R1K1 w - - 0 1",
    };

    ChessGame fromFEN(const std::string& fen)
    {
        ChessGame game;
        if (!game.loadFEN(fen))
        {
            throw std::invalid_argument("Invalid FEN: " + fen);
        }
        return game;
    }

    // Checks all positions before the first search, as searching takes minutes.
    void checkPositions()
    {
        for (const AccuracyPosition& position : ACCURACY_POSITIONS)
        {
            ChessGame game = fromFEN(position.fen);
            if (!game.makeMove(std::string(position.best_move)))
            {
                throw std::invalid_argument(
                    std::string("Invalid move: ") + position.best_move + " in " + position.fen);
            }
        }

        for (const char* fen : SPEED_POSITIONS)
        {
            // the engine would play the mate without searching
            Engine engine(SPEED_SEED);
            engine.loadGame(fromFEN(fen));
            if (engine.checkmateInOne() != -1)
            {
                throw std::invalid_argument(std::string("Mate in one in speed test: ") + fen);
            }
        }
    }

    void accuracyTest(unsigned iterations)
    {
        std::cout << "Accuracy test: " << iterations << " iterations, "
            << std::size(ACCURACY_SEEDS) << " seeds" << std::endl << std::endl;

        unsigned searches = 0, hits = 0;

        for (const AccuracyPosition& position : ACCURACY_POSITIONS)
        {
            const ChessGame game = fromFEN(position.fen);
            const char* separator = "";

            for (std::uint32_t seed : ACCURACY_SEEDS)
            {
                Engine engine(seed);
                engine.loadGame(game);

                const int move_index = engine.calcNextMoveIterations(iterations);
                const std::string move = ChessGame::asUCI(game.possibleMoves().at(move_index));

                ++searches;
                hits += move == position.best_move;
                std::cout << separator << move << std::flush;
                separator = " ";
            }

            std::cout << ", should be " << position.best_move << std::endl;
        }

        std::cout << "Algorithm made the best move in " << hits << " out of "
            << searches << " searches." << std::endl;
        std::cout << "Total accuracy: " << static_cast<double>(hits) / searches
            << std::endl << std::endl;
    }

    void speedTest()
    {
        using namespace std::chrono;

        std::cout << "Speed test: " << SPEED_ITERATIONS << " iterations" << std::endl << std::endl;

        std::size_t nodes = 0;
        duration<double> time(0);

        for (const char* fen : SPEED_POSITIONS)
        {
            Engine engine(SPEED_SEED);
            engine.loadGame(fromFEN(fen));

            const auto start = steady_clock::now();
            engine.calcNextMoveIterations(SPEED_ITERATIONS);
            time += steady_clock::now() - start;

            nodes += engine.treeSize();
        }

        const std::size_t positions = std::size(SPEED_POSITIONS);
        const std::size_t iterations = positions * SPEED_ITERATIONS;

        std::cout << "The algorithm analyzed " << positions << " positions and completed "
            << iterations << " iterations in total on " << nodes << " different nodes." << std::endl;
        std::cout << "It equals to " << static_cast<std::size_t>(nodes / time.count())
            << " nodes and " << static_cast<std::size_t>(iterations / time.count())
            << " iterations per second." << std::endl;
        std::cout << "S/N Ratio: " << static_cast<double>(iterations) / nodes
            << " (Simulation per Node on average)" << std::endl;
    }
}

int main()
{
    try
    {
        std::cout << std::fixed << std::setprecision(2);
        checkPositions();

        for (unsigned iterations : ACCURACY_ITERATIONS)
        {
            accuracyTest(iterations);
        }

        speedTest();
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << std::endl;
        return 1;
    }
}
