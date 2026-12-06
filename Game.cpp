module;
#include <cstdlib>
#include <optional>
#include <span>
#include <vector>

module chess.game;

import chess.board;
import chess.game_state;
import chess.pieces;

Game::Game() = default;

bool Game::is_attacked_at_offsets(const Square &target_square, std::span<const Square> offsets,
                                  const Color &defending_color, PieceType attacker_type,
                                  const Board &board) const {
    for (Square offset : offsets) {
        Square current = target_square;
        current.column += offset.column;
        current.row += offset.row;

        if (current.column > 7 || current.column < 0 || current.row > 7 || current.row < 0) {
            continue;
        }

        const Piece *current_piece = board.piece_at(current);

        if (current_piece != nullptr && (current_piece->get_type() == attacker_type &&
                                         current_piece->get_color() != defending_color)) {
            return true;
        }
    }

    return false;
}

bool Game::is_attacked_along_rays(const Square &target_square, const Color &defending_color,
                                  const Board &board) const {
    constexpr Square ray_directions[8] = {{1, 0}, {-1, 0}, {0, 1},  {0, -1},
                                          {1, 1}, {1, -1}, {-1, 1}, {-1, -1}};

    for (int i = 0; i < 8; i++) {
        Square current = target_square;
        current.column += ray_directions[i].column;
        current.row += ray_directions[i].row;

        while (current.column > -1 && current.column < 8 && current.row > -1 && current.row < 8) {
            const Piece *possible_attacker = board.piece_at(current);

            if (possible_attacker != nullptr) {
                if (ray_directions[i].column == 0 || ray_directions[i].row == 0) {
                    if ((possible_attacker->get_type() == PieceType::Queen ||
                         possible_attacker->get_type() == PieceType::Rook) &&
                        possible_attacker->get_color() != defending_color) {
                        return true;
                    }
                } else {
                    if ((possible_attacker->get_type() == PieceType::Queen ||
                         possible_attacker->get_type() == PieceType::Bishop) &&
                        possible_attacker->get_color() != defending_color) {
                        return true;
                    }
                }
                break;
            }

            current.column += ray_directions[i].column;
            current.row += ray_directions[i].row;
        }
    }
    return false;
}

bool Game::is_square_attacked_by_opponent(const Square &target_square, const Color &defending_color,
                                          const Board &board) const {
    constexpr Square black_pawn_offsets[2] = {{1, -1}, {1, 1}};
    constexpr Square white_pawn_offsets[2] = {{-1, -1}, {-1, 1}};
    constexpr Square knight_offsets[8] = {{-2, 1}, {-2, -1}, {2, 1}, {2, -1},
                                          {1, -2}, {-1, -2}, {1, 2}, {-1, 2}};
    constexpr Square king_offsets[8] = {{1, 1},  {1, 0},   {1, -1}, {-1, 1},
                                        {-1, 0}, {-1, -1}, {0, 1},  {0, -1}};

    const std::span<const Square> pawn_offsets =
        defending_color == Color::Black ? white_pawn_offsets : black_pawn_offsets;

    if (is_attacked_at_offsets(target_square, pawn_offsets, defending_color, PieceType::Pawn,
                               board)) {
        return true;
    }

    if (is_attacked_at_offsets(target_square, knight_offsets, defending_color, PieceType::Knight,
                               board)) {
        return true;
    }

    if (is_attacked_at_offsets(target_square, king_offsets, defending_color, PieceType::King,
                               board)) {
        return true;
    }

    if (is_attacked_along_rays(target_square, defending_color, board)) {
        return true;
    }

    return false;
}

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

bool Game::is_rook_move_valid(const Move &move) const {
    const int row_diff = move.to.row - move.from.row;
    const int col_diff = move.to.column - move.from.column;

    if ((row_diff == 0 && col_diff == 0) || (row_diff != 0 && col_diff != 0)) {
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

    const Piece *rook = board.piece_at(move.from);
    const Piece *target_piece = board.piece_at(move.to);

    return target_piece == nullptr || target_piece->get_color() != rook->get_color();
}

bool Game::is_bishop_move_valid(const Move &move) const {
    const int row_diff = move.to.row - move.from.row;
    const int col_diff = move.to.column - move.from.column;

    if ((std::abs(row_diff) != std::abs(col_diff))) {
        return false;
    }

    const int row_direction = (move.to.row > move.from.row) ? 1 : -1;
    const int col_direction = (move.to.column > move.from.column) ? 1 : -1;

    Square current = move.from;

    for (int i = 1; i < std::abs(row_diff); i++) {
        current.row += row_direction;
        current.column += col_direction;

        if (board.piece_at(current) != nullptr) {
            return false;
        }
    }

    const Piece *target_piece = board.piece_at(move.to);
    const Piece *bishop = board.piece_at(move.from);

    if (target_piece != nullptr && target_piece->get_color() == bishop->get_color()) {
        return false;
    }

    return true;
}

bool Game::is_knight_move_valid(const Move &move) const {
    const int row_diff = move.to.row - move.from.row;
    const int col_diff = move.to.column - move.from.column;

    const Piece *target_piece = board.piece_at(move.to);
    const Piece *knight = board.piece_at(move.from);

    if ((std::abs(row_diff) == 2 && std::abs(col_diff) == 1) ||
        (std::abs(row_diff) == 1 && std::abs(col_diff) == 2)) {
        return (target_piece == nullptr || knight->get_color() != target_piece->get_color());
    }

    return false;
}

bool Game::is_queen_move_valid(const Move &move) const {
    const int row_diff = move.to.row - move.from.row;
    const int col_diff = move.to.column - move.from.column;

    if (std::abs(row_diff) == std::abs(col_diff)) {
        return is_bishop_move_valid(move);
    } else if ((row_diff == 0 && col_diff != 0) || (row_diff != 0 && col_diff == 0)) {
        return is_rook_move_valid(move);
    } else {
        return false;
    }
}

bool Game::is_king_move_valid(const Move &move) const {
    const int row_diff = move.to.row - move.from.row;
    const int col_diff = move.to.column - move.from.column;

    if (std::abs(row_diff) > 1 || std::abs(col_diff) > 1) {
        return false;
    }

    const Piece *target_piece = board.piece_at(move.to);
    const Piece *king = board.piece_at(move.from);

    if (target_piece != nullptr && king->get_color() == target_piece->get_color()) {
        return false;
    }

    return true;
}

bool Game::try_move(Move move) {
    if (move.from.row > 7 || move.from.row < 0 || move.from.column > 7 || move.from.column < 0 ||
        move.to.column > 7 || move.to.column < 0 || move.to.row > 7 || move.to.row < 0) {
        return false;
    }

    const Piece *moving_piece = board.piece_at(move.from);
    const Piece *piece_at_destination = board.piece_at(move.to);

    if (moving_piece == nullptr) {
        return false;
    }

    if (moving_piece->get_color() != game_state.get_side_to_move()) {
        return false;
    }

    if (piece_at_destination != nullptr) {
        if (moving_piece->get_color() == piece_at_destination->get_color() ||
            piece_at_destination->get_type() == PieceType::King) {
            return false;
        }
    }

    bool is_piece_move_valid = false;

    switch (moving_piece->get_type()) {
    case PieceType::Rook:
        if (is_rook_move_valid(move)) {
            is_piece_move_valid = true;
        };
        break;
    case PieceType::Knight:
        if (is_knight_move_valid(move)) {
            is_piece_move_valid = true;
        };
        break;
    case PieceType::Bishop:
        if (is_bishop_move_valid(move)) {
            is_piece_move_valid = true;
        };
        break;
    case PieceType::King:
        if (is_king_move_valid(move)) {
            is_piece_move_valid = true;
        };
        break;
    case PieceType::Queen:
        if (is_queen_move_valid(move)) {
            is_piece_move_valid = true;
        };
        break;
    case PieceType::Pawn:
        if (is_pawn_move_valid(move)) {
            is_piece_move_valid = true;
        };
    }

    if (is_piece_move_valid) {
        Board temp_board = board;
        temp_board.move_piece(move);

        for (int i = 0; i < 8; i++) {
            for (int j = 0; j < 8; j++) {
                Square current_square{i, j};
                const Piece *current_piece = temp_board.piece_at(current_square);

                if (current_piece == nullptr) {
                    continue;
                }

                const Color current_piece_color = current_piece->get_color();

                if (current_piece->get_type() == PieceType::King &&
                    current_piece_color == moving_piece->get_color()) {

                    if (!is_square_attacked_by_opponent(current_square, current_piece_color,
                                                        temp_board)) {
                        board.move_piece(move);
                        game_state.move_has_been_made();
                        return true;
                    } else {
                        return false;
                    }
                }
            }
        }
    }
    return false;
}

const Board& Game::get_board() const
{
    return board;
}

