#include <SFML/Graphics.hpp>

constexpr float cell = 64;
constexpr sf::Color light_brown(240, 217, 181),
    dark_brown(181, 136, 99),
    light_blue(144, 213, 255);
sf::RenderWindow window(sf::VideoMode({512, 512 + 48}), "Chess");
sf::RectangleShape square({cell, cell});
sf::Font font("assets/Roboto-Regular.ttf");
sf::Text status(font, "White to move");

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
            {
                if (click->button == sf::Mouse::Button::Left)
                {
                    int file = click->position.x / 64;
                    int rank = click->position.y / 64;

                    // Use file and rank to select a piece or destination square.
                }
            }
        }

        window.clear();

        for (int rank = 0; rank < 8; ++rank)
        {
            for (int file = 0; file < 8; ++file)
            {
                square.setPosition({static_cast<float>(file) * cell,
                                    static_cast<float>(rank) * cell});

                square.setFillColor((file + rank) % 2 == 0 ? light_brown : dark_brown);

                window.draw(square);
            }
        }

        status.setFillColor(light_blue);
        sf::FloatRect bounds = status.getLocalBounds();
        status.setOrigin({bounds.position.x + bounds.size.x / 2, bounds.position.y});
        status.setPosition({256.0f, 512.0f + 8});
        window.draw(status);

        window.display();
    }
}
