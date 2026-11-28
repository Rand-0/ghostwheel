#include <iostream>
#include <random>
#include <chrono>
#include "chess.hpp"
#include "config.hpp"


int main()
{
    using hrc = std::chrono::high_resolution_clock;

    std::mt19937_64 rng(std::random_device{}());
    const int SECS = 10; // how long should the simulation be
    const int MOVE_LIMIT = 500; // longer games will be skipped

    size_t n_moves = 0;
    size_t cnt[4] = {};
    int max_length = 0;
    ChessGame longest_game;
    auto beg = hrc::now();
    while (hrc::now() - beg <= std::chrono::seconds(SECS))
    {
        ChessGame game;
        int i;
        
        for (i = 0; !game.ended() && i < MOVE_LIMIT; ++i)
        {
            int move_id = rng() % game.possibleMoves().size();
            
#ifdef MOVE_HISTORY
            try
            {
                game.makeMove(move_id);
            }
            catch (std::exception& e)
            {
                cout << e.what() << endl;
                cout << "Move history:" << endl;
                
                for (int m : game.moveHistory_)
                {
                    cout << m << endl;
                }
                
                cout << "(" << move_id << ")" << endl;
                throw e;
            }
#else
            game.makeMove(move_id);
#endif // MOVE_HISTORY
            ++n_moves;
        }
        
        if (i > max_length)
        {
            max_length = i;
            longest_game = game;
        }
        
        ++cnt[(int)game.status()];
    }
    
    std::cout << SECS << " seconds" << std::endl;
    std::cout << "average speed: " << n_moves / SECS << " moves/s" << std::endl;
    std::cout << "skipped " << cnt[0] << " too long simulations" << std::endl;
    std::cout << cnt[1] + cnt[2] + cnt[3] << " won games:" << std::endl;
    std::cout << "draw  white  black" << std::endl;
    
    for (int i = 1; i < 4; ++i)
    {
        std::cout << cnt[i] << ' ';
    }
    std::cout << std::endl;
    std::cout << "longest game length: " << max_length << " moves" << std::endl;
    std::cout << "last position:" << std::endl;
    longest_game.writeToStdout();
}
