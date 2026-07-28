#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "edulcni/core/render.hpp"

namespace edulcni {
namespace render {

struct LabeledBoxStyle {
    Size minimum_size{40.0, 40.0};
    Insets padding{8.0, 10.0, 8.0, 10.0};
    double line_spacing = 2.0;
    TextStyle text_style{14.0, 1.2, HorizontalAlign::Center,
                         VerticalAlign::Top};
};

struct LabeledBoxLayout {
    Size size;
    std::vector<double> line_y;
};

inline LabeledBoxLayout layout_labeled_box(
    const std::vector<std::string>& lines, const LabeledBoxStyle& style = {}) {
    double content_width = 0.0;
    double content_height = 0.0;
    std::vector<double> line_heights;
    line_heights.reserve(lines.size());
    for (const auto& line : lines) {
        const auto metrics = measure_text(line, style.text_style);
        content_width = std::max(content_width, metrics.width);
        line_heights.push_back(metrics.height);
        content_height += metrics.height;
    }
    if (lines.size() > 1) {
        content_height += static_cast<double>(lines.size() - 1) *
                          style.line_spacing;
    }

    LabeledBoxLayout layout;
    layout.size.width = std::max(
        style.minimum_size.width,
        content_width + style.padding.left + style.padding.right);
    layout.size.height = std::max(
        style.minimum_size.height,
        content_height + style.padding.top + style.padding.bottom);

    double current_y = (layout.size.height - content_height) / 2.0;
    for (double height : line_heights) {
        layout.line_y.push_back(current_y);
        current_y += height + style.line_spacing;
    }
    return layout;
}

}  // namespace render
}  // namespace edulcni
