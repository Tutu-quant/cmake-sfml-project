#include "Scene.h"

void Scene::addShape(std::unique_ptr<Shape> shape) {
    shapes.push_back(std::move(shape));
    selectedIndex = static_cast<int>(shapes.size()) - 1;
}

bool Scene::selectAt(const sf::Vector2f& p) {
    for (int i = static_cast<int>(shapes.size()) - 1; i >= 0; --i) {
        if (shapes[i]->hitTest(p)) {
            selectedIndex = i;
            return true;
        }
    }
    selectedIndex = -1;
    return false;
}

void Scene::deselect() {
    selectedIndex = -1;
}

void Scene::deleteSelected() {
    if (selectedIndex >= 0 && selectedIndex < static_cast<int>(shapes.size())) {
        shapes.erase(shapes.begin() + selectedIndex);
        selectedIndex = -1;
    }
}

void Scene::transformSelected(const Transform2D::Matrix3x3& mat) {
    if (selectedIndex >= 0 && selectedIndex < static_cast<int>(shapes.size())) {
        shapes[selectedIndex]->transform(mat);
    }
}

void Scene::toggleFillSelected() {
    if (selectedIndex >= 0 && selectedIndex < static_cast<int>(shapes.size())) {
        shapes[selectedIndex]->filled = !shapes[selectedIndex]->filled;
    }
}

bool Scene::hasSelection() const {
    return selectedIndex >= 0 && selectedIndex < static_cast<int>(shapes.size());
}

void Scene::render(sf::Image& canvas, const Clipping::ClipRect* clipRect) const {
    for (int i = 0; i < static_cast<int>(shapes.size()); ++i) {
        shapes[i]->draw(canvas, clipRect, i == selectedIndex);
    }

    // Cắt xén phần thừa cho các hình cong (Circle, Ellipse) nằm ngoài khung cắt
    if (clipRect) {
        auto size = canvas.getSize();
        for (unsigned int y = 0; y < size.y; ++y) {
            for (unsigned int x = 0; x < size.x; ++x) {
                if (x < clipRect->xMin || x > clipRect->xMax ||
                    y < clipRect->yMin || y > clipRect->yMax) {
                    canvas.setPixel({x, y}, sf::Color::Transparent);
                }
            }
        }
    }
}

void Scene::clear() {
    shapes.clear();
    selectedIndex = -1;
}

Scene::Snapshot Scene::createSnapshot() const {
    Snapshot snap;
    snap.reserve(shapes.size());
    for (const auto& s : shapes) {
        snap.push_back(s->clone());
    }
    return snap;
}

void Scene::restoreSnapshot(const Snapshot& snapshot) {
    shapes.clear();
    shapes.reserve(snapshot.size());
    for (const auto& s : snapshot) {
        shapes.push_back(s->clone());
    }
    selectedIndex = -1;
}

const std::vector<std::unique_ptr<Shape>>& Scene::getShapes() const {
    return shapes;
}