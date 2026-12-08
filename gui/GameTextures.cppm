module;
#include <SFML/Graphics.hpp>

module chess.gui:textures;

struct GameTextures {
    sf::Texture boardTexture;

    sf::Texture whitePawnTexture;
    sf::Texture whiteKingTexture;
    sf::Texture whiteQueenTexture;
    sf::Texture whiteRookTexture;
    sf::Texture whiteBishopTexture;
    sf::Texture whiteKnightTexture;

    sf::Texture blackPawnTexture;
    sf::Texture blackKingTexture;
    sf::Texture blackQueenTexture;
    sf::Texture blackRookTexture;
    sf::Texture blackBishopTexture;
    sf::Texture blackKnightTexture;

    bool loadFiles() {
        if (!boardTexture.loadFromFile("gui/assets/board/board.png"))
            return false;

        if (!whitePawnTexture.loadFromFile("gui/assets/pieces/white_pawn.png"))
            return false;

        if (!whiteKingTexture.loadFromFile("gui/assets/pieces/white_king.png"))
            return false;

        if (!whiteQueenTexture.loadFromFile("gui/assets/pieces/white_queen.png"))
            return false;

        if (!whiteRookTexture.loadFromFile("gui/assets/pieces/white_rook.png"))
            return false;

        if (!whiteBishopTexture.loadFromFile("gui/assets/pieces/white_bishop.png"))
            return false;

        if (!whiteKnightTexture.loadFromFile("gui/assets/pieces/white_knight.png"))
            return false;

        if (!blackPawnTexture.loadFromFile("gui/assets/pieces/black_pawn.png"))
            return false;

        if (!blackKingTexture.loadFromFile("gui/assets/pieces/black_king.png"))
            return false;

        if (!blackQueenTexture.loadFromFile("gui/assets/pieces/black_queen.png"))
            return false;

        if (!blackRookTexture.loadFromFile("gui/assets/pieces/black_rook.png"))
            return false;

        if (!blackBishopTexture.loadFromFile("gui/assets/pieces/black_bishop.png"))
            return false;

        if (!blackKnightTexture.loadFromFile("gui/assets/pieces/black_knight.png"))
            return false;

        return true;
    }
};