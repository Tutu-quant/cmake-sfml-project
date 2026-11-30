#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

enum class ToolMode { Select, Line, Circle, Ellipse, Rectangle, Polygon, ClipBox };

enum class UIAction {
    None,
    SelectTool,
    ToggleFill,
    ToggleClip,
    Undo,
    Redo,
    Save,
    Load,
    Clear,
    PickColor
};

struct UIEvent {
    UIAction action = UIAction::None;
    ToolMode tool = ToolMode::Select;
    sf::Color color = sf::Color::White;
};

class Toolbar {
public:
    static constexpr float HEIGHT = 50.f;

    Toolbar();
    UIEvent handleClick(const sf::Vector2f& pos);
    void draw(sf::RenderWindow& window, ToolMode activeMode, bool clipEnabled, sf::Color activeColor) const;

private:
    struct Button {
        sf::FloatRect rect;
        std::string label;
        UIAction action;
        ToolMode tool = ToolMode::Select;
        sf::Color swatchColor = sf::Color::Transparent;
    };

    sf::Font font;
    bool fontLoaded = false;
    std::vector<Button> buttons;
};