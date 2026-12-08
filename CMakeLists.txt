cmake_minimum_required(VERSION 3.28)
project(Chess LANGUAGES CXX)

add_executable(chess main.cpp Board.cpp Game_state.cpp Pieces.cpp Terminal.cpp Game.cpp gui/Gui.cpp Engine.cpp)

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
        gui/Gui.cppm
        gui/BoardLayout.cppm
        gui/GameTextures.cppm
        Engine.cppm
)

find_package(SFML 3 CONFIG REQUIRED COMPONENTS Graphics)
target_link_libraries(chess PRIVATE SFML::Graphics)