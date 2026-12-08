module;
#include <memory>
#include <optional>
#include <utility>

module chess.board;

import chess.game_state;
import chess.pieces;

Board::Board() { setup_starting_position(); }

Board::Board(const Board &obj) {
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            Square current{i, j};
            const Piece *current_piece = obj.piece_at(current);
            if (current_piece != nullptr) {
                cells[i][j] = std::make_unique<Piece>(*current_piece);
            }
        }
    }
}

const Piece *Board::piece_at(Square square) const { return cells[square.row][square.column].get(); }

void Board::setup_starting_position() {
    constexpr PieceType row_of_pieces[8]{PieceType::Rook,   PieceType::Knight, PieceType::Bishop,
                                         PieceType::Queen,  PieceType::King,   PieceType::Bishop,
                                         PieceType::Knight, PieceType::Rook};

    for (int column = 0; column < 8; column++) {
        this->cells[0][column] = std::make_unique<Piece>(row_of_pieces[column], Color::White);
        this->cells[1][column] = std::make_unique<Piece>(PieceType::Pawn, Color::White);
        this->cells[7][column] = std::make_unique<Piece>(row_of_pieces[column], Color::Black);
        this->cells[6][column] = std::make_unique<Piece>(PieceType::Pawn, Color::Black);
    }
}

std::optional<Color> Board::color_at(const Square &square) const {
    const Piece *piece = piece_at(square);

    if (piece == nullptr) {
        return std::nullopt;
    }

    return piece->get_color();
}

void Board::move_piece(Move move, MoveKind move_kind, std::optional<PieceType> promotion) {
    const Piece *moving_piece = piece_at(move.from);

    if (moving_piece == nullptr) {
        return;
    }

    if (color_at(move.from) == color_at(move.to)) {
        return;
    }

    if (move_kind == MoveKind::Castle) {
        if (move.to.column == 6) {
            cells[move.to.row][move.to.column - 1] = std::move(cells[move.to.row][7]);
        } else {
            cells[move.to.row][move.to.column + 1] = std::move(cells[move.to.row][0]);
        }
    } else if (move_kind == MoveKind::EnPassant) {
        cells[move.from.row][move.to.column].reset();
    }

    cells[move.to.row][move.to.column] = std::move(cells[move.from.row][move.from.column]);

    if (promotion) {
        cells[move.to.row][move.to.column]->set_type(*promotion);
    }
}
