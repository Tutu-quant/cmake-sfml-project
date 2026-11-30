#include <SFML/Graphics.hpp>
#include <optional>
#include <iostream>
#include <cmath>
#include <algorithm>
#include <vector>
#include <string>
#include "Algorithms.h"
#include "Transform2D.h"
#include "Clipping.h"
#include "Scene.h"
#include "History.h"
#include "Storage.h"
#include "UI.h"

constexpr unsigned int WIN_W = 1000;
constexpr unsigned int WIN_H = 650;

void drawAxes(sf::RenderWindow &window) {
    float cx = WIN_W * 0.5f;
    float cy = (WIN_H + Toolbar::HEIGHT) * 0.5f;
    sf::VertexArray axes(sf::PrimitiveType::Lines);
    axes.append(sf::Vertex{{0.f, cy}, sf::Color::Green});
    axes.append(sf::Vertex{{static_cast<float>(WIN_W), cy}, sf::Color::Green});
    axes.append(sf::Vertex{{cx, Toolbar::HEIGHT}, sf::Color::Blue});
    axes.append(sf::Vertex{{cx, static_cast<float>(WIN_H)}, sf::Color::Blue});
    window.draw(axes);
}

void drawGrid(sf::RenderWindow &window) {
    sf::VertexArray grid(sf::PrimitiveType::Lines);
    for (int x = 0; x <= static_cast<int>(WIN_W); x += 25) {
        grid.append(sf::Vertex{{static_cast<float>(x), Toolbar::HEIGHT}, sf::Color(50, 50, 55)});
        grid.append(sf::Vertex{{static_cast<float>(x), static_cast<float>(WIN_H)}, sf::Color(50, 50, 55)});
    }
    for (int y = static_cast<int>(Toolbar::HEIGHT); y <= static_cast<int>(WIN_H); y += 25) {
        grid.append(sf::Vertex{{0.f, static_cast<float>(y)}, sf::Color(50, 50, 55)});
        grid.append(sf::Vertex{{static_cast<float>(WIN_W), static_cast<float>(y)}, sf::Color(50, 50, 55)});
    }
    window.draw(grid);
}

void drawClipRect(sf::Image &canvas, const Clipping::ClipRect &r, sf::Color color) {
    int xMin = static_cast<int>(r.xMin), yMin = static_cast<int>(r.yMin);
    int xMax = static_cast<int>(r.xMax), yMax = static_cast<int>(r.yMax);
    Algorithms::drawLineBresenham(canvas, xMin, yMin, xMax, yMin, color);
    Algorithms::drawLineBresenham(canvas, xMax, yMin, xMax, yMax, color);
    Algorithms::drawLineBresenham(canvas, xMax, yMax, xMin, yMax, color);
    Algorithms::drawLineBresenham(canvas, xMin, yMax, xMin, yMin, color);
}

std::string modeName(ToolMode m) {
    switch (m) {
        case ToolMode::Select:    return "Select";
        case ToolMode::Line:      return "Line";
        case ToolMode::Circle:    return "Circle";
        case ToolMode::Ellipse:   return "Ellipse";
        case ToolMode::Rectangle: return "Rect";
        case ToolMode::Polygon:   return "Polygon (Enter to finish)";
        case ToolMode::ClipBox:   return "Draw ClipBox";
    }
    return "";
}

int main() {
    sf::RenderWindow window(sf::VideoMode({WIN_W, WIN_H}), "MiniCAD 2D - Computer Graphics");

    sf::Image canvas({WIN_W, WIN_H}, sf::Color::Transparent);
    sf::Texture canvasTexture(canvas);
    sf::Sprite canvasSprite(canvasTexture);

    Scene scene;
    History history;
    Toolbar toolbar;

    ToolMode mode = ToolMode::Line;
    sf::Color activeColor = sf::Color::Red;

    bool isDrawing = false;
    bool isDragging = false;
    sf::Vector2f startPoint, lastMousePos, mousePos;
    std::vector<sf::Vector2f> draftPoly;

    sf::Vector2f pivot(WIN_W * 0.5f, (WIN_H + Toolbar::HEIGHT) * 0.5f);
    bool clipEnabled = false;
    Clipping::ClipRect clipBox{250.f, 150.f, 750.f, 520.f};

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();

            if (const auto *key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->control) {
                    if (key->code == sf::Keyboard::Key::Z) history.undo(scene);
                    else if (key->code == sf::Keyboard::Key::Y) history.redo(scene);
                    else if (key->code == sf::Keyboard::Key::S) Storage::saveToFile(scene, "drawing.cad");
                    else if (key->code == sf::Keyboard::Key::O) {
                        history.saveState(scene);
                        Storage::loadFromFile(scene, "drawing.cad");
                    }
                    continue;
                }

                if (key->code == sf::Keyboard::Key::Num0) { mode = ToolMode::Select;    isDrawing = false; draftPoly.clear(); }
                if (key->code == sf::Keyboard::Key::Num1) { mode = ToolMode::Line;      isDrawing = false; draftPoly.clear(); }
                if (key->code == sf::Keyboard::Key::Num2) { mode = ToolMode::Circle;    isDrawing = false; draftPoly.clear(); }
                if (key->code == sf::Keyboard::Key::Num3) { mode = ToolMode::Ellipse;   isDrawing = false; draftPoly.clear(); }
                if (key->code == sf::Keyboard::Key::Num4) { mode = ToolMode::Rectangle; isDrawing = false; draftPoly.clear(); }
                if (key->code == sf::Keyboard::Key::Num5) { mode = ToolMode::Polygon;   isDrawing = false; draftPoly.clear(); }
                if (key->code == sf::Keyboard::Key::Num6) { mode = ToolMode::ClipBox;   isDrawing = false; draftPoly.clear(); }

                if (key->code == sf::Keyboard::Key::Escape) {
                    isDrawing = false;
                    draftPoly.clear();
                }

                if (key->code == sf::Keyboard::Key::Enter && mode == ToolMode::Polygon && draftPoly.size() >= 3) {
                    history.saveState(scene);
                    scene.addShape(std::make_unique<PolygonShape>(draftPoly, activeColor, true));
                    draftPoly.clear();
                }

                if ((key->code == sf::Keyboard::Key::Delete || key->code == sf::Keyboard::Key::Backspace) && scene.hasSelection()) {
                    history.saveState(scene);
                    scene.deleteSelected();
                }

                if (key->code == sf::Keyboard::Key::F && scene.hasSelection()) {
                    history.saveState(scene);
                    scene.toggleFillSelected();
                }
                if (key->code == sf::Keyboard::Key::C) clipEnabled = !clipEnabled;

                auto doTransform = [&](const Transform2D::Matrix3x3& mat) {
                    if (scene.hasSelection()) {
                        history.saveState(scene);
                        scene.transformSelected(mat);
                    }
                };

                float cy = (WIN_H + Toolbar::HEIGHT) * 0.5f;
                float cx = WIN_W * 0.5f;
                if (key->code == sf::Keyboard::Key::W) doTransform(Transform2D::translate(0.f, -15.f));
                if (key->code == sf::Keyboard::Key::S) doTransform(Transform2D::translate(0.f, 15.f));
                if (key->code == sf::Keyboard::Key::A) doTransform(Transform2D::translate(-15.f, 0.f));
                if (key->code == sf::Keyboard::Key::D) doTransform(Transform2D::translate(15.f, 0.f));
                if (key->code == sf::Keyboard::Key::Q) doTransform(Transform2D::rotateAround(-15.f, pivot.x, pivot.y));
                if (key->code == sf::Keyboard::Key::E) doTransform(Transform2D::rotateAround(15.f, pivot.x, pivot.y));
                if (key->code == sf::Keyboard::Key::Equal)  doTransform(Transform2D::scaleAround(1.1f, 1.1f, pivot.x, pivot.y));
                if (key->code == sf::Keyboard::Key::Hyphen) doTransform(Transform2D::scaleAround(0.9f, 0.9f, pivot.x, pivot.y));
                if (key->code == sf::Keyboard::Key::X) doTransform(Transform2D::reflectHorizontalAxis(cy));
                if (key->code == sf::Keyboard::Key::Y) doTransform(Transform2D::reflectVerticalAxis(cx));
                if (key->code == sf::Keyboard::Key::O) doTransform(Transform2D::reflectPoint(cx, cy));
                if (key->code == sf::Keyboard::Key::H) doTransform(Transform2D::shearAround(0.2f, 0.f, pivot.x, pivot.y));
            }

            if (const auto *mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                sf::Vector2f pos(static_cast<float>(mouse->position.x), static_cast<float>(mouse->position.y));

                // Ưu tiên kiểm tra click trên thanh Toolbar
                if (mouse->button == sf::Mouse::Button::Left && pos.y <= Toolbar::HEIGHT) {
                    UIEvent uiEv = toolbar.handleClick(pos);
                    switch (uiEv.action) {
                        case UIAction::SelectTool:
                            mode = uiEv.tool;
                            isDrawing = false;
                            draftPoly.clear();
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
                        case UIAction::Undo:  history.undo(scene); break;
                        case UIAction::Redo:  history.redo(scene); break;
                        case UIAction::Save:  Storage::saveToFile(scene, "drawing.cad"); break;
                        case UIAction::Load:
                            history.saveState(scene);
                            Storage::loadFromFile(scene, "drawing.cad");
                            break;
                        case UIAction::Clear:
                            history.saveState(scene);
                            scene.clear();
                            break;
                        case UIAction::PickColor:
                            activeColor = uiEv.color;
                            break;
                        default: break;
                    }
                    continue;
                }

                // Xử lý click trong vùng vẽ
                if (mouse->button == sf::Mouse::Button::Right) {
                    pivot = pos;
                } else if (mouse->button == sf::Mouse::Button::Left) {
                    if (mode == ToolMode::Select) {
                        if (scene.selectAt(pos)) {
                            history.saveState(scene);
                            isDragging = true;
                            lastMousePos = pos;
                        }
                    } else if (mode == ToolMode::Polygon) {
                        draftPoly.push_back(pos);
                    } else {
                        if (!isDrawing) {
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
                                    float r = std::hypot(pos.x - startPoint.x, pos.y - startPoint.y);
                                    scene.addShape(std::make_unique<CircleShape>(startPoint, r, activeColor));
                                } else if (mode == ToolMode::Ellipse) {
                                    float rx = std::abs(pos.x - startPoint.x);
                                    float ry = std::abs(pos.y - startPoint.y);
                                    scene.addShape(std::make_unique<EllipseShape>(startPoint, rx, ry, activeColor));
                                } else if (mode == ToolMode::Rectangle) {
                                    scene.addShape(PolygonShape::createRectangle(startPoint, pos, activeColor, false));
                                }
                            }
                            isDrawing = false;
                        }
                    }
                }
            }

            if (const auto *mouse = event->getIf<sf::Event::MouseButtonReleased>()) {
                if (mouse->button == sf::Mouse::Button::Left) {
                    isDragging = false;
                }
            }

            if (const auto *mouse = event->getIf<sf::Event::MouseMoved>()) {
                mousePos = {static_cast<float>(mouse->position.x), static_cast<float>(mouse->position.y)};
                if (isDragging && mode == ToolMode::Select && scene.hasSelection()) {
                    scene.transformSelected(Transform2D::translate(mousePos.x - lastMousePos.x, mousePos.y - lastMousePos.y));
                    lastMousePos = mousePos;
                }
                std::string title = "MiniCAD 2D [" + modeName(mode) + (clipEnabled ? " | CLIP ON" : "") +
                                    "] - Mouse: " + std::to_string(mouse->position.x) + ", " +
                                    std::to_string(mouse->position.y);
                window.setTitle(title);
            }
        }

        canvas = sf::Image({WIN_W, WIN_H}, sf::Color::Transparent);

        // 1. Vẽ toàn bộ đối tượng trong Scene
        scene.render(canvas, clipEnabled ? &clipBox : nullptr);

        // 2. Vẽ Preview theo thời gian thực khi đang kéo chuột
        if (isDrawing && mousePos.y > Toolbar::HEIGHT) {
            sf::Color previewColor(activeColor.r, activeColor.g, activeColor.b, 140);
            if (mode == ToolMode::Line) {
                Algorithms::drawLineBresenham(
                    canvas, static_cast<int>(startPoint.x), static_cast<int>(startPoint.y),
                    static_cast<int>(mousePos.x), static_cast<int>(mousePos.y), previewColor);
            } else if (mode == ToolMode::Circle) {
                int r = static_cast<int>(std::hypot(mousePos.x - startPoint.x, mousePos.y - startPoint.y));
                Algorithms::drawCircleMidpoint(
                    canvas, static_cast<int>(startPoint.x), static_cast<int>(startPoint.y), r, previewColor);
            } else if (mode == ToolMode::Ellipse) {
                int rx = static_cast<int>(std::abs(mousePos.x - startPoint.x));
                int ry = static_cast<int>(std::abs(mousePos.y - startPoint.y));
                Algorithms::drawEllipseMidpoint(
                    canvas, static_cast<int>(startPoint.x), static_cast<int>(startPoint.y), rx, ry, previewColor);
            } else if (mode == ToolMode::Rectangle || mode == ToolMode::ClipBox) {
                Clipping::ClipRect r{
                    std::min(startPoint.x, mousePos.x), std::min(startPoint.y, mousePos.y),
                    std::max(startPoint.x, mousePos.x), std::max(startPoint.y, mousePos.y)
                };
                drawClipRect(canvas, r, mode == ToolMode::ClipBox ? sf::Color(200, 200, 200) : previewColor);
            }
        }

        // 3. Vẽ nét nháp đa giác + dây nối tới con trỏ chuột
        for (size_t i = 0; i < draftPoly.size(); ++i) {
            Algorithms::drawCircleMidpoint(
                canvas, static_cast<int>(draftPoly[i].x), static_cast<int>(draftPoly[i].y), 3, sf::Color::White);
            if (i > 0) {
                Algorithms::drawLineBresenham(
                    canvas, static_cast<int>(draftPoly[i - 1].x), static_cast<int>(draftPoly[i - 1].y),
                    static_cast<int>(draftPoly[i].x), static_cast<int>(draftPoly[i].y), activeColor);
            }
        }
        if (mode == ToolMode::Polygon && !draftPoly.empty() && mousePos.y > Toolbar::HEIGHT) {
            Algorithms::drawLineBresenham(
                canvas, static_cast<int>(draftPoly.back().x), static_cast<int>(draftPoly.back().y),
                static_cast<int>(mousePos.x), static_cast<int>(mousePos.y), sf::Color(200, 200, 200, 140));
        }

        // 4. Vẽ tâm quay (pivot) và khung cắt xén
        Algorithms::drawCircleMidpoint(canvas, static_cast<int>(pivot.x), static_cast<int>(pivot.y), 4, sf::Color::White);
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