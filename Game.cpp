module;
#include <cstdlib>
#include <optional>
#include <span>
#include <stdexcept>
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
    } else if (en_passant_target != std::nullopt && move.to.column == en_passant_target->column &&
               move.to.row == en_passant_target->row && row_diff == direction &&
               std::abs(col_diff) == 1) {
        return true;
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

bool Game::is_castle_valid(const Move &move) const {
    const Color color = board.piece_at(move.from)->get_color();
    const int starting_row = color == Color::White ? 0 : 7;

    if (move.from.row != starting_row || move.from.column != 4 || move.to.row != starting_row) {
        return false;
    }

    if (move.to.column != 6 && move.to.column != 2) {
        return false;
    }

    const bool kingside = move.to.column == 6;
    const CastlingRights rights = game_state.get_castling_rights(color);
    const bool has_castling_right = kingside ? rights.kingside : rights.queenside;

    if (!has_castling_right) {
        return false;
    }

    const int rook_column = kingside ? 7 : 0;
    const Piece *rook = board.piece_at(Square{starting_row, rook_column});

    if (rook == nullptr || rook->get_type() != PieceType::Rook || rook->get_color() != color) {
        return false;
    }

    const int direction = kingside ? 1 : -1;
    for (int column = move.from.column + direction; column != rook_column; column += direction) {
        if (board.piece_at(Square{starting_row, column}) != nullptr) {
            return false;
        }
    }

    if (is_square_attacked_by_opponent(move.from, color, board)) {
        return false;
    }

    const Square crossing_square{starting_row, move.from.column + direction};
    return !is_square_attacked_by_opponent(crossing_square, color, board);
}

bool Game::is_king_move_valid(const Move &move) const {
    const int row_diff = move.to.row - move.from.row;
    const int col_diff = move.to.column - move.from.column;

    const Piece *target_piece = board.piece_at(move.to);
    const Piece *king = board.piece_at(move.from);

    if (std::abs(row_diff) > 1 || std::abs(col_diff) > 1) {
        if (row_diff == 0 && std::abs(col_diff) == 2) {
            return is_castle_valid(move);
        }
        return false;
    }

    if (target_piece != nullptr && king->get_color() == target_piece->get_color()) {
        return false;
    }

    return true;
}

void Game::revoke_castling_right_for_rook(Color color, Square square) {
    const int starting_row = color == Color::White ? 0 : 7;

    if (square.row != starting_row) {
        return;
    }

    if (square.column == 0) {
        game_state.revoke_castling_right(color, CastlingSide::Queenside);
    } else if (square.column == 7) {
        game_state.revoke_castling_right(color, CastlingSide::Kingside);
    }
}

void Game::update_castling_rights(const Move &move) {
    const Piece *moving_piece = board.piece_at(move.from);
    const Piece *captured_piece = board.piece_at(move.to);
    const Color color = moving_piece->get_color();

    if (moving_piece->get_type() == PieceType::King) {
        game_state.revoke_castling_right(color, CastlingSide::Kingside);
        game_state.revoke_castling_right(color, CastlingSide::Queenside);
    } else if (moving_piece->get_type() == PieceType::Rook) {
        revoke_castling_right_for_rook(color, move.from);
    }

    if (captured_piece != nullptr && captured_piece->get_type() == PieceType::Rook) {
        revoke_castling_right_for_rook(captured_piece->get_color(), move.to);
    }
}

void Game::update_en_passant_target(const Move &move) {
    const Piece *moving_piece = board.piece_at(move.from);

    if (moving_piece->get_type() == PieceType::Pawn && std::abs(move.from.row - move.to.row) == 2) {
        en_passant_target = Square{(move.from.row + move.to.row) / 2, move.from.column};
    } else {
        en_passant_target.reset();
    }
}

bool Game::requires_promotion(const Move &move) const {
    const Piece *moving_piece = board.piece_at(move.from);

    if (moving_piece == nullptr) {
        return false;
    }

    const Color color = moving_piece->get_color();

    const int promotion_row = color == Color::White ? 7 : 0;

    return (moving_piece->get_type() == PieceType::Pawn && move.to.row == promotion_row);
}

std::optional<MoveKind> Game::validate_move(const Move &move,
                                            std::optional<PieceType> promotion) const {
    if (move.from.row > 7 || move.from.row < 0 || move.from.column > 7 || move.from.column < 0 ||
        move.to.column > 7 || move.to.column < 0 || move.to.row > 7 || move.to.row < 0) {
        return std::nullopt;
    }

    const Piece *moving_piece = board.piece_at(move.from);
    const Piece *piece_at_destination = board.piece_at(move.to);

    if (moving_piece == nullptr) {
        return std::nullopt;
    }

    if (moving_piece->get_color() != game_state.get_side_to_move()) {
        return std::nullopt;
    }

    if (piece_at_destination != nullptr) {
        if (moving_piece->get_color() == piece_at_destination->get_color() ||
            piece_at_destination->get_type() == PieceType::King) {
            return std::nullopt;
        }
    }

    bool is_piece_move_valid = false;

    switch (moving_piece->get_type()) {
    case PieceType::Rook:
        is_piece_move_valid = is_rook_move_valid(move);
        break;
    case PieceType::Knight:
        is_piece_move_valid = is_knight_move_valid(move);
        break;
    case PieceType::Bishop:
        is_piece_move_valid = is_bishop_move_valid(move);
        break;
    case PieceType::King:
        is_piece_move_valid = is_king_move_valid(move);
        break;
    case PieceType::Queen:
        is_piece_move_valid = is_queen_move_valid(move);
        break;
    case PieceType::Pawn:
        is_piece_move_valid = is_pawn_move_valid(move);
    }

    if (!is_piece_move_valid) {
        return std::nullopt;
    }

    if (requires_promotion(move) != promotion.has_value()) {
        return std::nullopt;
    }

    if (promotion && *promotion != PieceType::Queen && *promotion != PieceType::Rook &&
        *promotion != PieceType::Bishop && *promotion != PieceType::Knight) {
        return std::nullopt;
    }

    MoveKind move_kind{MoveKind::Normal};

    const int row_diff = move.to.row - move.from.row;
    const int col_diff = move.to.column - move.from.column;

    if (moving_piece->get_type() == PieceType::King && move.to.row == move.from.row &&
        std::abs(move.to.column - move.from.column) == 2) {
        move_kind = MoveKind::Castle;
    } else if (moving_piece->get_type() == PieceType::Pawn && std::abs(row_diff) == 1 &&
               std::abs(col_diff) == 1 && piece_at_destination == nullptr) {
        move_kind = MoveKind::EnPassant;
    }
    Board temp_board = board;
    temp_board.move_piece(move, move_kind, promotion);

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
                if (is_square_attacked_by_opponent(current_square, current_piece_color,
                                                   temp_board)) {
                    return std::nullopt;
                }
                return move_kind;
            }
        }
    }
    return std::nullopt;
}

bool Game::has_legal_move() const {
    const Color side = game_state.get_side_to_move();

    for (int from_row = 0; from_row < 8; ++from_row) {
        for (int from_column = 0; from_column < 8; ++from_column) {
            const Square from{from_row, from_column};
            const Piece *piece = board.piece_at(from);

            if (piece == nullptr || piece->get_color() != side) {
                continue;
            }

            for (int to_row = 0; to_row < 8; ++to_row) {
                for (int to_column = 0; to_column < 8; ++to_column) {
                    const Move move{from, Square{to_row, to_column}};
                    std::optional<PieceType> promotion;

                    if (requires_promotion(move)) {
                        promotion = PieceType::Queen;
                    }

                    if (validate_move(move, promotion)) {
                        return true;
                    }
                }
            }
        }
    }

    return false;
}

GameStatus Game::get_status() const {
    if (has_legal_move()) {
        return GameStatus::InProgress;
    }

    const Color side = game_state.get_side_to_move();

    for (int row = 0; row < 8; ++row) {
        for (int column = 0; column < 8; ++column) {
            const Square square{row, column};
            const Piece *piece = board.piece_at(square);

            if (piece != nullptr && piece->get_type() == PieceType::King &&
                piece->get_color() == side) {
                return is_square_attacked_by_opponent(square, side, board) ? GameStatus::Checkmate
                                                                           : GameStatus::Stalemate;
            }
        }
    }

    throw std::logic_error("The side to move has no king");
}

Color Game::get_side_to_move() const { return game_state.get_side_to_move(); }

bool Game::try_move(Move move, std::optional<PieceType> promotion) {
    const auto move_kind = validate_move(move, promotion);

    if (!move_kind) {
        return false;
    }

    update_en_passant_target(move);
    update_castling_rights(move);
    board.move_piece(move, *move_kind, promotion);
    move_history.push_back(PlayedMove{move, promotion});
    game_state.move_has_been_made();
    return true;
}

const std::vector<PlayedMove> &Game::get_move_history() const { return move_history; }

const Board &Game::get_board() const { return board; }
