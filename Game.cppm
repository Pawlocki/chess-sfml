module;
#include <memory>
#include <optional>
#include <span>

export module chess.game;

import chess.board;
import chess.game_state;
import chess.pieces;

export class Game {
  private:
    Board board;
    GameState game_state;
    bool is_attacked_at_offsets(const Square &, std::span<const Square>, const Color &, PieceType,
                                const Board &) const;
    bool is_attacked_along_rays(const Square &, const Color &, const Board &) const;
    bool is_square_attacked_by_opponent(const Square &, const Color &, const Board &) const;
    bool is_pawn_move_valid(const Move &) const;
    bool is_rook_move_valid(const Move &) const;
    bool is_bishop_move_valid(const Move &) const;
    bool is_knight_move_valid(const Move &) const;
    bool is_queen_move_valid(const Move &) const;
    bool is_king_move_valid(const Move &) const;

  public:
    Game();
    bool try_move(Move);
    const Board &get_board() const;
    void move_hass_been_made();
};