module;
#include <optional>
#include <string>

export module chess.terminal;

import chess.board;

export namespace Terminal {
void print_board(const Board &board);
std::optional<Move> convert_user_input(const std::string &);
std::optional<std::string> read_move_input();

void print_invalid_input();
void print_illegal_move();
void print_tutorial();
void print_winner();
};