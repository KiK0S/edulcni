#include "engine_bridge.hpp"

#include <algorithm>
#include <cmath>

#include "edulcni/core/render.hpp"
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

DisplayTransform display_transform(const live::DisplayFrame& source,
                                   const DisplayViewport& viewport,
                                   double zoom,
                                   double pan_x,
                                   double pan_y) {
    const double source_width = std::max(1.0, source.max_x - source.min_x);
    const double source_height = std::max(1.0, source.max_y - source.min_y);
    const double available_width = std::max(1.0f, viewport.width);
    const double available_height = std::max(1.0f, viewport.height);
    const double fit_scale = std::min(
        {1.0, available_width / source_width, available_height / source_height});
    const double scale = fit_scale * std::max(0.01, zoom);
    DisplayTransform transform;
    transform.scale = scale;
    transform.offset_x = viewport.x +
        (available_width - source_width * scale) / 2.0 -
        source.min_x * scale + pan_x;
    transform.offset_y = viewport.y +
        (available_height - source_height * scale) / 2.0 -
        source.min_y * scale + pan_y;
    return transform;
}

void append_display_frame(const live::DisplayFrame& source,
                          const DisplayViewport& viewport,
                          const DisplayTransform& transform,
                          engine::Frame& destination,
                          bool include_text) {
    const double scale = transform.scale;
    const double offset_x = transform.offset_x;
    const double offset_y = transform.offset_y;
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
        if (!include_text && primitive.kind == live::PrimitiveKind::Text) {
            continue;
        }
        const auto bounds = render::primitive_bounds(primitive);
        const double left = offset_x + bounds.min_x * scale;
        const double top = offset_y + bounds.min_y * scale;
        const double right = offset_x + bounds.max_x * scale;
        const double bottom = offset_y + bounds.max_y * scale;
        if (right < viewport.x || left > viewport.x + viewport.width ||
            bottom < viewport.y || top > viewport.y + viewport.height) {
            continue;
        }
        const float stroke_width = length(primitive.stroke_width);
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
                                 length(primitive.font_size),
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

bool contains(const DisplayViewport& viewport, double x, double y) {
    return x >= viewport.x && x <= viewport.x + viewport.width &&
           y >= viewport.y && y <= viewport.y + viewport.height;
}

bool contains(const live::DisplayFrame::Widget& widget,
              const DisplayTransform& transform,
              double x,
              double y) {
    const double left = transform.offset_x + widget.min_x * transform.scale;
    const double right = transform.offset_x + widget.max_x * transform.scale;
    const double top = transform.offset_y + widget.min_y * transform.scale;
    const double bottom = transform.offset_y + widget.max_y * transform.scale;
    return x >= std::min(left, right) && x <= std::max(left, right) &&
           y >= std::min(top, bottom) && y <= std::max(top, bottom);
}

const live::DisplayFrame::InteractionRegion* interaction_region_at(
    const live::DisplayFrame& frame,
    const DisplayViewport& viewport,
    const DisplayTransform& transform,
    double x,
    double y) {
    if (!contains(viewport, x, y)) {
        return nullptr;
    }
    for (auto iterator = frame.interaction_regions.rbegin();
         iterator != frame.interaction_regions.rend(); ++iterator) {
        if (iterator->tooltip.empty()) {
            continue;
        }
        const double left =
            transform.offset_x + iterator->min_x * transform.scale;
        const double right =
            transform.offset_x + iterator->max_x * transform.scale;
        const double top =
            transform.offset_y + iterator->min_y * transform.scale;
        const double bottom =
            transform.offset_y + iterator->max_y * transform.scale;
        if (x >= std::min(left, right) && x <= std::max(left, right) &&
            y >= std::min(top, bottom) && y <= std::max(top, bottom)) {
            return &*iterator;
        }
    }
    return nullptr;
}

ViewerLayout calculate_viewer_layout(float width, float height) {
    ViewerLayout layout;
    layout.width = std::max(1.0f, width);
    layout.height = std::max(1.0f, height);

    constexpr float margin = 24.0f;
    constexpr float panel_gap = 16.0f;
    constexpr float minimum_canvas_width = 240.0f;
    const float content_height = std::max(1.0f, layout.height - 120.0f);
    const float available_width =
        std::max(1.0f, layout.width - 2.0f * margin - panel_gap);
    const float desired_panel_width =
        std::clamp(layout.width * 0.3125f, 300.0f, 480.0f);
    const float reserved_canvas_width = std::min(
        minimum_canvas_width,
        std::max(1.0f, available_width * 0.4f));
    const float maximum_panel_width =
        std::max(1.0f, available_width - reserved_canvas_width);
    const float panel_width =
        std::min(desired_panel_width, maximum_panel_width);

    layout.canvas = {
        margin, margin,
        std::max(1.0f, available_width - panel_width),
        content_height};
    layout.source_panel = {
        margin + layout.canvas.width + panel_gap,
        margin,
        panel_width,
        content_height};
    layout.footer_label_y = margin + content_height + 20.0f;
    layout.footer_line_y = margin + content_height + 34.0f;
    layout.footer_controls_y = layout.footer_line_y + 28.0f;
    return layout;
}

} // namespace viewer
} // namespace edulcni
