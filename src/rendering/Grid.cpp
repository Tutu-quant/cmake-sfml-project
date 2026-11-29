#include "rendering/Grid.hpp"

void drawGrid(sf::RenderWindow& window)
{
    const int width = 800;
    const int height = 600;
    const int spacing = 25;

    sf::VertexArray grid(sf::PrimitiveType::Lines);

    // Vertical lines
    for (int x = 0; x <= width; x += spacing)
    {
        grid.append(sf::Vertex{
            sf::Vector2f(static_cast<float>(x), 0.f),
            sf::Color(55, 55, 55)
        });

        grid.append(sf::Vertex{
            sf::Vector2f(static_cast<float>(x), static_cast<float>(height)),
            sf::Color(55, 55, 55)
        });
    }

    // Horizontal lines
    for (int y = 0; y <= height; y += spacing)
    {
        grid.append(sf::Vertex{
            sf::Vector2f(0.f, static_cast<float>(y)),
            sf::Color(55, 55, 55)
        });

        grid.append(sf::Vertex{
            sf::Vector2f(static_cast<float>(width), static_cast<float>(y)),
            sf::Color(55, 55, 55)
        });
    }

    window.draw(grid);
}