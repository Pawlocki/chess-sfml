module;
#include <memory>
#include <optional>

export module chess.game;

import chess.board;
import chess.game_state;

export class Game {
  private:
    Board board;
    GameState game_state;
    bool is_pawn_move_valid(const Move&) const;
    bool is_rook_move_valid(Move) const;
    bool is_move_valid(Move);
  public:
    Game();
};