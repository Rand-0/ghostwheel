include(CTest)
if (BUILD_TESTING)
    find_package(GTest REQUIRED)
    add_executable(run_tests
        chess.cpp as_bytes.cpp engine.cpp)
    add_custom_command(
            TARGET run_tests POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/MCTS_tests.txt ${CMAKE_CURRENT_BINARY_DIR}
            COMMENT "Copying 'MCTS_tests.txt to build directory"
    )
    target_link_libraries(run_tests PRIVATE chess_core chess_engine GTest::gtest_main)
    gtest_discover_tests(run_tests)
endif()

add_executable(engine_test engine_test.cpp)
target_link_libraries(engine_test PRIVATE chess_core chess_engine)