#include <gtest/gtest.h>
#include <filesystem>

void accuracyTest(bool, short);

TEST(MonteCarloTreeSearch, NoCrashTest)
{
    const std::string data_file = "MCTS_tests.txt";

    if (!std::filesystem::exists(data_file))
    {
        GTEST_SKIP() << "could not find '" << data_file << "', skipping test...";
        return;
    }

    accuracyTest(true, 10);
}
