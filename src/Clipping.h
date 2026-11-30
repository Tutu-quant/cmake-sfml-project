#pragma once
#include <SFML/Graphics.hpp>
#include <vector>

namespace Clipping {

struct ClipRect {
    float xMin;
    float yMin;
    float xMax;
    float yMax;
};

// 1. Cắt đoạn thẳng (Cohen-Sutherland)
// Trả về true nếu có phần nằm trong khung và cập nhật p0, p1
bool cohenSutherland(const ClipRect& rect, sf::Vector2f& p0, sf::Vector2f& p1);

// 2. Cắt đa giác (Sutherland-Hodgman)
// Trả về danh sách đỉnh mới nằm bên trong khung
std::vector<sf::Vector2f> sutherlandHodgman(const ClipRect& rect, const std::vector<sf::Vector2f>& polygon);

} // namespace Clipping