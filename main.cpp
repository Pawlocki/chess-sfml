#include <iostream>
#include <string>
#include <optional>

import chess.board;
import chess.pieces;
import chess.game_state;
import chess.terminal;
import chess.game;

int main() {
    Game game;

    Terminal::print_board(game.get_board());
    Terminal::print_tutorial();
    while (true) {
        const std::optional<std::string> user_input = Terminal::read_move_input();

        if (!user_input) {
            break;
        }

        std::optional<Move> user_move = Terminal::convert_user_input(*user_input);

        if (!user_move) {
            Terminal::print_invalid_input();
            Terminal::print_board(game.get_board());
            continue;
        }

        if (!game.try_move(*user_move)) {
            Terminal::print_illegal_move();
            continue;
        }

        Terminal::print_board(game.get_board());
    }
}