#pragma once
#include <SFML/Graphics.hpp>
#include <vector>

namespace Algorithms {
    // Hàm cơ sở tô 1 điểm ảnh có kiểm tra biên
    void putPixel(sf::Image& canvas, int x, int y, sf::Color color);

    // 1. Vẽ đoạn thẳng (Bresenham - đủ 8 góc phần tám)
    void drawLineBresenham(sf::Image& canvas, int x0, int y0, int x1, int y1, sf::Color color);

    // 2. Vẽ đường tròn (Midpoint)
    void drawCircleMidpoint(sf::Image& canvas, int xc, int yc, int r, sf::Color color);

    // 3. Vẽ hình Elip (Midpoint)
    void drawEllipseMidpoint(sf::Image& canvas, int xc, int yc, int rx, int ry, sf::Color color);

    // 4. Tô màu đa giác (Scanline Fill)
    void scanlineFill(sf::Image& canvas, const std::vector<sf::Vector2i>& vertices, sf::Color color);
}