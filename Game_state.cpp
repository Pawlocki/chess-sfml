module chess.game_state;

GameState::GameState() = default;
void GameState::move_has_been_made() {
    if (this->side_to_move == Color::Black) {
        this->move_number++;
    }

    this->side_to_move = (this->side_to_move == Color::White) ? Color::Black : Color::White;
}

Color GameState::get_side_to_move() const
{
    return this->side_to_move;
}