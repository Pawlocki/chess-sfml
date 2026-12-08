module;
#include <pthread.h>
module chess.game_state;

GameState::GameState() = default;

CastlingRights GameState::get_castling_rights(const Color color) const {
    return color == Color::White ? white_castling_rights : black_castling_rights;
}

void GameState::revoke_castling_right(Color color, CastlingSide side) {
    CastlingRights &rights = color == Color::White ? white_castling_rights : black_castling_rights;

    if (side == CastlingSide::Kingside) {
        rights.kingside = false;
    } else {
        rights.queenside = false;
    }
}

void GameState::move_has_been_made() {
    if (this->side_to_move == Color::Black) {
        this->move_number++;
    }

    this->side_to_move = (this->side_to_move == Color::White) ? Color::Black : Color::White;
}

Color GameState::get_side_to_move() const { return this->side_to_move; }