export module chess.game_state;

export enum class Color { White, Black };
export enum class CastlingSide { Kingside, Queenside };

export struct CastlingRights {
    bool kingside;
    bool queenside;
};

export class GameState {
  private:
    unsigned int move_number = 1;
    Color side_to_move = Color::White;
    CastlingRights white_castling_rights{true, true};
    CastlingRights black_castling_rights{true, true};

  public:
    GameState();
    CastlingRights get_castling_rights(const Color) const;
    void revoke_castling_right(Color, CastlingSide);
    void move_has_been_made();
    Color get_side_to_move() const;
};