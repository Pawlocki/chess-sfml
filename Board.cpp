module;
#include <memory>
#include <optional>
#include <string>

module chess.board;

import chess.game_state;
import chess.pieces;

Board::Board() { setup_starting_position(); }

const Piece *Board::piece_at(Square square) const {
    return cells[square.row][square.column].get();
}

void Board::setup_starting_position() {
    PieceType row_of_pieces[8]{PieceType::Rook,   PieceType::Knight, PieceType::Bishop,
                               PieceType::Queen,  PieceType::King,   PieceType::Bishop,
                               PieceType::Knight, PieceType::Rook};

    this->cells[0][0] = std::make_unique<Piece>(PieceType::Rook, Color::White);
    this->cells[0][1] = std::make_unique<Piece>(PieceType::Knight, Color::White);
    this->cells[0][2] = std::make_unique<Piece>(PieceType::Bishop, Color::White);
    this->cells[0][3] = std::make_unique<Piece>(PieceType::Queen, Color::White);
    this->cells[0][4] = std::make_unique<Piece>(PieceType::King, Color::White);
    this->cells[0][5] = std::make_unique<Piece>(PieceType::Bishop, Color::White);
    this->cells[0][6] = std::make_unique<Piece>(PieceType::Knight, Color::White);
    this->cells[0][7] = std::make_unique<Piece>(PieceType::Rook, Color::White);

    for (int i = 0; i < 8; i++) {
        this->cells[1][i] = std::make_unique<Piece>(PieceType::Pawn, Color::White);
    }

    for (int i = 0; i < 8; i++) {
        this->cells[6][i] = std::make_unique<Piece>(PieceType::Pawn, Color::Black);
    }

    this->cells[7][0] = std::make_unique<Piece>(PieceType::Rook, Color::Black);
    this->cells[7][1] = std::make_unique<Piece>(PieceType::Knight, Color::Black);
    this->cells[7][2] = std::make_unique<Piece>(PieceType::Bishop, Color::Black);
    this->cells[7][3] = std::make_unique<Piece>(PieceType::Queen, Color::Black);
    this->cells[7][4] = std::make_unique<Piece>(PieceType::King, Color::Black);
    this->cells[7][5] = std::make_unique<Piece>(PieceType::Bishop, Color::Black);
    this->cells[7][6] = std::make_unique<Piece>(PieceType::Knight, Color::Black);
    this->cells[7][7] = std::make_unique<Piece>(PieceType::Rook, Color::Black);
}

std::optional<Color> Board::color_at(const Square &square) const {
    return piece_at(square)->get_color();
}

void Board::move_piece(Move move) {
    if (piece_at(move.from) == nullptr) {
        return;
    } 
    
    if (color_at(move.from) == color_at(move.to)) {
        return;
    }

    cells[move.to.row][move.to.column] = std::move(cells[move.from.row][move.from.column]);
}
