#include "Storage.h"
#include <fstream>

namespace Storage {

bool saveToFile(const Scene& scene, const std::string& filename) {
    std::ofstream out(filename);
    if (!out.is_open()) return false;

    for (const auto& shape : scene.getShapes()) {
        shape->serialize(out);
    }
    return true;
}

bool loadFromFile(Scene& scene, const std::string& filename) {
    std::ifstream in(filename);
    if (!in.is_open()) return false;

    scene.clear();
    while (auto shape = Shape::deserialize(in)) {
        scene.addShape(std::move(shape));
    }
    scene.deselect();
    return true;
}

} // namespace Storage