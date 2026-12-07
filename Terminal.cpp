module;
#include <iostream>
#include <optional>
#include <string>

module chess.terminal;

import chess.board;
import chess.game_state;
import chess.pieces;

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

std::optional<std::string> Terminal::read_move_input() {
    std::cout << "Enter your move (e.g. e2 e4): ";

    std::string input;
    if (std::getline(std::cin, input)) {
        return input;
    }

    return std::nullopt;
}

void Terminal::print_invalid_input() {
    std::cout << "Invalid format. Enter two squares separated by a space, e.g. e2 e4.\n";
}

void Terminal::print_illegal_move() { std::cout << "That move is illegal in this position.\n"; }

void Terminal::print_tutorial() {
    std::cout << "White moves first. Uppercase letters represent White's pieces, "
                 "lowercase letters represent Black's pieces, and dots mark empty squares.\n"
                 "Files run from a to h, and ranks run from 1 to 8.\n"
                 "Enter the starting square followed by the destination square. "
                 "For example, e2 e4 moves White's pawn from e2 to e4.\n";
}

void Terminal::print_winner(Color winner) {
    std::cout << "Checkmate! " << (winner == Color::White ? "White" : "Black") << " wins.\n";
}

void Terminal::print_stalemate() { std::cout << "Stalemate! The game is a draw.\n"; }

std::optional<PieceType> Terminal::prompt_for_promotion_piece() {
    std::string input;

    while (true) {
        std::cout << "Choose a promotion piece (q = queen, r = rook, b = bishop, n = knight): ";

        if (!std::getline(std::cin, input)) {
            break;
        }

        if (input.size() == 1) {
            switch (input[0]) {
            case 'q':
                return PieceType::Queen;
            case 'r':
                return PieceType::Rook;
            case 'b':
                return PieceType::Bishop;
            case 'n':
                return PieceType::Knight;
            }
        }
    }

    return std::nullopt;
}