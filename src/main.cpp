#include <SFML/Graphics.hpp>

constexpr float cell = 64;
constexpr sf::Color light_brown(240, 217, 181),
    dark_brown(181, 136, 99),
    light_blue(144, 213, 255);
const sf::Font font("assets/Roboto-Regular.ttf");
sf::RenderWindow window(sf::VideoMode({512, 512 + 48}), "Chess");

void drawTiles()
{
    static sf::RectangleShape square({cell, cell});

    for (unsigned rank = 0; rank < 8; rank++)
        for (unsigned file = 0; file < 8; file++)
        {
            square.setPosition({static_cast<float>(file) * cell, static_cast<float>(rank) * cell});
            square.setFillColor((file + rank) % 2 == 0 ? light_brown : dark_brown);

            window.draw(square);
        }
}

void drawStatus()
{
    static sf::Text status(font, "White to move");

    status.setFillColor(light_blue);
    sf::FloatRect bounds = status.getLocalBounds();
    status.setOrigin({bounds.position.x + bounds.size.x / 2, bounds.position.y});
    status.setPosition({256.0f, 512.0f + 8});

    window.draw(status);
}

void drawPieces()
{
    static const sf::Texture textures("assets/pieces.png");
    static sf::Sprite sprites(textures);

    unsigned piece = 0;

    for (unsigned rank = 0; rank < 8; rank++)
        for (unsigned file = 0; file < 8; file++, piece = (piece + 1) % 12)
        {
            unsigned textureX = (piece % 6) * 60,
                     textureY = (piece / 6) * 60;

            sprites.setTextureRect({{textureX, textureY}, {60, 60}});
            sprites.setPosition({static_cast<float>(file) * cell, static_cast<float>(rank) * cell});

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
                    unsigned file = click->position.x / 64,
                             rank = click->position.y / 64;

                    // Use file and rank to select a piece or destination square.
                }
        }

        window.clear();

        drawTiles();

        drawPieces();

        drawStatus();

        window.display();
    }
}
