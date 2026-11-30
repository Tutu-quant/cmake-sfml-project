#pragma once
#include <SFML/Graphics.hpp>
#include <vector>

namespace Transform2D {

struct Matrix3x3 {
    float m[3][3];
};

// Ma trận đơn vị và phép nhân ma trận
Matrix3x3 identity();
Matrix3x3 multiply(const Matrix3x3& a, const Matrix3x3& b);

// Áp dụng ma trận lên 1 điểm hoặc 1 đa giác
sf::Vector2f apply(const Matrix3x3& mat, const sf::Vector2f& p);
void applyToPolygon(const Matrix3x3& mat, std::vector<sf::Vector2f>& vertices);

// 1. Tịnh tiến
Matrix3x3 translate(float dx, float dy);

// 2. Quay quanh gốc tọa độ và quay quanh điểm bất kỳ (px, py)
Matrix3x3 rotate(float angleDegrees);
Matrix3x3 rotateAround(float angleDegrees, float px, float py);

// 3. Co dãn quanh gốc tọa độ và co dãn quanh điểm bất kỳ (px, py)
Matrix3x3 scale(float sx, float sy);
Matrix3x3 scaleAround(float sx, float sy, float px, float py);

// 4. Đối xứng (qua đường ngang y = y0, đường dọc x = x0, và tâm (x0, y0))
Matrix3x3 reflectHorizontalAxis(float y0);
Matrix3x3 reflectVerticalAxis(float x0);
Matrix3x3 reflectPoint(float x0, float y0);

// 5. Biến dạng (Shearing) quanh điểm (px, py)
Matrix3x3 shear(float shx, float shy);
Matrix3x3 shearAround(float shx, float shy, float px, float py);

} // namespace Transform2D