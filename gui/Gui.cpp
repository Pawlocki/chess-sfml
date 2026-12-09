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
import chess.engine;
import :layout;
import :textures;

enum class GameMode { HumanVsHuman, HumanVsComputer };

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

std::optional<GameMode> choose_game_mode(sf::RenderWindow &window) {
    sf::Font font;
    if (!font.openFromFile("C:/Windows/Fonts/segoeui.ttf")) {
        throw std::runtime_error("Failed to load menu font");
    }

    const sf::Vector2f center = window.getView().getCenter();
    const sf::Vector2f button_size{320.f, 64.f};
    constexpr float gap = 16.f;

    sf::RectangleShape human_button(button_size);
    sf::RectangleShape computer_button(button_size);

    const float left = center.x - button_size.x / 2.f;
    human_button.setPosition({left, center.y - button_size.y - gap / 2.f});
    computer_button.setPosition({left, center.y + gap / 2.f});

    human_button.setFillColor(sf::Color(50, 80, 110));
    computer_button.setFillColor(sf::Color(50, 80, 110));

    sf::Text human_text(font, L"Graj z drugą osobą", 26);
    sf::Text computer_text(font, L"Graj z komputerem", 26);

    auto center_label = [](sf::Text &text, const sf::RectangleShape &button) {
        text.setOrigin(text.getLocalBounds().getCenter());
        text.setPosition(button.getGlobalBounds().getCenter());
    };

    center_label(human_text, human_button);
    center_label(computer_text, computer_button);

    while (window.isOpen()) {
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                return std::nullopt;
            }

            const auto *key = event->getIf<sf::Event::KeyPressed>();
            if (key && key->scancode == sf::Keyboard::Scancode::Escape) {
                window.close();
                return std::nullopt;
            }

            const auto *click = event->getIf<sf::Event::MouseButtonPressed>();
            if (!click || click->button != sf::Mouse::Button::Left) {
                continue;
            }

            const auto mouse = window.mapPixelToCoords(click->position);

            if (human_button.getGlobalBounds().contains(mouse)) {
                return GameMode::HumanVsHuman;
            }
            if (computer_button.getGlobalBounds().contains(mouse)) {
                return GameMode::HumanVsComputer;
            }
        }

        window.clear(sf::Color(24, 28, 32));
        window.draw(human_button);
        window.draw(computer_button);
        window.draw(human_text);
        window.draw(computer_text);
        window.display();
    }

    return std::nullopt;
}

int startSfmlWindow(Game &game) {
    GameTextures textures;
    if (!textures.loadFiles()) {
        std::cerr << "Failed to load chess textures.\n";
        return -1;
    }

    sf::VideoMode desktopMode = sf::VideoMode::getDesktopMode();
    sf::RenderWindow window(desktopMode, "Chess", sf::State::Fullscreen);

    const auto mode = choose_game_mode(window);
    if (!mode) {
        return 0;
    }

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

    std::optional<StockfishEngine> stockfish;
    if (*mode == GameMode::HumanVsComputer) {
        stockfish.emplace(L"stockfish/stockfish-windows-x86-64-universal.exe");
    }
    const Color computer_color = Color::Black;
    bool engine_thinking = false;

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

            if (stockfish.has_value() && game.get_side_to_move() == computer_color) {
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

        if (stockfish && status == GameStatus::InProgress &&
            game.get_side_to_move() == computer_color && !engine_thinking) {

            stockfish->request_move(build_uci_position(game.get_move_history()));
            engine_thinking = true;
        }

        if (stockfish && engine_thinking) {
            auto reply = stockfish->try_take_move();

            if (reply) {
                if (!game.try_move(reply->move, reply->promotion)) {
                    throw std::runtime_error("Illegal move from Stockfish: " + to_uci_move(*reply));
                }

                pieces = createPieces(board, textures, layout);
                status = game.get_status();
                engine_thinking = false;
            }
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
