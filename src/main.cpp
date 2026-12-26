#include <SFML/Graphics.hpp>
#include <iostream>
#include <algorithm>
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
bool endReportGenerated = false;
bool showReport = false;
float reportScroll = 0.f;

void drawTiles()
{
    static sf::RectangleShape square({cellSize, cellSize});

    for (unsigned rank = 0; rank < 8; rank++)
        for (unsigned file = 0; file < 8; file++)
        {
            square.setPosition({static_cast<float>(file * cellSize),
                                static_cast<float>(rank * cellSize)});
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
    highlight.setPosition({static_cast<float>(selectedPiecePos->x * cellSize),
                           static_cast<float>((7 - selectedPiecePos->y) * cellSize)});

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

            int textureX = static_cast<int>(piece->type) * static_cast<int>(cellSize),
                textureY = !static_cast<int>(piece->color) * static_cast<int>(cellSize);

            sprites.setTextureRect({{textureX, textureY}, {cellSize, cellSize}});
            sprites.setPosition({static_cast<float>(file * cellSize),
                                 static_cast<float>((7 - rank) * cellSize)});

            window.draw(sprites);
        }
}

void printAndSaveReport()
{
    cout << board.generateReport() << endl;
    if (board.saveReport("game_report.txt"))
        cout << "Report saved to game_report.txt\n";
}

void handleCellClicks(unsigned rank, unsigned file)
{
    optional<Piece> &clickedPiece = board[rank][file];

    if (!selectedPiecePos.has_value() && clickedPiece.has_value() && clickedPiece->color == board.turn)
        selectedPiecePos = {file, rank};

    else if (selectedPiecePos.has_value())
    {
        if (board.move(selectedPiecePos.value(), {file, rank}))
        {
            if (!endReportGenerated && !board.hasAnyLegalMove(board.turn))
            {
                printAndSaveReport();
                endReportGenerated = true;
                showReport = true;
            }
        }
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
    highlight.setPosition({static_cast<float>(kingPos->x * cellSize),
                           static_cast<float>((7 - kingPos->y) * cellSize)});

    window.draw(highlight);
}
string wrapText(const string &s, size_t width = 65)
{
    istringstream in(s);
    string line, out;
    while (getline(in, line))
    {
        while (line.size() > width)
        {
            size_t cut = line.rfind(' ', width);
            if (cut == string::npos || cut == 0)
                cut = width;
            out += line.substr(0, cut) + '\n';
            line.erase(0, line[cut] == ' ' ? cut + 1 : cut);
        }
        out += line + '\n';
    }
    return out;
}

void drawReport()
{
    if (!showReport)
        return;

    static sf::Text text(font, wrapText(board.generateReport()), 13);
    static sf::RectangleShape background({cellSize * 8, cellSize * 8 + 48});
    background.setFillColor(sf::Color(20, 20, 20, 235));

    float maxScroll = max(0.f, text.getLocalBounds().size.y + 30 - (cellSize * 8 + 48));
    reportScroll = clamp(reportScroll, 0.f, maxScroll);
    text.setPosition({10.f, 10.f - reportScroll});

    window.draw(background);
    window.draw(text);
}

int main()
{
    cout << "Press 'R' anytime to print and save the game report (game_report.txt).\n";

    while (window.isOpen())
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();
else if (const auto *key = event->getIf<sf::Event::KeyPressed>())
{
    if (key->code == sf::Keyboard::Key::R)
        printAndSaveReport();
    else if (key->code == sf::Keyboard::Key::Escape)
        showReport = false;
}
else if (const auto *wheel = event->getIf<sf::Event::MouseWheelScrolled>())
    reportScroll -= wheel->delta * 30.f;
            else if (const auto *click =
                         event->getIf<sf::Event::MouseButtonPressed>())
            {
                if (click->button == sf::Mouse::Button::Left &&
                    window.getSize().x > 0 && window.getSize().y > 0)
                {
                    float x = click->position.x * static_cast<float>(cellSize * 8) / static_cast<float>(window.getSize().x);
                    float y = click->position.y * static_cast<float>(cellSize * 8 + 48) / static_cast<float>(window.getSize().y);

                    if (x >= 0.f && x < static_cast<float>(cellSize * 8) &&
                        y >= 0.f && y < static_cast<float>(cellSize * 8))
                    {
                        unsigned file = static_cast<unsigned>(x) / cellSize,
                                 rank = 7 - static_cast<unsigned>(y) / cellSize;

                        if (file < 8 && rank < 8)
                            handleCellClicks(rank, file);
                    }
                }
            }
        }

        window.clear();

        drawTiles();

        drawCheck();

        drawPieces();

        drawSelection();

        drawLegalMoves();

        drawStatus();
        drawReport();
        window.display();
    }
}