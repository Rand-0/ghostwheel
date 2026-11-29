include(CTest)
if (BUILD_TESTING)
    find_package(GTest REQUIRED)
    add_executable(run_tests
        chess.cpp as_bytes.cpp engine.cpp)
    target_link_libraries(run_tests PRIVATE chess_core chess_engine GTest::gtest_main)
    gtest_discover_tests(run_tests)
endif()

add_executable(engine_test engine_test.cpp)
target_link_libraries(engine_test PRIVATE chess_core chess_engine)

add_executable(engine_benchmark benchmark.cpp)
target_link_libraries(engine_benchmark PRIVATE chess_core chess_engine)
