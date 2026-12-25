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
optional<Position> selectedPiecePos;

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
    static sf::RectangleShape highlight({cellSize, cellSize});

    if (!selectedPiecePos.has_value())
        return;

    highlight.setFillColor(transparent_yellow);
    highlight.setPosition({selectedPiecePos->x * cellSize, (7 - selectedPiecePos->y) * cellSize});

    window.draw(highlight);
}

void drawLegalMoves()
{
    static sf::CircleShape dot(cellSize / 6.f);
    dot.setOrigin({dot.getRadius(), dot.getRadius()});
    dot.setFillColor(sf::Color(0, 0, 0, 130));

    if (!selectedPiecePos.has_value())
        return;

    for (unsigned rank = 0; rank < 8; rank++)
        for (unsigned file = 0; file < 8; file++)
            if (board.isLegalMove(selectedPiecePos.value(), {file, rank}))
            {
                dot.setPosition({(file + 0.5f) * cellSize,
                                 (7 - rank + 0.5f) * cellSize});
                window.draw(dot);
            }
}


void drawStatus()
{
    static sf::Text status(font, "");

if (!board.hasAnyLegalMove(board.turn))
    status.setString(board.isInCheck(board.turn)
                         ? (board.turn == PieceColor::White ? "Checkmate - Black wins" : "Checkmate - White wins")
                         : "Stalemate");
else
{
    string text = board.turn == PieceColor::White ? "White to move" : "Black to move";
    if (board.isInCheck(board.turn))
        text += " - Check";
    status.setString(text);
}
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
            optional<Piece> piece = board[rank][file];

            if (!piece.has_value())
                continue;

            unsigned textureX = static_cast<unsigned>(piece->type) * cellSize,
                     textureY = !static_cast<unsigned>(piece->color) * cellSize;

            sprites.setTextureRect({{textureX, textureY}, {cellSize, cellSize}});
            sprites.setPosition({file * cellSize, (7 - rank) * cellSize});

            window.draw(sprites);
        }
}

void handleCellClicks(unsigned rank, unsigned file)
{
    optional<Piece> &clickedPiece = board[rank][file];

    if (!selectedPiecePos.has_value() && clickedPiece.has_value() && clickedPiece->color == board.turn)
        selectedPiecePos = {file, rank};

    else if (selectedPiecePos.has_value())
    {
        board.move(selectedPiecePos.value(), {file, rank});
        selectedPiecePos.reset();
    }
}

void drawCheck()
{
    static sf::RectangleShape highlight({cellSize, cellSize});

    if (!board.isInCheck(board.turn))
        return;

    optional<Position> kingPos = board.findKing(board.turn);
    if (!kingPos.has_value())
        return;

    bool mate = !board.hasAnyLegalMove(board.turn);
    highlight.setFillColor(mate ? sf::Color(200, 0, 0, 170) : sf::Color(255, 0, 0, 100));
    highlight.setPosition({kingPos->x * cellSize, (7 - kingPos->y) * cellSize});

    window.draw(highlight);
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
                if (click->button == sf::Mouse::Button::Left && click->position.y < cellSize * 8) //this ignores the words under the bourd
                {
                    unsigned file = click->position.x / cellSize,
                             rank = 7 - click->position.y / cellSize;

                    handleCellClicks(rank, file);
                }
        }

        window.clear();

        drawTiles();

        drawCheck();

        drawPieces();

        drawSelection();

        drawLegalMoves();

        drawStatus();

        window.display();
    }
}
