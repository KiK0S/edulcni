#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace edulcni {
namespace live {

enum class PrimitiveKind : std::uint8_t {
    Rectangle = 1,
    Line = 2,
    Text = 3,
    Ellipse = 4,
};

enum class TextAlign : std::uint8_t {
    Left = 0,
    Center = 1,
    Right = 2,
};

struct Primitive {
    PrimitiveKind kind = PrimitiveKind::Rectangle;
    double x1 = 0.0;
    double y1 = 0.0;
    double x2 = 0.0;
    double y2 = 0.0;
    double width = 0.0;
    double height = 0.0;
    double stroke_width = 1.0;
    double font_size = 14.0;
    struct Color {
        std::uint8_t r = 0;
        std::uint8_t g = 0;
        std::uint8_t b = 0;
        std::uint8_t a = 255;
    };

    Color fill{0, 0, 0, 0};
    Color stroke{0, 0, 0, 255};
    TextAlign text_align = TextAlign::Center;
    std::string text;
};

struct DisplayFrame {
    std::string label;
    double min_x = 0.0;
    double min_y = 0.0;
    double max_x = 0.0;
    double max_y = 0.0;
    std::vector<Primitive> primitives;
};

} // namespace live
} // namespace edulcni
