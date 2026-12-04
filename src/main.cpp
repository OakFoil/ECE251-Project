#include <SFML/Graphics.hpp>
#include "board.hpp"

constexpr unsigned cellSize = 60;
constexpr sf::Color light_brown(240, 217, 181),
    dark_brown(181, 136, 99),
    light_blue(144, 213, 255),
    transparent_yellow(255, 220, 0, 100);
const sf::Font font("assets/Roboto-Regular.ttf");
sf::RenderWindow window(sf::VideoMode({cellSize * 8, cellSize * 8 + 48}), "Chess");

Board board("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
optional<Position> selectedPiece;

void drawTiles()
{
    static sf::RectangleShape square({cellSize, cellSize});

    for (unsigned rank = 0; rank < 8; rank++)
        for (unsigned file = 0; file < 8; file++)
        {
            square.setPosition({file * cellSize, rank * cellSize});
            square.setFillColor((file + rank) % 2 == 0 ? light_brown : dark_brown);

            window.draw(square);
        }
}

void drawSelection()
{
    if (!selectedPiece.has_value())
        return;

    static sf::RectangleShape highlight({cellSize, cellSize});

    highlight.setFillColor(transparent_yellow);
    highlight.setPosition({selectedPiece->x * cellSize, (7 - selectedPiece->y) * cellSize});

    window.draw(highlight);
}

void drawStatus()
{
    static sf::Text status(font, "White to move");

    status.setFillColor(light_blue);
    sf::FloatRect bounds = status.getLocalBounds();
    status.setOrigin({bounds.position.x + bounds.size.x / 2, bounds.position.y});
    status.setPosition({cellSize * 4, cellSize * 8 + 8});

    window.draw(status);
}

void drawPieces()
{
    static const sf::Texture textures("assets/pieces.png");
    static sf::Sprite sprites(textures);

    for (unsigned rank = 0; rank < 8; rank++)
        for (unsigned file = 0; file < 8; file++)
        {
            optional<Piece> cell = board[rank][file];

            if (!cell.has_value())
                continue;

            Piece piece = cell.value();

            unsigned textureX = static_cast<unsigned>(piece.type) * cellSize,
                     textureY = !static_cast<unsigned>(piece.color) * cellSize;

            sprites.setTextureRect({{textureX, textureY}, {cellSize, cellSize}});
            sprites.setPosition({file * cellSize, (7 - rank) * cellSize});

            window.draw(sprites);
        }
}

int main()
{
    while (window.isOpen())
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();
            else if (const auto *click =
                         event->getIf<sf::Event::MouseButtonPressed>())
                if (click->button == sf::Mouse::Button::Left)
                {
                    unsigned file = click->position.x / cellSize,
                             rank = 7 - click->position.y / cellSize;

                    if (!selectedPiece.has_value() && board[rank][file].has_value())
                        selectedPiece = {file, rank};

                    else if (selectedPiece.has_value())
                    {
                        if (selectedPiece.value() == Position{file, rank})
                            selectedPiece.reset();
                        else
                        {
                            board[rank][file] = board[selectedPiece->y][selectedPiece->x];
                            board[selectedPiece->y][selectedPiece->x].reset();
                            selectedPiece.reset();
                        }
                    }
                }
        }

        window.clear();

        drawTiles();

        drawPieces();

        drawSelection();

        drawStatus();

        window.display();
    }
}
