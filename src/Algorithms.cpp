#include "Algorithms.h"
#include <algorithm>
#include <cmath>

namespace Algorithms {

void putPixel(sf::Image& canvas, int x, int y, sf::Color color) {
    sf::Vector2u size = canvas.getSize();
    if (x >= 0 && y >= 0 && static_cast<unsigned int>(x) < size.x && static_cast<unsigned int>(y) < size.y) {
        canvas.setPixel({static_cast<unsigned int>(x), static_cast<unsigned int>(y)}, color);
    }
}

void drawLineBresenham(sf::Image& canvas, int x0, int y0, int x1, int y1, sf::Color color) {
    int dx = std::abs(x1 - x0);
    int dy = std::abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;

    while (true) {
        putPixel(canvas, x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void drawCircleMidpoint(sf::Image& canvas, int xc, int yc, int r, sf::Color color) {
    if (r < 0) return;
    if (r == 0) {
        putPixel(canvas, xc, yc, color);
        return;
    }

    auto plot8 = [&](int x, int y) {
        putPixel(canvas, xc + x, yc + y, color);
        putPixel(canvas, xc - x, yc + y, color);
        putPixel(canvas, xc + x, yc - y, color);
        putPixel(canvas, xc - x, yc - y, color);
        putPixel(canvas, xc + y, yc + x, color);
        putPixel(canvas, xc - y, yc + x, color);
        putPixel(canvas, xc + y, yc - x, color);
        putPixel(canvas, xc - y, yc - x, color);
    };

    int x = 0;
    int y = r;
    int p = 1 - r;

    while (x <= y) {
        plot8(x, y);
        x++;
        if (p < 0) {
            p += 2 * x + 1;
        } else {
            y--;
            p += 2 * (x - y) + 1;
        }
    }
}

void drawEllipseMidpoint(sf::Image& canvas, int xc, int yc, int rx, int ry, sf::Color color) {
    if (rx < 0 || ry < 0) return;
    if (rx == 0 && ry == 0) {
        putPixel(canvas, xc, yc, color);
        return;
    }

    auto plot4 = [&](int x, int y) {
        putPixel(canvas, xc + x, yc + y, color);
        putPixel(canvas, xc - x, yc + y, color);
        putPixel(canvas, xc + x, yc - y, color);
        putPixel(canvas, xc - x, yc - y, color);
    };

    double rx2 = static_cast<double>(rx) * rx;
    double ry2 = static_cast<double>(ry) * ry;
    double twoRx2 = 2.0 * rx2;
    double twoRy2 = 2.0 * ry2;

    int x = 0;
    int y = ry;
    double dx = 0.0;
    double dy = twoRx2 * y;

    // Vùng 1
    double p1 = ry2 - (rx2 * ry) + (0.25 * rx2);
    while (dx < dy) {
        plot4(x, y);
        x++;
        dx += twoRy2;
        if (p1 < 0) {
            p1 += dx + ry2;
        } else {
            y--;
            dy -= twoRx2;
            p1 += dx - dy + ry2;
        }
    }

    // Vùng 2
    double p2 = ry2 * (x + 0.5) * (x + 0.5) + rx2 * (y - 1.0) * (y - 1.0) - rx2 * ry2;
    while (y >= 0) {
        plot4(x, y);
        y--;
        dy -= twoRx2;
        if (p2 > 0) {
            p2 += rx2 - dy;
        } else {
            x++;
            dx += twoRy2;
            p2 += dx - dy + rx2;
        }
    }
}

void scanlineFill(sf::Image& canvas, const std::vector<sf::Vector2i>& vertices, sf::Color color) {
    if (vertices.size() < 3) return;

    int height = static_cast<int>(canvas.getSize().y);
    int minY = height, maxY = 0;

    for (const auto& v : vertices) {
        if (v.y < minY) minY = v.y;
        if (v.y > maxY) maxY = v.y;
    }
    minY = std::max(0, minY);
    maxY = std::min(height - 1, maxY);

    for (int y = minY; y <= maxY; ++y) {
        std::vector<int> nodes;
        size_t n = vertices.size();
        for (size_t i = 0; i < n; ++i) {
            sf::Vector2i p1 = vertices[i];
            sf::Vector2i p2 = vertices[(i + 1) % n];

            if ((p1.y <= y && p2.y > y) || (p2.y <= y && p1.y > y)) {
                int x = static_cast<int>(p1.x + static_cast<double>(y - p1.y) * (p2.x - p1.x) / (p2.y - p1.y));
                nodes.push_back(x);
            }
        }

        std::sort(nodes.begin(), nodes.end());
        for (size_t i = 0; i + 1 < nodes.size(); i += 2) {
            for (int x = nodes[i]; x <= nodes[i + 1]; ++x) {
                putPixel(canvas, x, y, color);
            }
        }
    }
}

} // namespace Algorithms