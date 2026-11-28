cmake_minimum_required(VERSION 3.14)
project(ghostwheel LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS_ASAN "-fsanitize=address -O3")

add_subdirectory(src)
add_subdirectory(tests)
