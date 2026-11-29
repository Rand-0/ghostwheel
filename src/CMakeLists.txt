add_library(chess_core 
    core/as_bytes.hpp 
    core/chess.cpp 
    core/chess.hpp
    other/config.hpp
    other/MurmurHash3.h
    other/MurmurHash3.cpp)
target_include_directories(chess_core PUBLIC core other)

add_library(chess_engine
    engine/engine.hpp
    engine/engine.cpp)
target_include_directories(chess_engine PUBLIC engine)
target_link_libraries(chess_engine PUBLIC chess_core)

find_package(Qt5 REQUIRED COMPONENTS Core Quick Svg Widgets)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
add_executable(ghostwheel
    gui/main.cpp 
    gui/chessgui.hpp 
    gui/chessgui.cpp 
    gui/engineworker.hpp
    gui/engineworker.cpp
    gui/gamecontroller.hpp
    gui/gamecontroller.cpp
    gui/qml.qrc)
target_include_directories(ghostwheel PUBLIC gui)
target_link_libraries(ghostwheel PUBLIC chess_core chess_engine Qt5::Core Qt5::Quick Qt5::Svg Qt5::Widgets)
