module;
#include <memory>
#include <optional>

export module chess.board;

import chess.pieces;
import chess.game_state;

export struct Square {
    int row;
    int column;
};

export struct Move {
    Square from;
    Square to;
};

export enum class MoveKind { Normal, Castle, EnPassant };

export class Board {
  private:
    std::unique_ptr<Piece> cells[8][8]{};
    void setup_starting_position();

  public:
    Board();
    Board(const Board &);
    const Piece *piece_at(Square) const;
    void move_piece(Move, MoveKind, std::optional<PieceType>);
    std::optional<Color> color_at(const Square &) const;
};