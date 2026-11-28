#include <iostream>
#include <future>
#include <mutex>
#include <exception>
#include "chess.hpp"

struct perft_result_t
{
    size_t 
            nodes,
            captures,
            en_passant,
            castles,
            promotions;
    
    perft_result_t& operator+=(const perft_result_t& rhs)
    {
        nodes += rhs.nodes;
        captures += rhs.captures;
        en_passant += rhs.en_passant;
        castles += rhs.castles;
        promotions += rhs.promotions;
        return *this;
    }

    bool operator==(const perft_result_t& rhs)
    {
        return  nodes == rhs.nodes && captures == rhs.captures &&
                en_passant == rhs.en_passant && castles == rhs.castles &&
                promotions == rhs.promotions;
    }

    bool operator!=(const perft_result_t& rhs)
    {
        return  !(*this == rhs);
    }
};

std::ostream& operator<<(std::ostream& ostr, const perft_result_t& r)
{
    ostr << r.nodes << ", " << r.captures << ", " << r.en_passant << ", ";
    return ostr << r.castles << ", " << r.promotions;
}

perft_result_t perft(const ChessGame& state, int depth)
{
    if (depth == 0)
    {
        return {1};
    }
    
    perft_result_t result{};
        
    if (depth == 1)
    {
        result.nodes = state.possibleMoves().size();
        
        for (auto mov : state.possibleMoves())
        {
            result.captures += mov.capture;
            result.en_passant += mov.en_passant;
            result.castles += mov.castling;
            result.promotions += mov.promotion;
        }
        
        return result;
    }
    
    for (size_t i = 0; i < state.possibleMoves().size(); ++i)
    {
        ChessGame state_copy = state;
        state_copy.makeMove(i);
        result += perft(state_copy, depth - 1);
    }
    
    return result;
}

using hrc = std::chrono::high_resolution_clock;

bool runTest(const std::string& fen, int max_depth, perft_result_t expected_result)
{
    ChessGame state;
    if (!state.loadFEN(fen))
    {
        throw std::invalid_argument("Invalid FEN position");
    }
    auto result = perft(state, max_depth);
    if (result != expected_result)
    {
        std::cout << "Test failed for position: " << std::endl;
        std::cout << fen << std::endl;
        std::cout << "Result: " << result << std::endl;
        std::cout << "Expected: " << expected_result << std::endl;
        return false;
    }
    return true;
}

bool runTest(int max_depth, perft_result_t expected_result)
{
    ChessGame state;
    auto result = perft(state, max_depth);
    if (result != expected_result)
    {
        std::cout << "Test failed for starting position" << std::endl;
        std::cout << "Result: " << result << std::endl;
        std::cout << "Expected: " << expected_result << std::endl;
        return false;
    }
    return true;
}

bool runTest(const std::string& fen, int max_depth, size_t expected_result)
{
    ChessGame state;
    if (!state.loadFEN(fen))
    {
        throw std::invalid_argument("Invalid FEN position");
    }
    size_t result = perft(state, max_depth).nodes;
    if (result != expected_result)
    {
        std::cout << "Test failed for starting position:" << std::endl;
        std::cout << fen << std::endl;
        std::cout << "Result: " << result << std::endl;
        std::cout << "Expected: " << expected_result << std::endl;
        return false;
    }
    return true;
}

int main()
{
    bool r = true;

    // expected results from chessprogramming.org/Perft_Results

    // starting position
    r &= runTest(1, {20, 0, 0, 0, 0});
    r &= runTest(2, {400, 0, 0, 0, 0});
    r &= runTest(3, {8902, 34, 0, 0, 0});
    r &= runTest(4, {197281, 1576, 0, 0, 0});
    r &= runTest(5, {4865609, 82719, 258, 0, 0});

    // 2. position
    // 'Kiwipete'
    std::string p2 = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 0";
    r &= runTest(p2, 1, {48, 8, 0, 2, 0});
    r &= runTest(p2, 2, {2039, 351, 1, 91, 0});
    r &= runTest(p2, 3, {97862, 17102, 45, 3162, 0});
    r &= runTest(p2, 4, {4085603, 757163, 1929, 128013, 15172});
    r &= runTest(p2, 5, {193690690, 35043416, 73365, 4993637, 8392});
    //r &= runTest(p2, 6, {8031647685, 1558445089, 3577504, 184513607, 56627920});

    // 3. position
    std::string p3 = "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 0";
    r &= runTest(p3, 1, {14, 1, 0, 0, 0});
    r &= runTest(p3, 2, {191, 14, 0, 0, 0});
    r &= runTest(p3, 3, {2812, 209, 2, 0, 0});
    r &= runTest(p3, 4, {43238, 3348, 123, 0, 0});
    r &= runTest(p3, 5, {674624, 52051, 1165, 0, 0});
    //r &= runTest(p3, 6, {11030083, 940350, 33325, 0, 7552});

    // 4.
    // these two positions are mirrors of each other and should return the same results
    std::string p4a = "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1";
    std::string p4b = "r2q1rk1/pP1p2pp/Q4n2/bbp1p3/Np6/1B3NBn/pPPP1PPP/R3K2R b KQ - 0 1";
    r &= runTest(p4a, 1, {6, 0, 0, 0, 0});
    r &= runTest(p4a, 2, {264, 87, 0, 6, 48});
    r &= runTest(p4a, 3, {9467, 1021, 4, 0, 120});
    r &= runTest(p4a, 4, {422333, 131393, 0, 7795, 60032});
    r &= runTest(p4a, 5, {15833292, 2046173, 6512, 0, 329464});
    //r &= runTest(p4a, 6, {706045033, 210369132, 212, 10882006, 81102984});
    r &= runTest(p4b, 1, {6, 0, 0, 0, 0});
    r &= runTest(p4b, 2, {264, 87, 0, 6, 48});
    r &= runTest(p4b, 3, {9467, 1021, 4, 0, 120});
    r &= runTest(p4b, 4, {422333, 131393, 0, 7795, 60032});
    r &= runTest(p4b, 5, {15833292, 2046173, 6512, 0, 329464});
    //r &= runTest(p4b, 6, {706045033, 210369132, 212, 10882006, 81102984});

    // 5.
    std::string p5 = "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8";
    r &= runTest(p5, 1, 44);
    r &= runTest(p5, 2, 1486);
    r &= runTest(p5, 3, 62379);
    r &= runTest(p5, 4, 2103487);
    r &= runTest(p5, 5, 89941194);

    // 6.
    std::string p6 = "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10";
    r &= runTest(p6, 1, 46);
    r &= runTest(p6, 2, 2079);
    r &= runTest(p6, 3, 89890);
    r &= runTest(p6, 4, 3894594);
    r &= runTest(p6, 5, 164075551);

    return !r;
}
