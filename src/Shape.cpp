#include "Shape.h"
#include "Algorithms.h"
#include <cmath>
#include <algorithm>
#include <string>
#include <cstdint>

namespace {

float pointToSegmentDist(const sf::Vector2f& p, const sf::Vector2f& a, const sf::Vector2f& b) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float lenSq = dx * dx + dy * dy;
    if (lenSq < 1e-6f) {
        return std::hypot(p.x - a.x, p.y - a.y);
    }
    float t = std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / lenSq, 0.f, 1.f);
    float projX = a.x + t * dx;
    float projY = a.y + t * dy;
    return std::hypot(p.x - projX, p.y - projY);
}

bool pointInPolygon(const sf::Vector2f& p, const std::vector<sf::Vector2f>& verts) {
    bool inside = false;
    size_t n = verts.size();
    for (size_t i = 0, j = n - 1; i < n; j = i++) {
        bool intersect = ((verts[i].y > p.y) != (verts[j].y > p.y)) &&
                         (p.x < (verts[j].x - verts[i].x) * (p.y - verts[i].y) /
                                (verts[j].y - verts[i].y + 1e-6f) + verts[i].x);
        if (intersect) inside = !inside;
    }
    return inside;
}

void drawHandle(sf::Image& canvas, const sf::Vector2f& p) {
    Algorithms::drawCircleMidpoint(
        canvas, static_cast<int>(std::round(p.x)), static_cast<int>(std::round(p.y)), 3, sf::Color::White);
}

} // namespace

// ================= LineShape =================
LineShape::LineShape(sf::Vector2f start, sf::Vector2f end, sf::Color c)
    : Shape(c, false), p0(start), p1(end) {}

void LineShape::draw(sf::Image& canvas, const Clipping::ClipRect* clipRect, bool selected) const {
    sf::Vector2f a = p0, b = p1;
    if (clipRect && !Clipping::cohenSutherland(*clipRect, a, b)) return;

    Algorithms::drawLineBresenham(
        canvas,
        static_cast<int>(std::round(a.x)), static_cast<int>(std::round(a.y)),
        static_cast<int>(std::round(b.x)), static_cast<int>(std::round(b.y)),
        color);

    if (selected) {
        drawHandle(canvas, p0);
        drawHandle(canvas, p1);
    }
}

void LineShape::transform(const Transform2D::Matrix3x3& mat) {
    p0 = Transform2D::apply(mat, p0);
    p1 = Transform2D::apply(mat, p1);
}

bool LineShape::hitTest(const sf::Vector2f& p, float tolerance) const {
    return pointToSegmentDist(p, p0, p1) <= tolerance;
}

std::unique_ptr<Shape> LineShape::clone() const {
    return std::make_unique<LineShape>(*this);
}

void LineShape::serialize(std::ostream& os) const {
    os << "LINE " << (int)color.r << " " << (int)color.g << " " << (int)color.b << " " << (int)color.a
       << " " << (filled ? 1 : 0) << " " << p0.x << " " << p0.y << " " << p1.x << " " << p1.y << "\n";
}

// ================= CircleShape =================
CircleShape::CircleShape(sf::Vector2f cPos, float r, sf::Color c)
    : Shape(c, false), center(cPos), radius(r) {}

void CircleShape::draw(sf::Image& canvas, const Clipping::ClipRect* /*clipRect*/, bool selected) const {
    Algorithms::drawCircleMidpoint(
        canvas,
        static_cast<int>(std::round(center.x)),
        static_cast<int>(std::round(center.y)),
        static_cast<int>(std::round(radius)),
        color);

    if (selected) {
        drawHandle(canvas, center);
        drawHandle(canvas, {center.x + radius, center.y});
        drawHandle(canvas, {center.x - radius, center.y});
        drawHandle(canvas, {center.x, center.y + radius});
        drawHandle(canvas, {center.x, center.y - radius});
    }
}

void CircleShape::transform(const Transform2D::Matrix3x3& mat) {
    sf::Vector2f newCenter = Transform2D::apply(mat, center);
    sf::Vector2f edgePt = Transform2D::apply(mat, {center.x + radius, center.y});
    center = newCenter;
    radius = std::hypot(edgePt.x - newCenter.x, edgePt.y - newCenter.y);
}

bool CircleShape::hitTest(const sf::Vector2f& p, float tolerance) const {
    float d = std::hypot(p.x - center.x, p.y - center.y);
    return std::abs(d - radius) <= tolerance;
}

std::unique_ptr<Shape> CircleShape::clone() const {
    return std::make_unique<CircleShape>(*this);
}

void CircleShape::serialize(std::ostream& os) const {
    os << "CIRCLE " << (int)color.r << " " << (int)color.g << " " << (int)color.b << " " << (int)color.a
       << " " << (filled ? 1 : 0) << " " << center.x << " " << center.y << " " << radius << "\n";
}

// ================= EllipseShape =================
EllipseShape::EllipseShape(sf::Vector2f cPos, float radiusX, float radiusY, sf::Color c)
    : Shape(c, false), center(cPos), rx(radiusX), ry(radiusY) {}

void EllipseShape::draw(sf::Image& canvas, const Clipping::ClipRect* /*clipRect*/, bool selected) const {
    Algorithms::drawEllipseMidpoint(
        canvas,
        static_cast<int>(std::round(center.x)),
        static_cast<int>(std::round(center.y)),
        static_cast<int>(std::round(rx)),
        static_cast<int>(std::round(ry)),
        color);

    if (selected) {
        drawHandle(canvas, center);
        drawHandle(canvas, {center.x + rx, center.y});
        drawHandle(canvas, {center.x - rx, center.y});
        drawHandle(canvas, {center.x, center.y + ry});
        drawHandle(canvas, {center.x, center.y - ry});
    }
}

void EllipseShape::transform(const Transform2D::Matrix3x3& mat) {
    sf::Vector2f newCenter = Transform2D::apply(mat, center);
    sf::Vector2f ptX = Transform2D::apply(mat, {center.x + rx, center.y});
    sf::Vector2f ptY = Transform2D::apply(mat, {center.x, center.y + ry});
    center = newCenter;
    rx = std::hypot(ptX.x - newCenter.x, ptX.y - newCenter.y);
    ry = std::hypot(ptY.x - newCenter.x, ptY.y - newCenter.y);
}

bool EllipseShape::hitTest(const sf::Vector2f& p, float tolerance) const {
    if (rx < 1.f || ry < 1.f) return false;
    float nx = (p.x - center.x) / rx;
    float ny = (p.y - center.y) / ry;
    float val = nx * nx + ny * ny;
    float avgR = (rx + ry) * 0.5f;
    float margin = tolerance / std::max(avgR, 1.f);
    return std::abs(std::sqrt(val) - 1.f) <= margin;
}

std::unique_ptr<Shape> EllipseShape::clone() const {
    return std::make_unique<EllipseShape>(*this);
}

void EllipseShape::serialize(std::ostream& os) const {
    os << "ELLIPSE " << (int)color.r << " " << (int)color.g << " " << (int)color.b << " " << (int)color.a
       << " " << (filled ? 1 : 0) << " " << center.x << " " << center.y << " " << rx << " " << ry << "\n";
}

// ================= PolygonShape =================
PolygonShape::PolygonShape(std::vector<sf::Vector2f> verts, sf::Color c, bool isFilled)
    : Shape(c, isFilled), vertices(std::move(verts)) {}

std::unique_ptr<PolygonShape> PolygonShape::createRectangle(
    sf::Vector2f p0, sf::Vector2f p1, sf::Color c, bool isFilled) {
    std::vector<sf::Vector2f> rectVerts = {
        {p0.x, p0.y}, {p1.x, p0.y}, {p1.x, p1.y}, {p0.x, p1.y}
    };
    return std::make_unique<PolygonShape>(std::move(rectVerts), c, isFilled);
}

void PolygonShape::draw(sf::Image& canvas, const Clipping::ClipRect* clipRect, bool selected) const {
    if (vertices.size() < 2) return;

    std::vector<sf::Vector2f> pts = clipRect
        ? Clipping::sutherlandHodgman(*clipRect, vertices)
        : vertices;

    if (pts.size() < 2) return;

    if (filled && pts.size() >= 3) {
        std::vector<sf::Vector2i> intPts;
        intPts.reserve(pts.size());
        for (const auto& v : pts) {
            intPts.push_back({static_cast<int>(std::round(v.x)), static_cast<int>(std::round(v.y))});
        }
        sf::Color fillColor(color.r, color.g, color.b, 160);
        Algorithms::scanlineFill(canvas, intPts, fillColor);
    }

    for (size_t i = 0; i < pts.size(); ++i) {
        const auto& a = pts[i];
        const auto& b = pts[(i + 1) % pts.size()];
        Algorithms::drawLineBresenham(
            canvas,
            static_cast<int>(std::round(a.x)), static_cast<int>(std::round(a.y)),
            static_cast<int>(std::round(b.x)), static_cast<int>(std::round(b.y)),
            color);
    }

    if (selected) {
        for (const auto& v : vertices) {
            drawHandle(canvas, v);
        }
    }
}

void PolygonShape::transform(const Transform2D::Matrix3x3& mat) {
    Transform2D::applyToPolygon(mat, vertices);
}

bool PolygonShape::hitTest(const sf::Vector2f& p, float tolerance) const {
    if (vertices.size() < 2) return false;
    for (size_t i = 0; i < vertices.size(); ++i) {
        if (pointToSegmentDist(p, vertices[i], vertices[(i + 1) % vertices.size()]) <= tolerance) {
            return true;
        }
    }
    if (filled && vertices.size() >= 3) {
        return pointInPolygon(p, vertices);
    }
    return false;
}

std::unique_ptr<Shape> PolygonShape::clone() const {
    return std::make_unique<PolygonShape>(*this);
}

void PolygonShape::serialize(std::ostream& os) const {
    os << "POLYGON " << (int)color.r << " " << (int)color.g << " " << (int)color.b << " " << (int)color.a
       << " " << (filled ? 1 : 0) << " " << vertices.size();
    for (const auto& v : vertices) {
        os << " " << v.x << " " << v.y;
    }
    os << "\n";
}

// ================= Deserialize =================
std::unique_ptr<Shape> Shape::deserialize(std::istream& is) {
    std::string type;
    if (!(is >> type)) return nullptr;

    int r, g, b, a, isFilled;
    if (!(is >> r >> g >> b >> a >> isFilled)) return nullptr;
    sf::Color c(static_cast<std::uint8_t>(r), static_cast<std::uint8_t>(g),
                static_cast<std::uint8_t>(b), static_cast<std::uint8_t>(a));

    if (type == "LINE") {
        float x0, y0, x1, y1;
        if (is >> x0 >> y0 >> x1 >> y1)
            return std::make_unique<LineShape>(sf::Vector2f{x0, y0}, sf::Vector2f{x1, y1}, c);
    } else if (type == "CIRCLE") {
        float cx, cy, rad;
        if (is >> cx >> cy >> rad)
            return std::make_unique<CircleShape>(sf::Vector2f{cx, cy}, rad, c);
    } else if (type == "ELLIPSE") {
        float cx, cy, rx, ry;
        if (is >> cx >> cy >> rx >> ry)
            return std::make_unique<EllipseShape>(sf::Vector2f{cx, cy}, rx, ry, c);
    } else if (type == "POLYGON") {
        size_t count;
        if (is >> count) {
            std::vector<sf::Vector2f> verts;
            verts.reserve(count);
            for (size_t i = 0; i < count; ++i) {
                float vx, vy;
                if (is >> vx >> vy) verts.push_back({vx, vy});
            }
            return std::make_unique<PolygonShape>(std::move(verts), c, isFilled != 0);
        }
    }
    return nullptr;
}