#include "Clipping.h"

namespace Clipping {

namespace {
    constexpr int INSIDE = 0; // 0000
    constexpr int LEFT   = 1; // 0001
    constexpr int RIGHT  = 2; // 0010
    constexpr int BOTTOM = 4; // 0100
    constexpr int TOP    = 8; // 1000

    int computeOutCode(const ClipRect& r, const sf::Vector2f& p) {
        int code = INSIDE;
        if (p.x < r.xMin)      code |= LEFT;
        else if (p.x > r.xMax) code |= RIGHT;
        if (p.y < r.yMin)      code |= TOP;
        else if (p.y > r.yMax) code |= BOTTOM;
        return code;
    }

    enum class Edge { Left, Right, Top, Bottom };

    bool isInside(const sf::Vector2f& p, const ClipRect& r, Edge edge) {
        switch (edge) {
            case Edge::Left:   return p.x >= r.xMin;
            case Edge::Right:  return p.x <= r.xMax;
            case Edge::Top:    return p.y >= r.yMin;
            case Edge::Bottom: return p.y <= r.yMax;
        }
        return false;
    }

    sf::Vector2f intersect(const sf::Vector2f& p1, const sf::Vector2f& p2, const ClipRect& r, Edge edge) {
        float dx = p2.x - p1.x;
        float dy = p2.y - p1.y;
        switch (edge) {
            case Edge::Left: {
                float t = (r.xMin - p1.x) / dx;
                return {r.xMin, p1.y + t * dy};
            }
            case Edge::Right: {
                float t = (r.xMax - p1.x) / dx;
                return {r.xMax, p1.y + t * dy};
            }
            case Edge::Top: {
                float t = (r.yMin - p1.y) / dy;
                return {p1.x + t * dx, r.yMin};
            }
            case Edge::Bottom: {
                float t = (r.yMax - p1.y) / dy;
                return {p1.x + t * dx, r.yMax};
            }
        }
        return p1;
    }

    std::vector<sf::Vector2f> clipAgainstEdge(const std::vector<sf::Vector2f>& input, const ClipRect& r, Edge edge) {
        std::vector<sf::Vector2f> output;
        if (input.empty()) return output;

        sf::Vector2f prev = input.back();
        bool prevIn = isInside(prev, r, edge);

        for (const auto& curr : input) {
            bool currIn = isInside(curr, r, edge);
            if (currIn) {
                if (!prevIn) {
                    output.push_back(intersect(prev, curr, r, edge));
                }
                output.push_back(curr);
            } else if (prevIn) {
                output.push_back(intersect(prev, curr, r, edge));
            }
            prev = curr;
            prevIn = currIn;
        }
        return output;
    }
}

bool cohenSutherland(const ClipRect& rect, sf::Vector2f& p0, sf::Vector2f& p1) {
    int code0 = computeOutCode(rect, p0);
    int code1 = computeOutCode(rect, p1);

    while (true) {
        if ((code0 | code1) == 0) {
            return true; // Cả 2 đầu mút đều nằm trong
        }
        if ((code0 & code1) != 0) {
            return false; // Nằm hẳn ngoài cùng 1 phía
        }

        int codeOut = code0 ? code0 : code1;
        sf::Vector2f p;

        if (codeOut & TOP) {
            p.x = p0.x + (p1.x - p0.x) * (rect.yMin - p0.y) / (p1.y - p0.y);
            p.y = rect.yMin;
        } else if (codeOut & BOTTOM) {
            p.x = p0.x + (p1.x - p0.x) * (rect.yMax - p0.y) / (p1.y - p0.y);
            p.y = rect.yMax;
        } else if (codeOut & RIGHT) {
            p.y = p0.y + (p1.y - p0.y) * (rect.xMax - p0.x) / (p1.x - p0.x);
            p.x = rect.xMax;
        } else if (codeOut & LEFT) {
            p.y = p0.y + (p1.y - p0.y) * (rect.xMin - p0.x) / (p1.x - p0.x);
            p.x = rect.xMin;
        }

        if (codeOut == code0) {
            p0 = p;
            code0 = computeOutCode(rect, p0);
        } else {
            p1 = p;
            code1 = computeOutCode(rect, p1);
        }
    }
}

std::vector<sf::Vector2f> sutherlandHodgman(const ClipRect& rect, const std::vector<sf::Vector2f>& polygon) {
    std::vector<sf::Vector2f> result = polygon;
    result = clipAgainstEdge(result, rect, Edge::Left);
    result = clipAgainstEdge(result, rect, Edge::Right);
    result = clipAgainstEdge(result, rect, Edge::Top);
    result = clipAgainstEdge(result, rect, Edge::Bottom);
    return result;
}

} // namespace Clipping