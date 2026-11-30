#include "Transform2D.h"
#include <cmath>

namespace Transform2D {

constexpr float PI = 3.14159265358979323846f;

Matrix3x3 identity() {
    return {{
        {1.f, 0.f, 0.f},
        {0.f, 1.f, 0.f},
        {0.f, 0.f, 1.f}
    }};
}

Matrix3x3 multiply(const Matrix3x3& a, const Matrix3x3& b) {
    Matrix3x3 res{};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            res.m[i][j] = a.m[i][0] * b.m[0][j] +
                          a.m[i][1] * b.m[1][j] +
                          a.m[i][2] * b.m[2][j];
        }
    }
    return res;
}

sf::Vector2f apply(const Matrix3x3& mat, const sf::Vector2f& p) {
    float x = mat.m[0][0] * p.x + mat.m[0][1] * p.y + mat.m[0][2];
    float y = mat.m[1][0] * p.x + mat.m[1][1] * p.y + mat.m[1][2];
    return {x, y};
}

void applyToPolygon(const Matrix3x3& mat, std::vector<sf::Vector2f>& vertices) {
    for (auto& v : vertices) {
        v = apply(mat, v);
    }
}

Matrix3x3 translate(float dx, float dy) {
    return {{
        {1.f, 0.f, dx},
        {0.f, 1.f, dy},
        {0.f, 0.f, 1.f}
    }};
}

Matrix3x3 rotate(float angleDegrees) {
    float rad = angleDegrees * PI / 180.f;
    float c = std::cos(rad);
    float s = std::sin(rad);
    return {{
        {c, -s, 0.f},
        {s,  c, 0.f},
        {0.f, 0.f, 1.f}
    }};
}

Matrix3x3 rotateAround(float angleDegrees, float px, float py) {
    // T(px, py) * R(theta) * T(-px, -py)
    return multiply(translate(px, py), multiply(rotate(angleDegrees), translate(-px, -py)));
}

Matrix3x3 scale(float sx, float sy) {
    return {{
        {sx,  0.f, 0.f},
        {0.f, sy,  0.f},
        {0.f, 0.f, 1.f}
    }};
}

Matrix3x3 scaleAround(float sx, float sy, float px, float py) {
    // T(px, py) * S(sx, sy) * T(-px, -py)
    return multiply(translate(px, py), multiply(scale(sx, sy), translate(-px, -py)));
}

Matrix3x3 reflectHorizontalAxis(float y0) {
    return scaleAround(1.f, -1.f, 0.f, y0);
}

Matrix3x3 reflectVerticalAxis(float x0) {
    return scaleAround(-1.f, 1.f, x0, 0.f);
}

Matrix3x3 reflectPoint(float x0, float y0) {
    return scaleAround(-1.f, -1.f, x0, y0);
}

Matrix3x3 shear(float shx, float shy) {
    return {{
        {1.f, shx, 0.f},
        {shy, 1.f, 0.f},
        {0.f, 0.f, 1.f}
    }};
}

Matrix3x3 shearAround(float shx, float shy, float px, float py) {
    return multiply(translate(px, py), multiply(shear(shx, shy), translate(-px, -py)));
}

} // namespace Transform2D