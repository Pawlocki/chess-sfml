cmake_minimum_required(VERSION 3.28)
project(Chess LANGUAGES CXX)

add_executable(chess main.cpp Board.cpp Game_state.cpp Pieces.cpp Terminal.cpp Game.cpp)

set_target_properties(chess PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)

target_sources(chess PRIVATE
    FILE_SET CXX_MODULES FILES
        Board.cppm
        Game_state.cppm
        Pieces.cppm
        Terminal.cppm
        Game.cppm
)