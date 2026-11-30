#include "UI.h"

Toolbar::Toolbar() {
    // Tải font hệ thống Windows (tương thích SFML 3.0.2)
    fontLoaded = font.openFromFile("C:/Windows/Fonts/arial.ttf");
    if (!fontLoaded) {
        fontLoaded = font.openFromFile("C:/Windows/Fonts/segoeui.ttf");
    }

    float x = 8.f;
    const float y = 9.f;
    const float h = 32.f;

    auto addBtn = [&](const std::string& label, float w, UIAction act, ToolMode tool = ToolMode::Select) {
        buttons.push_back({sf::FloatRect({x, y}, {w, h}), label, act, tool, sf::Color::Transparent});
        x += w + 5.f;
    };

    // Nhóm công cụ vẽ
    addBtn("Select",  54.f, UIAction::SelectTool, ToolMode::Select);
    addBtn("Line",    44.f, UIAction::SelectTool, ToolMode::Line);
    addBtn("Circle",  50.f, UIAction::SelectTool, ToolMode::Circle);
    addBtn("Ellipse", 54.f, UIAction::SelectTool, ToolMode::Ellipse);
    addBtn("Rect",    44.f, UIAction::SelectTool, ToolMode::Rectangle);
    addBtn("Poly",    44.f, UIAction::SelectTool, ToolMode::Polygon);
    addBtn("ClipBox", 62.f, UIAction::SelectTool, ToolMode::ClipBox);

    x += 8.f; // Khoảng cách nhóm chức năng

    // Nhóm thao tác nhanh
    addBtn("Fill",  38.f, UIAction::ToggleFill);
    addBtn("Clip",  40.f, UIAction::ToggleClip);
    addBtn("Undo",  46.f, UIAction::Undo);
    addBtn("Redo",  46.f, UIAction::Redo);
    addBtn("Save",  44.f, UIAction::Save);
    addBtn("Load",  44.f, UIAction::Load);
    addBtn("Clear", 48.f, UIAction::Clear);

    x += 10.f; // Khoảng cách bảng màu

    // Bảng chọn màu (7 màu cơ bản)
    std::vector<sf::Color> palette = {
        sf::Color::Red,
        sf::Color::Yellow,
        sf::Color::Cyan,
        sf::Color::Magenta,
        sf::Color(255, 140, 0),
        sf::Color::Green,
        sf::Color::White
    };
    for (const auto& c : palette) {
        buttons.push_back({sf::FloatRect({x, y + 4.f}, {24.f, 24.f}), "", UIAction::PickColor, ToolMode::Select, c});
        x += 28.f;
    }
}

UIEvent Toolbar::handleClick(const sf::Vector2f& pos) {
    if (pos.y > HEIGHT) return {};
    for (const auto& b : buttons) {
        if (b.rect.contains(pos)) {
            return {b.action, b.tool, b.swatchColor};
        }
    }
    return {};
}

void Toolbar::draw(sf::RenderWindow& window, ToolMode activeMode, bool clipEnabled, sf::Color activeColor) const {
    // Nền thanh Toolbar
    sf::RectangleShape bg({static_cast<float>(window.getSize().x), HEIGHT});
    bg.setFillColor(sf::Color(42, 42, 48));
    window.draw(bg);

    // Đường viền dưới Toolbar
    sf::RectangleShape border({static_cast<float>(window.getSize().x), 2.f});
    border.setPosition({0.f, HEIGHT - 2.f});
    border.setFillColor(sf::Color(80, 80, 90));
    window.draw(border);

    for (const auto& b : buttons) {
        sf::RectangleShape box(b.rect.size);
        box.setPosition(b.rect.position);

        if (b.action == UIAction::PickColor) {
            box.setFillColor(b.swatchColor);
            bool isSelected = (b.swatchColor == activeColor);
            box.setOutlineThickness(isSelected ? 2.5f : 1.f);
            box.setOutlineColor(isSelected ? sf::Color::White : sf::Color(110, 110, 120));
            window.draw(box);
            continue;
        }

        bool isActive = (b.action == UIAction::SelectTool && b.tool == activeMode) ||
                        (b.action == UIAction::ToggleClip && clipEnabled);

        box.setFillColor(isActive ? sf::Color(0, 122, 204) : sf::Color(65, 65, 75));
        box.setOutlineThickness(1.f);
        box.setOutlineColor(isActive ? sf::Color(120, 190, 255) : sf::Color(95, 95, 105));
        window.draw(box);

        if (fontLoaded) {
            sf::Text text(font, b.label, 12);
            text.setFillColor(sf::Color::White);
            sf::FloatRect bounds = text.getLocalBounds();
            text.setPosition({
                b.rect.position.x + (b.rect.size.x - bounds.size.x) * 0.5f - bounds.position.x,
                b.rect.position.y + (b.rect.size.y - bounds.size.y) * 0.5f - bounds.position.y
            });
            window.draw(text);
        }
    }
}