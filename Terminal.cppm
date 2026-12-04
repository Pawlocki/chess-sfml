module;
#include <optional>
#include <string>

export module chess.terminal;

import chess.board;

export namespace Terminal {
void print_board(const Board &board);
void print_current_move_instructions();
void print_tutorial();
void print_winner();
std::optional<Move> convert_user_input(const std::string &);

};