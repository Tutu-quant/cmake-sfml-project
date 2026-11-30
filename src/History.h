#pragma once
#include <vector>
#include "Scene.h"

class History {
public:
    explicit History(size_t maxStates = 50) : maxHistory(maxStates) {}

    void saveState(const Scene& scene);
    bool undo(Scene& scene);
    bool redo(Scene& scene);
    void clear();

private:
    std::vector<Scene::Snapshot> undoStack;
    std::vector<Scene::Snapshot> redoStack;
    size_t maxHistory;
};