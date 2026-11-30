#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Algorithms.h"
#include "Clipping.h"
#include "History.h"
#include "Scene.h"
#include "Storage.h"
#include "Transform2D.h"
#include "UI.h"

namespace {

constexpr unsigned int WINDOW_WIDTH = 1000;
constexpr unsigned int WINDOW_HEIGHT = 650;
constexpr const char* DRAWING_FILE = "drawing.cad";

void drawGrid(sf::RenderWindow& window) {
    sf::VertexArray grid(sf::PrimitiveType::Lines);
    for (unsigned int x = 0; x <= WINDOW_WIDTH; x += 25) {
        grid.append(sf::Vertex{{static_cast<float>(x), Toolbar::HEIGHT}, sf::Color(50, 50, 55)});
        grid.append(sf::Vertex{{static_cast<float>(x), static_cast<float>(WINDOW_HEIGHT)}, sf::Color(50, 50, 55)});
    }
    for (unsigned int y = static_cast<unsigned int>(Toolbar::HEIGHT); y <= WINDOW_HEIGHT; y += 25) {
        grid.append(sf::Vertex{{0.f, static_cast<float>(y)}, sf::Color(50, 50, 55)});
        grid.append(sf::Vertex{{static_cast<float>(WINDOW_WIDTH), static_cast<float>(y)}, sf::Color(50, 50, 55)});
    }
    window.draw(grid);
}

void drawAxes(sf::RenderWindow& window) {
    const float centerX = WINDOW_WIDTH * 0.5f;
    const float centerY = (WINDOW_HEIGHT + Toolbar::HEIGHT) * 0.5f;
    sf::VertexArray axes(sf::PrimitiveType::Lines);
    axes.append(sf::Vertex{{0.f, centerY}, sf::Color::Green});
    axes.append(sf::Vertex{{static_cast<float>(WINDOW_WIDTH), centerY}, sf::Color::Green});
    axes.append(sf::Vertex{{centerX, Toolbar::HEIGHT}, sf::Color::Blue});
    axes.append(sf::Vertex{{centerX, static_cast<float>(WINDOW_HEIGHT)}, sf::Color::Blue});
    window.draw(axes);
}

void drawClipRect(sf::Image& canvas, const Clipping::ClipRect& rect, sf::Color color) {
    const int left = static_cast<int>(rect.xMin);
    const int top = static_cast<int>(rect.yMin);
    const int right = static_cast<int>(rect.xMax);
    const int bottom = static_cast<int>(rect.yMax);
    Algorithms::drawLineBresenham(canvas, left, top, right, top, color);
    Algorithms::drawLineBresenham(canvas, right, top, right, bottom, color);
    Algorithms::drawLineBresenham(canvas, right, bottom, left, bottom, color);
    Algorithms::drawLineBresenham(canvas, left, bottom, left, top, color);
}

std::string modeName(ToolMode mode) {
    switch (mode) {
        case ToolMode::Select: return "Select";
        case ToolMode::Line: return "Line";
        case ToolMode::Circle: return "Circle";
        case ToolMode::Ellipse: return "Ellipse";
        case ToolMode::Rectangle: return "Rectangle";
        case ToolMode::Polygon: return "Polygon";
        case ToolMode::ClipBox: return "ClipBox";
    }
    return "Unknown";
}

} // namespace

int main() {
    sf::RenderWindow window(
        sf::VideoMode({WINDOW_WIDTH, WINDOW_HEIGHT}),
        "MiniCAD 2D - Computer Graphics");

    sf::Image canvas({WINDOW_WIDTH, WINDOW_HEIGHT}, sf::Color::Transparent);
    sf::Texture canvasTexture(canvas);
    sf::Sprite canvasSprite(canvasTexture);

    Scene scene;
    History history;
    Toolbar toolbar;
    ToolMode mode = ToolMode::Line;
    sf::Color activeColor = sf::Color::Red;
    bool isDrawing = false;
    bool isDragging = false;
    bool clipEnabled = false;
    sf::Vector2f startPoint;
    sf::Vector2f lastMousePos;
    sf::Vector2f mousePos;
    sf::Vector2f pivot(WINDOW_WIDTH * 0.5f, (WINDOW_HEIGHT + Toolbar::HEIGHT) * 0.5f);
    std::vector<sf::Vector2f> draftPolygon;
    Clipping::ClipRect clipBox{250.f, 150.f, 750.f, 520.f};

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                continue;
            }

            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->control) {
                    if (key->code == sf::Keyboard::Key::Z) {
                        history.undo(scene);
                    } else if (key->code == sf::Keyboard::Key::Y) {
                        history.redo(scene);
                    } else if (key->code == sf::Keyboard::Key::S) {
                        if (!Storage::saveToFile(scene, DRAWING_FILE)) {
                            std::cerr << "Could not save drawing to " << DRAWING_FILE << '\n';
                        }
                    } else if (key->code == sf::Keyboard::Key::O) {
                        history.saveState(scene);
                        if (!Storage::loadFromFile(scene, DRAWING_FILE)) {
                            std::cerr << "Could not load drawing from " << DRAWING_FILE << '\n';
                        }
                    }
                    continue;
                }

                const ToolMode previousMode = mode;
                if (key->code == sf::Keyboard::Key::Num0) mode = ToolMode::Select;
                if (key->code == sf::Keyboard::Key::Num1) mode = ToolMode::Line;
                if (key->code == sf::Keyboard::Key::Num2) mode = ToolMode::Circle;
                if (key->code == sf::Keyboard::Key::Num3) mode = ToolMode::Ellipse;
                if (key->code == sf::Keyboard::Key::Num4) mode = ToolMode::Rectangle;
                if (key->code == sf::Keyboard::Key::Num5) mode = ToolMode::Polygon;
                if (key->code == sf::Keyboard::Key::Num6) mode = ToolMode::ClipBox;
                if (mode != previousMode) {
                    isDrawing = false;
                    draftPolygon.clear();
                }

                if (key->code == sf::Keyboard::Key::Escape) {
                    isDrawing = false;
                    draftPolygon.clear();
                }
                if (key->code == sf::Keyboard::Key::Enter &&
                    mode == ToolMode::Polygon && draftPolygon.size() >= 3) {
                    history.saveState(scene);
                    scene.addShape(std::make_unique<PolygonShape>(draftPolygon, activeColor, true));
                    draftPolygon.clear();
                }
                if ((key->code == sf::Keyboard::Key::Delete ||
                     key->code == sf::Keyboard::Key::Backspace) && scene.hasSelection()) {
                    history.saveState(scene);
                    scene.deleteSelected();
                }
                if (key->code == sf::Keyboard::Key::F && scene.hasSelection()) {
                    history.saveState(scene);
                    scene.toggleFillSelected();
                }
                if (key->code == sf::Keyboard::Key::C) {
                    clipEnabled = !clipEnabled;
                }

                auto transformSelected = [&](const Transform2D::Matrix3x3& transform) {
                    if (scene.hasSelection()) {
                        history.saveState(scene);
                        scene.transformSelected(transform);
                    }
                };
                const float centerX = WINDOW_WIDTH * 0.5f;
                const float centerY = (WINDOW_HEIGHT + Toolbar::HEIGHT) * 0.5f;
                if (key->code == sf::Keyboard::Key::W) transformSelected(Transform2D::translate(0.f, -15.f));
                if (key->code == sf::Keyboard::Key::S) transformSelected(Transform2D::translate(0.f, 15.f));
                if (key->code == sf::Keyboard::Key::A) transformSelected(Transform2D::translate(-15.f, 0.f));
                if (key->code == sf::Keyboard::Key::D) transformSelected(Transform2D::translate(15.f, 0.f));
                if (key->code == sf::Keyboard::Key::Q) transformSelected(Transform2D::rotateAround(-15.f, pivot.x, pivot.y));
                if (key->code == sf::Keyboard::Key::E) transformSelected(Transform2D::rotateAround(15.f, pivot.x, pivot.y));
                if (key->code == sf::Keyboard::Key::Equal) transformSelected(Transform2D::scaleAround(1.1f, 1.1f, pivot.x, pivot.y));
                if (key->code == sf::Keyboard::Key::Hyphen) transformSelected(Transform2D::scaleAround(0.9f, 0.9f, pivot.x, pivot.y));
                if (key->code == sf::Keyboard::Key::X) transformSelected(Transform2D::reflectHorizontalAxis(centerY));
                if (key->code == sf::Keyboard::Key::Y) transformSelected(Transform2D::reflectVerticalAxis(centerX));
                if (key->code == sf::Keyboard::Key::O) transformSelected(Transform2D::reflectPoint(centerX, centerY));
                if (key->code == sf::Keyboard::Key::H) transformSelected(Transform2D::shearAround(0.2f, 0.f, pivot.x, pivot.y));
            }

            if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                const sf::Vector2f pos(
                    static_cast<float>(mouse->position.x),
                    static_cast<float>(mouse->position.y));

                if (mouse->button == sf::Mouse::Button::Left && pos.y <= Toolbar::HEIGHT) {
                    const UIEvent uiEvent = toolbar.handleClick(pos);
                    switch (uiEvent.action) {
                        case UIAction::SelectTool:
                            mode = uiEvent.tool;
                            isDrawing = false;
                            draftPolygon.clear();
                            break;
                        case UIAction::ToggleFill:
                            if (scene.hasSelection()) {
                                history.saveState(scene);
                                scene.toggleFillSelected();
                            }
                            break;
                        case UIAction::ToggleClip:
                            clipEnabled = !clipEnabled;
                            break;
                        case UIAction::Undo:
                            history.undo(scene);
                            break;
                        case UIAction::Redo:
                            history.redo(scene);
                            break;
                        case UIAction::Save:
                            if (!Storage::saveToFile(scene, DRAWING_FILE)) {
                                std::cerr << "Could not save drawing to " << DRAWING_FILE << '\n';
                            }
                            break;
                        case UIAction::Load:
                            history.saveState(scene);
                            if (!Storage::loadFromFile(scene, DRAWING_FILE)) {
                                std::cerr << "Could not load drawing from " << DRAWING_FILE << '\n';
                            }
                            break;
                        case UIAction::Clear:
                            history.saveState(scene);
                            scene.clear();
                            break;
                        case UIAction::PickColor:
                            activeColor = uiEvent.color;
                            break;
                        case UIAction::None:
                            break;
                    }
                    continue;
                }

                if (pos.y <= Toolbar::HEIGHT) {
                    continue;
                }
                if (mouse->button == sf::Mouse::Button::Right) {
                    pivot = pos;
                } else if (mouse->button == sf::Mouse::Button::Left) {
                    if (mode == ToolMode::Select) {
                        isDragging = scene.selectAt(pos);
                        if (isDragging) {
                            history.saveState(scene);
                            lastMousePos = pos;
                        }
                    } else if (mode == ToolMode::Polygon) {
                        draftPolygon.push_back(pos);
                    } else if (!isDrawing) {
                        startPoint = pos;
                        isDrawing = true;
                    } else {
                        if (mode == ToolMode::ClipBox) {
                            clipBox.xMin = std::min(startPoint.x, pos.x);
                            clipBox.xMax = std::max(startPoint.x, pos.x);
                            clipBox.yMin = std::min(startPoint.y, pos.y);
                            clipBox.yMax = std::max(startPoint.y, pos.y);
                            clipEnabled = true;
                        } else {
                            history.saveState(scene);
                            if (mode == ToolMode::Line) {
                                scene.addShape(std::make_unique<LineShape>(startPoint, pos, activeColor));
                            } else if (mode == ToolMode::Circle) {
                                const float radius = std::hypot(pos.x - startPoint.x, pos.y - startPoint.y);
                                scene.addShape(std::make_unique<CircleShape>(startPoint, radius, activeColor));
                            } else if (mode == ToolMode::Ellipse) {
                                const float radiusX = std::abs(pos.x - startPoint.x);
                                const float radiusY = std::abs(pos.y - startPoint.y);
                                scene.addShape(std::make_unique<EllipseShape>(startPoint, radiusX, radiusY, activeColor));
                            } else if (mode == ToolMode::Rectangle) {
                                scene.addShape(PolygonShape::createRectangle(startPoint, pos, activeColor, false));
                            }
                        }
                        isDrawing = false;
                    }
                }
            }

            if (const auto* mouse = event->getIf<sf::Event::MouseButtonReleased>()) {
                if (mouse->button == sf::Mouse::Button::Left) {
                    isDragging = false;
                }
            }

            if (const auto* mouse = event->getIf<sf::Event::MouseMoved>()) {
                mousePos = {
                    static_cast<float>(mouse->position.x),
                    static_cast<float>(mouse->position.y)};
                if (isDragging && mode == ToolMode::Select && scene.hasSelection()) {
                    scene.transformSelected(
                        Transform2D::translate(mousePos.x - lastMousePos.x, mousePos.y - lastMousePos.y));
                    lastMousePos = mousePos;
                }
                window.setTitle(
                    "MiniCAD 2D [" + modeName(mode) + (clipEnabled ? " | CLIP ON" : "") +
                    "] - Mouse: " + std::to_string(mouse->position.x) + ", " +
                    std::to_string(mouse->position.y));
            }
        }

        canvas = sf::Image({WINDOW_WIDTH, WINDOW_HEIGHT}, sf::Color::Transparent);
        scene.render(canvas, clipEnabled ? &clipBox : nullptr);

        if (isDrawing && mousePos.y > Toolbar::HEIGHT) {
            const sf::Color previewColor(activeColor.r, activeColor.g, activeColor.b, 140);
            if (mode == ToolMode::Line) {
                Algorithms::drawLineBresenham(
                    canvas, static_cast<int>(startPoint.x), static_cast<int>(startPoint.y),
                    static_cast<int>(mousePos.x), static_cast<int>(mousePos.y), previewColor);
            } else if (mode == ToolMode::Circle) {
                const int radius = static_cast<int>(std::hypot(mousePos.x - startPoint.x, mousePos.y - startPoint.y));
                Algorithms::drawCircleMidpoint(
                    canvas, static_cast<int>(startPoint.x), static_cast<int>(startPoint.y), radius, previewColor);
            } else if (mode == ToolMode::Ellipse) {
                const int radiusX = static_cast<int>(std::abs(mousePos.x - startPoint.x));
                const int radiusY = static_cast<int>(std::abs(mousePos.y - startPoint.y));
                Algorithms::drawEllipseMidpoint(
                    canvas, static_cast<int>(startPoint.x), static_cast<int>(startPoint.y),
                    radiusX, radiusY, previewColor);
            } else if (mode == ToolMode::Rectangle || mode == ToolMode::ClipBox) {
                const Clipping::ClipRect previewRect{
                    std::min(startPoint.x, mousePos.x), std::min(startPoint.y, mousePos.y),
                    std::max(startPoint.x, mousePos.x), std::max(startPoint.y, mousePos.y)};
                drawClipRect(
                    canvas, previewRect,
                    mode == ToolMode::ClipBox ? sf::Color(200, 200, 200) : previewColor);
            }
        }

        for (size_t i = 0; i < draftPolygon.size(); ++i) {
            Algorithms::drawCircleMidpoint(
                canvas, static_cast<int>(draftPolygon[i].x), static_cast<int>(draftPolygon[i].y),
                3, sf::Color::White);
            if (i > 0) {
                Algorithms::drawLineBresenham(
                    canvas, static_cast<int>(draftPolygon[i - 1].x), static_cast<int>(draftPolygon[i - 1].y),
                    static_cast<int>(draftPolygon[i].x), static_cast<int>(draftPolygon[i].y), activeColor);
            }
        }
        if (mode == ToolMode::Polygon && !draftPolygon.empty() && mousePos.y > Toolbar::HEIGHT) {
            Algorithms::drawLineBresenham(
                canvas, static_cast<int>(draftPolygon.back().x), static_cast<int>(draftPolygon.back().y),
                static_cast<int>(mousePos.x), static_cast<int>(mousePos.y), sf::Color(200, 200, 200, 140));
        }

        Algorithms::drawCircleMidpoint(
            canvas, static_cast<int>(pivot.x), static_cast<int>(pivot.y), 4, sf::Color::White);
        if (clipEnabled) {
            drawClipRect(canvas, clipBox, sf::Color::White);
        }

        canvasTexture.update(canvas);
        window.clear(sf::Color(30, 30, 34));
        drawGrid(window);
        drawAxes(window);
        window.draw(canvasSprite);
        toolbar.draw(window, mode, clipEnabled, activeColor);
        window.display();
    }

    return 0;
}
