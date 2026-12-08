module;
#include <memory>
#include <optional>
#include <span>
#include <vector>

export module chess.game;

import chess.board;
import chess.game_state;
import chess.pieces;

export enum class GameStatus { InProgress, Checkmate, Stalemate };

export struct PlayedMove {
    Move move;
    std::optional<PieceType> promotion;
};

export class Game {
  private:
    Board board;
    GameState game_state;
    std::optional<Square> en_passant_target;
    std::vector<PlayedMove> move_history;
    bool is_attacked_at_offsets(const Square &, std::span<const Square>, const Color &, PieceType,
                                const Board &) const;
    bool is_attacked_along_rays(const Square &, const Color &, const Board &) const;
    bool is_square_attacked_by_opponent(const Square &, const Color &, const Board &) const;
    bool is_pawn_move_valid(const Move &) const;
    bool is_rook_move_valid(const Move &) const;
    bool is_bishop_move_valid(const Move &) const;
    bool is_knight_move_valid(const Move &) const;
    bool is_queen_move_valid(const Move &) const;
    bool is_castle_valid(const Move &) const;
    void revoke_castling_right_for_rook(Color color, Square square);
    void update_castling_rights(const Move &);
    void update_en_passant_target(const Move &);
    bool is_king_move_valid(const Move &) const;
    std::optional<MoveKind> validate_move(const Move &move,
                                          std::optional<PieceType> promotion) const;
    bool has_legal_move() const;

  public:
    Game();
    bool try_move(Move, std::optional<PieceType> promotion = std::nullopt);
    const Board &get_board() const;
    bool requires_promotion(const Move &) const;
    GameStatus get_status() const;
    Color get_side_to_move() const;
    const std::vector<PlayedMove> &get_move_history() const;
};