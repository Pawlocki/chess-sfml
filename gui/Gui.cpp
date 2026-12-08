module;
#include <SFML/Graphics.hpp>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

module chess.gui;

import chess.game;
import chess.board;
import chess.pieces;
import chess.game_state;
import :layout;
import :textures;

struct PieceSprite {
    sf::Sprite sprite;

    int row;
    int column;

    PieceSprite(const sf::Texture &texture, int starting_row, int starting_column, float pieceScale)
        : sprite(texture), row(starting_row), column(starting_column) {

        sprite.setScale({pieceScale, pieceScale});
    }

    void updateScreenPosition(const BoardLayout &layout) {
        const sf::Vector2f position = squareToScreenPosition(row, column, layout);

        sprite.setPosition({position.x + layout.pieceOffset + layout.pieceShiftX,
                            position.y + layout.pieceOffset + layout.pieceShiftY});
    }
};

const sf::Texture &getTextureForPiece(const Piece &piece, const GameTextures &textures) {
    const PieceType piece_type = piece.get_type();
    const Color color = piece.get_color();

    switch (piece_type) {
    case PieceType::Rook:
        return color == Color::White ? textures.whiteRookTexture : textures.blackRookTexture;
    case PieceType::Knight:
        return color == Color::White ? textures.whiteKnightTexture : textures.blackKnightTexture;
    case PieceType::Bishop:
        return color == Color::White ? textures.whiteBishopTexture : textures.blackBishopTexture;
    case PieceType::King:
        return color == Color::White ? textures.whiteKingTexture : textures.blackKingTexture;
    case PieceType::Queen:
        return color == Color::White ? textures.whiteQueenTexture : textures.blackQueenTexture;
    case PieceType::Pawn:
        return color == Color::White ? textures.whitePawnTexture : textures.blackPawnTexture;
    }

    throw std::logic_error("Unknown piece type");
}

std::vector<PieceSprite> createPieces(const Board &board, const GameTextures &textures,
                                      const BoardLayout &layout) {
    std::vector<PieceSprite> pieces;

    for (int row = 0; row < 8; row++) {
        for (int column = 0; column < 8; column++) {
            const Piece *piece = board.piece_at(Square{row, column});

            if (piece != nullptr) {
                pieces.emplace_back(getTextureForPiece(*piece, textures), row, column,
                                    layout.pieceScale);

                pieces.back().updateScreenPosition(layout);
            }
        }
    }
    return pieces;
}

int startSfmlWindow(Game &game) {
    GameTextures textures;
    if (!textures.loadFiles()) {
        std::cerr << "Failed to load chess textures.\n";
        return -1;
    }

    sf::VideoMode desktopMode = sf::VideoMode::getDesktopMode();
    sf::RenderWindow window(desktopMode, "Chess", sf::State::Fullscreen);

    const BoardLayout layout =
        createBoardLayout(desktopMode, textures.boardTexture, textures.whitePawnTexture);

    sf::Sprite board_sprite(textures.boardTexture);
    board_sprite.setScale({layout.boardScale, layout.boardScale});
    board_sprite.setPosition({layout.boardX, layout.boardY});

    sf::RectangleShape highlight({layout.squareSize, layout.squareSize});
    highlight.setFillColor(sf::Color(0, 255, 0, 120));

    const Board &board = game.get_board();
    std::vector<PieceSprite> pieces = createPieces(board, textures, layout);
    std::optional<Square> selected;
    GameStatus status = game.get_status();

    while (window.isOpen()) {
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                break;
            }

            if (const auto *key = event->getIf<sf::Event::KeyPressed>();
                key && key->scancode == sf::Keyboard::Scancode::Escape) {
                window.close();
                break;
            }

            const auto *click = event->getIf<sf::Event::MouseButtonPressed>();
            if (!click || click->button != sf::Mouse::Button::Left ||
                status != GameStatus::InProgress) {
                continue;
            }

            const sf::Vector2f mouse_position = window.mapPixelToCoords(click->position);
            Square clicked{};

            if (!wasSquareClicked(mouse_position, layout, clicked.row, clicked.column)) {
                selected.reset();
                continue;
            }

            if (selected && selected->row == clicked.row && selected->column == clicked.column) {
                selected.reset();
                continue;
            }

            const Piece *piece = board.piece_at(clicked);
            if (piece && piece->get_color() == game.get_side_to_move()) {
                selected = clicked;
                highlight.setPosition(squareToScreenPosition(clicked.row, clicked.column, layout));
                continue;
            }

            if (!selected) {
                continue;
            }

            const Move move{*selected, clicked};
            std::optional<PieceType> promotion;
            if (game.requires_promotion(move)) {
                promotion = PieceType::Queen;
            }

            if (!game.try_move(move, promotion)) {
                std::cout << "Invalid move.\n";
                continue;
            }

            selected.reset();
            pieces = createPieces(board, textures, layout);
            status = game.get_status();

            if (status == GameStatus::Checkmate) {
                std::cout << (game.get_side_to_move() == Color::White ? "Checkmate! Black wins.\n"
                                                                      : "Checkmate! White wins.\n");
            } else if (status == GameStatus::Stalemate) {
                std::cout << "Stalemate! The game is a draw.\n";
            }
        }

        if (!window.isOpen()) {
            break;
        }

        window.clear(sf::Color::Black);
        window.draw(board_sprite);

        if (selected) {
            window.draw(highlight);
        }

        for (const PieceSprite &piece : pieces) {
            window.draw(piece.sprite);
        }

        window.display();
    }

    return 0;
}
