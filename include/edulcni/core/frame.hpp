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
            bounds_.expand(render::paint_bounds(*render));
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

        if (frame.primitives.empty() || bounds_.is_empty()) {
            return frame;
        }
        frame.min_x = bounds_.min_x;
        frame.min_y = bounds_.min_y;
        frame.max_x = bounds_.max_x;
        frame.max_y = bounds_.max_y;
        return frame;
    }
};

} // namespace internal
} // namespace edulcni 
