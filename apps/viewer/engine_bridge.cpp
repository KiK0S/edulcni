#include "engine_bridge.hpp"

#include <algorithm>
#include <cmath>

#include "engine/ui_stream.h"

namespace edulcni {
namespace viewer {
namespace {

engine::UIColor color(const live::Primitive::Color& value) {
    return {
        static_cast<float>(value.r) / 255.0f,
        static_cast<float>(value.g) / 255.0f,
        static_cast<float>(value.b) / 255.0f,
        static_cast<float>(value.a) / 255.0f,
    };
}

engine::UITextAlign text_align(live::TextAlign align) {
    switch (align) {
        case live::TextAlign::Left:
            return engine::UITextAlign::Left;
        case live::TextAlign::Right:
            return engine::UITextAlign::Right;
        case live::TextAlign::Center:
        default:
            return engine::UITextAlign::Center;
    }
}

} // namespace

void append_display_frame(const live::DisplayFrame& source,
                          float viewport_width,
                          float viewport_height,
                          engine::Frame& destination) {
    constexpr float margin = 32.0f;
    constexpr float footer_height = 58.0f;
    const double source_width = std::max(1.0, source.max_x - source.min_x);
    const double source_height = std::max(1.0, source.max_y - source.min_y);
    const double available_width = std::max(1.0f, viewport_width - 2.0f * margin);
    const double available_height = std::max(
        1.0f, viewport_height - footer_height - 2.0f * margin);
    const double scale = std::min({1.0, available_width / source_width,
                                   available_height / source_height});
    const double offset_x = margin +
        (available_width - source_width * scale) / 2.0 - source.min_x * scale;
    const double offset_y = margin +
        (available_height - source_height * scale) / 2.0 - source.min_y * scale;
    const auto x = [=](double value) {
        return static_cast<float>(offset_x + value * scale);
    };
    const auto y = [=](double value) {
        return static_cast<float>(offset_y + value * scale);
    };
    const auto length = [=](double value) {
        return static_cast<float>(value * scale);
    };

    for (const auto& primitive : source.primitives) {
        const float stroke_width = std::max(1.0f, length(primitive.stroke_width));
        switch (primitive.kind) {
            case live::PrimitiveKind::Rectangle:
                if (primitive.fill.a > 0) {
                    engine::add_rect(destination.ui, x(primitive.x1), y(primitive.y1),
                                     length(primitive.width), length(primitive.height),
                                     color(primitive.fill));
                }
                if (primitive.stroke.a > 0 && primitive.stroke_width > 0.0) {
                    engine::add_rect(destination.ui, x(primitive.x1), y(primitive.y1),
                                     length(primitive.width), length(primitive.height),
                                     color(primitive.stroke), false, stroke_width);
                }
                break;
            case live::PrimitiveKind::Line:
                engine::add_line(destination.ui, x(primitive.x1), y(primitive.y1),
                                 x(primitive.x2), y(primitive.y2),
                                 color(primitive.stroke), stroke_width);
                break;
            case live::PrimitiveKind::Text:
                engine::add_text(destination.ui, primitive.text,
                                 x(primitive.x1), y(primitive.y1),
                                 std::max(8.0f, length(primitive.font_size)),
                                 color(primitive.fill), text_align(primitive.text_align));
                break;
            case live::PrimitiveKind::Ellipse:
                if (primitive.fill.a > 0) {
                    engine::add_ellipse(destination.ui, x(primitive.x1), y(primitive.y1),
                                        length(primitive.width), length(primitive.height),
                                        color(primitive.fill));
                }
                if (primitive.stroke.a > 0 && primitive.stroke_width > 0.0) {
                    engine::add_ellipse(destination.ui, x(primitive.x1), y(primitive.y1),
                                        length(primitive.width), length(primitive.height),
                                        color(primitive.stroke), false, stroke_width);
                }
                break;
        }
    }
}

} // namespace viewer
} // namespace edulcni
