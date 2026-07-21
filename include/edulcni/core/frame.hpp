/**
 * Frame class for edulcni
 */
#pragma once

#include <string>
#include <map>
#include <memory>
#include <sstream>
#include <algorithm>
#include "edulcni/core/widget.hpp"
#include "edulcni/core/render.hpp"

namespace edulcni {
namespace internal {

class Frame {
private:
    std::map<std::string, std::unique_ptr<render::Element>> widget_renders_;
    render::Bounds bounds_ = render::Bounds::empty();

public:
    Frame() = default;

    void add_widget_state(const std::string& id, std::unique_ptr<render::Element> render) {
        // widget_states_[id] = state;
        if (render) {
            bounds_.expand(render->bounds());
        }
        widget_renders_[id] = std::move(render);
    }

    std::string to_canvas_js() const {
        std::ostringstream js;
        js << "function(ctx, canvas) {\n";
        // js << "    ctx.clearRect(0, 0, canvas.width, canvas.height);\n";
        
        for (const auto& [id, render] : widget_renders_) {
            js << "    // Widget: " << id << "\n";
            js << "    " << render->to_canvas_js();
        }
        
        js << "}\n";
        return js.str();
    }

    const render::Bounds& bounds() const {
        return bounds_;
    }

    live::DisplayFrame to_display_frame(const std::string& label = {}) const {
        live::DisplayFrame frame;
        frame.label = label;
        render::AffineTransform transform;
        for (const auto& [id, element] : widget_renders_) {
            (void)id;
            if (element) {
                element->append_primitives(frame, transform);
            }
        }

        if (frame.primitives.empty()) {
            return frame;
        }

        frame.min_x = std::numeric_limits<double>::max();
        frame.min_y = std::numeric_limits<double>::max();
        frame.max_x = std::numeric_limits<double>::lowest();
        frame.max_y = std::numeric_limits<double>::lowest();
        const auto expand = [&frame](double x, double y) {
            frame.min_x = std::min(frame.min_x, x);
            frame.min_y = std::min(frame.min_y, y);
            frame.max_x = std::max(frame.max_x, x);
            frame.max_y = std::max(frame.max_y, y);
        };

        for (const auto& primitive : frame.primitives) {
            switch (primitive.kind) {
                case live::PrimitiveKind::Rectangle:
                    expand(primitive.x1, primitive.y1);
                    expand(primitive.x1 + primitive.width,
                           primitive.y1 + primitive.height);
                    break;
                case live::PrimitiveKind::Line:
                    expand(primitive.x1, primitive.y1);
                    expand(primitive.x2, primitive.y2);
                    break;
                case live::PrimitiveKind::Text: {
                    const double text_width = std::max(
                        10.0,
                        static_cast<double>(primitive.text.size()) *
                            primitive.font_size * 0.6);
                    double left = primitive.x1;
                    if (primitive.text_align == live::TextAlign::Center) {
                        left -= text_width / 2.0;
                    } else if (primitive.text_align == live::TextAlign::Right) {
                        left -= text_width;
                    }
                    expand(left, primitive.y1 - primitive.font_size);
                    expand(left + text_width, primitive.y1 + primitive.font_size * 0.25);
                    break;
                }
                case live::PrimitiveKind::Ellipse:
                    expand(primitive.x1 - primitive.width,
                           primitive.y1 - primitive.height);
                    expand(primitive.x1 + primitive.width,
                           primitive.y1 + primitive.height);
                    break;
            }
        }
        return frame;
    }
};

} // namespace internal
} // namespace edulcni 
