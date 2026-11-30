#pragma once
#include <SFML/Graphics.hpp>
#include <memory>
#include <vector>
#include "Shape.h"

class Scene {
public:
    using Snapshot = std::vector<std::unique_ptr<Shape>>;

    void addShape(std::unique_ptr<Shape> shape);
    bool selectAt(const sf::Vector2f& p);
    void deselect();
    void deleteSelected();
    void transformSelected(const Transform2D::Matrix3x3& mat);
    void toggleFillSelected();
    bool hasSelection() const;

    void render(sf::Image& canvas, const Clipping::ClipRect* clipRect) const;
    void clear();

    Snapshot createSnapshot() const;
    void restoreSnapshot(const Snapshot& snapshot);
    const std::vector<std::unique_ptr<Shape>>& getShapes() const;

private:
    std::vector<std::unique_ptr<Shape>> shapes;
    int selectedIndex = -1;
};