module;
#include <cstddef>
#include <iostream>
#include <optional>
#include <string>

module chess.terminal;

import chess.board;
import chess.game_state;

void Terminal::print_board(const Board &board) {
    constexpr char white_symbols[] = "RNBKQP";
    constexpr char black_symbols[] = "rnbkqp";
    constexpr char files[] = "    a   b   c   d   e   f   g   h\n";
    constexpr char border[] = "  +---+---+---+---+---+---+---+---+\n";

    std::cout << files << border;

    for (int row = 7; row >= 0; --row) {
        const int rank = row + 1;
        std::cout << rank << " |";

        for (int column = 0; column < 8; ++column) {
            const auto *piece = board.piece_at(Square{row, column});
            char symbol = '.';

            if (piece != nullptr) {
                const auto &symbols =
                    piece->get_color() == Color::White ? white_symbols : black_symbols;

                symbol = symbols[static_cast<int>(piece->get_type())];
            }

            std::cout << ' ' << symbol << " |";
        }

        std::cout << ' ' << rank << '\n' << border;
    }

    std::cout << files;
}

void Terminal::print_current_move_instructions() {}

std::optional<Move> Terminal::convert_user_input(const std::string &user_input) {
    if (user_input.size() != 5 || user_input[2] != ' ' ||
        (user_input[0] < 'a' || user_input[0] > 'h') ||
        (user_input[1] < '1' || user_input[1] > '8') ||
        (user_input[3] < 'a' || user_input[3] > 'h') ||
        (user_input[4] < '1' || user_input[4] > '8')) {
        return std::nullopt;
    }

    Square starting_square{user_input[1] - '1', user_input[0] - 'a'};
    Square target_square{user_input[4] - '1', user_input[3] - 'a'};

    return Move(starting_square, target_square);
}