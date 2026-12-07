#include <iostream>
#include <optional>
#include <string>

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

        std::optional<PieceType> promotion;

        if (game.requires_promotion(*user_move)) {
            promotion = Terminal::prompt_for_promotion_piece();
            if (!promotion) {
                break;
            }
        }

        if (!game.try_move(*user_move, promotion)) {
            Terminal::print_illegal_move();
            continue;
        }

        Terminal::print_board(game.get_board());

        const GameStatus status = game.get_status();

        if (status == GameStatus::Checkmate) {
            const Color winner =
                game.get_side_to_move() == Color::White ? Color::Black : Color::White;

            Terminal::print_winner(winner);
            break;
        }

        if (status == GameStatus::Stalemate) {
            Terminal::print_stalemate();
            break;
        }
    }
}