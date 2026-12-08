module;
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

export module chess.engine;

import chess.game;

export std::string to_uci_move(const PlayedMove &);
export std::string build_uci_position(const std::vector<PlayedMove> &);
export void test_stockfish(const std::wstring &exe_path);