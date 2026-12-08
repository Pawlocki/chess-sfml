module;

export module chess.pieces;

import chess.game_state;

export enum class PieceType { Rook, Knight, Bishop, King, Queen, Pawn };

export class Piece {
  private:
    PieceType type;
    Color color;

  public:
    Piece(PieceType type, Color color) : type(type), color(color) {}

    PieceType get_type() const { return type; }

    Color get_color() const { return color; }

    void set_type(PieceType new_type) { this->type = new_type; }
};