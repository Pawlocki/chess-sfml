module;
#include <cstdlib>
#include <optional>
#include <vector>

module chess.game;

import chess.board;
import chess.game_state;
import chess.pieces;

Game::Game() = default;

bool Game::is_pawn_move_valid(const Move &move) const {
    const int row_diff = move.to.row - move.from.row;
    const int col_diff = move.to.column - move.from.column;

    const Piece *pawn = board.piece_at(move.from);
    const Piece *target_piece = board.piece_at(move.to);

    const bool is_white = pawn->get_color() == Color::White;

    const int direction = is_white ? 1 : -1;
    const int starting_row = is_white ? 1 : 6;

    if (row_diff == direction && col_diff == 0 && target_piece == nullptr) {
        return true;
    }

    if (row_diff == 2 * direction && col_diff == 0) {
        const Square middle(move.from.row + direction, move.from.column);

        return move.from.row == starting_row && board.piece_at(middle) == nullptr &&
               target_piece == nullptr;
    }

    if (target_piece != nullptr) {
        if (target_piece->get_color() != pawn->get_color() && row_diff == direction &&
            std::abs(col_diff) == 1) {
            return true;
        }
    }

    return false;
}

bool Game::is_rook_move_valid(Move move) const {
    const int row_diff = move.to.row - move.from.row;
    const int col_diff = move.to.column - move.from.column;

    if ((row_diff == 0 && col_diff == 0) ||
        (row_diff != 0 && col_diff != 0)) {
        return false;
    }

    const int distance = std::abs(row_diff) + std::abs(col_diff);
    const int row_step = row_diff / distance;
    const int col_step = col_diff / distance;

    Square current = move.from;

    for (int step = 1; step < distance; ++step) {
        current.row += row_step;
        current.column += col_step;

        if (board.piece_at(current) != nullptr) {
            return false;
        }
    }

    const Piece* rook = board.piece_at(move.from);
    const Piece* target_piece = board.piece_at(move.to);

    return target_piece == nullptr ||
           target_piece->get_color() != rook->get_color();
}

bool Game::is_move_valid(Move move) {
    const Piece *moving_piece = board.piece_at(move.from);

    if (moving_piece == nullptr) {
        return false;
    }

    if (moving_piece->get_color() != game_state.get_side_to_move()) {
        return false;
    }
}
