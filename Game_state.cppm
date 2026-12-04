export module chess.game_state;

export enum class Color { White, Black };

export class GameState {
  private:
    unsigned int move_number = 1;
    Color side_to_move = Color::White;

  public:
    GameState();
};