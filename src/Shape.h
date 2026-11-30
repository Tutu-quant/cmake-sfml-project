#pragma once
#include <SFML/Graphics.hpp>
#include <iostream>
#include <memory>
#include <vector>
#include "Transform2D.h"
#include "Clipping.h"

class Shape {
public:
    sf::Color color = sf::Color::White;
    bool filled = false;

    explicit Shape(sf::Color c = sf::Color::White, bool isFilled = false)
        : color(c), filled(isFilled) {}
    virtual ~Shape() = default;

    virtual void draw(sf::Image& canvas, const Clipping::ClipRect* clipRect, bool selected) const = 0;
    virtual void transform(const Transform2D::Matrix3x3& mat) = 0;
    virtual bool hitTest(const sf::Vector2f& p, float tolerance = 8.f) const = 0;
    virtual std::unique_ptr<Shape> clone() const = 0;
    virtual void serialize(std::ostream& os) const = 0;

    static std::unique_ptr<Shape> deserialize(std::istream& is);
};

class LineShape : public Shape {
public:
    sf::Vector2f p0, p1;

    LineShape(sf::Vector2f start, sf::Vector2f end, sf::Color c = sf::Color::Red);
    void draw(sf::Image& canvas, const Clipping::ClipRect* clipRect, bool selected) const override;
    void transform(const Transform2D::Matrix3x3& mat) override;
    bool hitTest(const sf::Vector2f& p, float tolerance = 8.f) const override;
    std::unique_ptr<Shape> clone() const override;
    void serialize(std::ostream& os) const override;
};

class CircleShape : public Shape {
public:
    sf::Vector2f center;
    float radius;

    CircleShape(sf::Vector2f cPos, float r, sf::Color c = sf::Color::Yellow);
    void draw(sf::Image& canvas, const Clipping::ClipRect* clipRect, bool selected) const override;
    void transform(const Transform2D::Matrix3x3& mat) override;
    bool hitTest(const sf::Vector2f& p, float tolerance = 8.f) const override;
    std::unique_ptr<Shape> clone() const override;
    void serialize(std::ostream& os) const override;
};

class EllipseShape : public Shape {
public:
    sf::Vector2f center;
    float rx, ry;

    EllipseShape(sf::Vector2f cPos, float radiusX, float radiusY, sf::Color c = sf::Color::Cyan);
    void draw(sf::Image& canvas, const Clipping::ClipRect* clipRect, bool selected) const override;
    void transform(const Transform2D::Matrix3x3& mat) override;
    bool hitTest(const sf::Vector2f& p, float tolerance = 8.f) const override;
    std::unique_ptr<Shape> clone() const override;
    void serialize(std::ostream& os) const override;
};

class PolygonShape : public Shape {
public:
    std::vector<sf::Vector2f> vertices;

    PolygonShape(std::vector<sf::Vector2f> verts, sf::Color c = sf::Color(255, 140, 0), bool isFilled = true);

    static std::unique_ptr<PolygonShape> createRectangle(
        sf::Vector2f p0, sf::Vector2f p1, sf::Color c = sf::Color::Magenta, bool isFilled = false);

    void draw(sf::Image& canvas, const Clipping::ClipRect* clipRect, bool selected) const override;
    void transform(const Transform2D::Matrix3x3& mat) override;
    bool hitTest(const sf::Vector2f& p, float tolerance = 8.f) const override;
    std::unique_ptr<Shape> clone() const override;
    void serialize(std::ostream& os) const override;
};