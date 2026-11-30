#pragma once
#include <string>
#include "Scene.h"

namespace Storage {
    bool saveToFile(const Scene& scene, const std::string& filename);
    bool loadFromFile(Scene& scene, const std::string& filename);
}