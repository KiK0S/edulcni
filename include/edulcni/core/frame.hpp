/**
 * Frame class for edulcni
 */
#pragma once

#include <string>
#include <map>
#include <memory>
#include <sstream>
#include <algorithm>
#include <vector>
#include "edulcni/core/widget.hpp"
#include "edulcni/core/render.hpp"

namespace edulcni {
namespace internal {

class Frame {
private:
    struct WidgetRender {
        std::unique_ptr<render::Element> element;
        std::string title;
        live::SourceLocation source;
        std::vector<WidgetInteractionRegion> interaction_regions;
    };

    std::map<std::string, WidgetRender> widget_renders_;
    render::Bounds bounds_ = render::Bounds::empty();

public:
    Frame() = default;

    void add_widget_state(const std::string& id,
                          std::unique_ptr<render::Element> element,
                          std::string title,
                          live::SourceLocation source,
                          std::vector<WidgetInteractionRegion> interaction_regions = {}) {
        if (element) {
            bounds_.expand(render::paint_bounds(*element));
        }
        widget_renders_[id] = {
            std::move(element), std::move(title), std::move(source),
            std::move(interaction_regions)};
    }

    std::string to_canvas_js() const {
        std::ostringstream js;
        js << "function(ctx, canvas) {\n";
        // js << "    ctx.clearRect(0, 0, canvas.width, canvas.height);\n";
        
        for (const auto& [id, widget] : widget_renders_) {
            js << "    // Widget: " << id << "\n";
            if (widget.element) {
                js << "    " << widget.element->to_canvas_js();
            }
        }
        
        js << "}\n";
        return js.str();
    }

    const render::Bounds& bounds() const {
        return bounds_;
    }

    live::DisplayFrame to_display_frame(
        const std::string& label = {},
        live::SourceLocation source = {}) const {
        live::DisplayFrame frame;
        frame.label = label;
        frame.source = std::move(source);
        render::AffineTransform transform;
        for (const auto& [id, widget] : widget_renders_) {
            if (widget.element) {
                widget.element->append_primitives(frame, transform);
                const auto bounds = render::paint_bounds(*widget.element);
                frame.widgets.push_back({
                    id,
                    widget.title,
                    widget.source,
                    bounds.min_x,
                    bounds.min_y,
                    bounds.max_x,
                    bounds.max_y});
                for (const auto& region : widget.interaction_regions) {
                    frame.interaction_regions.push_back({
                        id,
                        region.bounds.min_x,
                        region.bounds.min_y,
                        region.bounds.max_x,
                        region.bounds.max_y,
                        region.tooltip});
                }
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
