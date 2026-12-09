# Chess with SFML and Stockfish
A Windows desktop chess game written in C++20 with an SFML 3 interface. Play against another person on the same board or take White against Stockfish. The application handles move validation and game state in both modes.

## Gameplay

Choose a game mode from the start menu, then click a piece and its destination square. In computer mode, Stockfish plays Black and responds automatically after each legal move.

The game supports castling, en passant, and pawn promotion. The graphical interface currently promotes pawns to queens automatically. The game rejects moves that leave the player’s king in check and detects checkmate and stalemate.

## How it works

The code uses C++20 modules to separate the board, game rules, graphical interface, and engine integration. After each accepted move, the game records the move and any promotion in the game history.

Stockfish runs as a separate process. A C++ worker thread sends the current position through Windows pipes using the Universal Chess Interface (UCI) and waits for the engine’s bestmove response. The GUI thread continues handling input and drawing the board. When a reply arrives, the game validates it using the same rules as a human move. [Engine implementation](Engine.cpp) · [Game rules](Game.cpp) · [Graphical interface](gui/Gui.cpp)

## Build and run

The project uses Windows, CMake 3.28 or newer, Ninja, SFML 3, and a compiler with C++20 module support. The commands below assume an MSYS2 UCRT64 installation at C:/msys64 with GCC and SFML installed.

From the project root, run:
```powershell
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DSFML_DIR=C:/msys64/ucrt64/lib/cmake/SFML
cmake --build build
.\build\chess.exe
```

Launch the executable from the project root so it can find the board and piece textures in gui/assets/.

### Enable computer mode

Download Stockfish for Windows, extract the executable, and place it at stockfish/stockfish-windows-x86-64-universal.exe relative to the project root. Local two-player mode works without the engine. [Download Stockfish for Windows](https://stockfishchess.org/download/)
