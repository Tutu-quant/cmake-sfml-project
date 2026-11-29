#include <SFML/Graphics.hpp>
#include <optional>
#include <iostream>
#include <cmath>
#include <vector>
#include <string>
#include "Algorithms.h"

void drawAxes(sf::RenderWindow &window)
{
    const float width = 800.f;
    const float height = 600.f;
    const float centerX = width / 2.f;
    const float centerY = height / 2.f;

    sf::VertexArray axes(sf::PrimitiveType::Lines);

    // Trục X - ngang (xanh lá)
    axes.append(sf::Vertex{sf::Vector2f(0.f, centerY), sf::Color::Green});
    axes.append(sf::Vertex{sf::Vector2f(width, centerY), sf::Color::Green});

    // Trục Y - dọc (xanh dương)
    axes.append(sf::Vertex{sf::Vector2f(centerX, 0.f), sf::Color::Blue});
    axes.append(sf::Vertex{sf::Vector2f(centerX, height), sf::Color::Blue});

    window.draw(axes);
}

void drawGrid(sf::RenderWindow &window)
{
    const int width = 800;
    const int height = 600;
    const int spacing = 25;

    sf::VertexArray grid(sf::PrimitiveType::Lines);

    // Đường dọc
    for (int x = 0; x <= width; x += spacing)
    {
        grid.append(sf::Vertex{sf::Vector2f(static_cast<float>(x), 0.f), sf::Color(55, 55, 55)});
        grid.append(sf::Vertex{sf::Vector2f(static_cast<float>(x), static_cast<float>(height)), sf::Color(55, 55, 55)});
    }

    // Đường ngang
    for (int y = 0; y <= height; y += spacing)
    {
        grid.append(sf::Vertex{sf::Vector2f(0.f, static_cast<float>(y)), sf::Color(55, 55, 55)});
        grid.append(sf::Vertex{sf::Vector2f(static_cast<float>(width), static_cast<float>(y)), sf::Color(55, 55, 55)});
    }

    window.draw(grid);
}

int main()
{
    sf::RenderWindow window(
        sf::VideoMode({800, 600}),
        "MiniCAD - Computer Graphics");

    sf::Image canvas({800, 600}, sf::Color::Transparent);
    sf::Texture canvasTexture(canvas);
    sf::Sprite canvasSprite(canvasTexture);

    bool isDrawing = false;
    bool hasShape = false;
    sf::Vector2f startPoint;
    sf::Vector2f endPoint;
    int mode = 1; // 1: Line, 2: Circle, 3: Ellipse, 4: Test Scanline

    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();

            // Đổi chế độ vẽ bằng phím 1, 2, 3, 4
            if (const auto *key = event->getIf<sf::Event::KeyPressed>())
            {
                if (key->code == sf::Keyboard::Key::Num1) mode = 1;
                if (key->code == sf::Keyboard::Key::Num2) mode = 2;
                if (key->code == sf::Keyboard::Key::Num3) mode = 3;
                if (key->code == sf::Keyboard::Key::Num4) mode = 4;
            }

            // Chọn 2 điểm bằng chuột trái
            if (const auto *mouse = event->getIf<sf::Event::MouseButtonPressed>())
            {
                if (mouse->button == sf::Mouse::Button::Left)
                {
                    if (!isDrawing)
                    {
                        startPoint = sf::Vector2f(
                            static_cast<float>(mouse->position.x),
                            static_cast<float>(mouse->position.y));
                        isDrawing = true;
                        hasShape = false;
                    }
                    else
                    {
                        endPoint = sf::Vector2f(
                            static_cast<float>(mouse->position.x),
                            static_cast<float>(mouse->position.y));
                        isDrawing = false;
                        hasShape = true;
                    }
                }
            }

            // Hiển thị tọa độ chuột và chế độ hiện tại trên tiêu đề
            if (const auto *mouse = event->getIf<sf::Event::MouseMoved>())
            {
                std::string title = "MiniCAD [Mode " + std::to_string(mode) + "] - Mouse: " +
                                    std::to_string(mouse->position.x) + ", " +
                                    std::to_string(mouse->position.y);
                window.setTitle(title);
            }
        }

        // Xóa trắng ma trận điểm ảnh trước khi vẽ lại khung hình
        canvas = sf::Image({800, 600}, sf::Color::Transparent);

        if (hasShape)
        {
            int x0 = static_cast<int>(startPoint.x);
            int y0 = static_cast<int>(startPoint.y);
            int x1 = static_cast<int>(endPoint.x);
            int y1 = static_cast<int>(endPoint.y);

            if (mode == 1)
            {
                Algorithms::drawLineBresenham(canvas, x0, y0, x1, y1, sf::Color::Red);
            }
            else if (mode == 2)
            {
                int r = static_cast<int>(std::hypot(x1 - x0, y1 - y0));
                Algorithms::drawCircleMidpoint(canvas, x0, y0, r, sf::Color::Yellow);
            }
            else if (mode == 3)
            {
                int rx = std::abs(x1 - x0);
                int ry = std::abs(y1 - y0);
                Algorithms::drawEllipseMidpoint(canvas, x0, y0, rx, ry, sf::Color::Cyan);
            }
        }

        if (mode == 4)
        {
            // Test Scanline Fill với đa giác lõm
            std::vector<sf::Vector2i> poly = {{250, 200}, {400, 300}, {550, 200}, {500, 420}, {300, 420}};
            Algorithms::scanlineFill(canvas, poly, sf::Color(255, 140, 0, 180));
        }

        canvasTexture.update(canvas);

        window.clear(sf::Color(30, 30, 30));
        drawGrid(window);
        drawAxes(window);
        window.draw(canvasSprite);
        window.display();
    }

    return 0;
}