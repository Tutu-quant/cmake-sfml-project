#include "History.h"

void History::saveState(const Scene& scene) {
    undoStack.push_back(scene.createSnapshot());
    if (undoStack.size() > maxHistory) {
        undoStack.erase(undoStack.begin());
    }
    redoStack.clear();
}

bool History::undo(Scene& scene) {
    if (undoStack.empty()) return false;
    redoStack.push_back(scene.createSnapshot());
    scene.restoreSnapshot(undoStack.back());
    undoStack.pop_back();
    return true;
}

bool History::redo(Scene& scene) {
    if (redoStack.empty()) return false;
    undoStack.push_back(scene.createSnapshot());
    scene.restoreSnapshot(redoStack.back());
    redoStack.pop_back();
    return true;
}

void History::clear() {
    undoStack.clear();
    redoStack.clear();
}