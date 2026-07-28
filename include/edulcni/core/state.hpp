/**
 * State management for edulcni
 */
#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <utility>
#include "edulcni/core/frame.hpp"
#include "edulcni/core/export.hpp"
#include "edulcni/core/widget.hpp"
#include "edulcni/core/layout.hpp"
#include "edulcni/core/js_bindings.hpp"
#include "edulcni/live/client.hpp"
#ifdef __EMSCRIPTEN__
    #include <emscripten.h>
#endif

namespace edulcni {
namespace internal {

class State {
private:
    std::vector<Frame> frames_;
    std::map<std::string, std::unique_ptr<Widget>> widgets_;
    std::map<std::string, live::SourceLocation> widget_sources_;
    struct WidgetRetention {
        bool active = true;
        bool touched = false;
        bool pinned = false;
        std::set<std::string> later_step_sites;
    };
    std::map<std::string, WidgetRetention> widget_retention_;
    std::string output_dir_;
    bool initialized_ = false;
    bool live_mode_ = false;
    std::uint64_t source_less_step_ = 0;
    bool export_on_destroy_ = false;
    LayoutManager layout_manager_;
    
    // Private constructor for singleton
    State() = default;
    
    void _assert_initialized() {
        if (!initialized_)
            throw std::runtime_error("edulcni not initialized. Call edulcni::initialize() first.");
    }

    ~State() {
        if (!export_on_destroy_) {
            return;
        }
        try {
            Exporter exporter;
            exporter.export_to_html(output_dir_, frames_);
        } catch (...) {
            // Destructors must not terminate a completed contest solution.
        }
    }

public:
    // Singleton access
    static State& instance() {
        static State state;
        return state;
    }
    
    void initialize(const std::string& output_dir) {
        if (initialized_)
            return;
        
        output_dir_ = output_dir;
        export_on_destroy_ = !output_dir.empty();
        frames_.clear();
        widgets_.clear();
        widget_sources_.clear();
        widget_retention_.clear();
        live_mode_ = false;
        source_less_step_ = 0;
        initialized_ = true;
    }

    void initialize_live() {
        if (initialized_) {
            return;
        }
        output_dir_.clear();
        export_on_destroy_ = false;
        frames_.clear();
        widgets_.clear();
        widget_sources_.clear();
        widget_retention_.clear();
        live_mode_ = true;
        source_less_step_ = 0;
        initialized_ = true;
    }

    bool initialized() const {
        return initialized_;
    }
    
    static std::string widget_title(const std::string& id) {
        const auto separator = id.find_last_of('.');
        std::string title = separator == std::string::npos
            ? id
            : id.substr(separator + 1);
        for (char& character : title) {
            if (character == '_') {
                character = ' ';
            }
        }
        return title.empty() ? id : title;
    }

    void step(const std::string& label = {},
              live::SourceLocation source = {}) {
        _assert_initialized();

        std::string step_site;
        if (!source.empty()) {
            step_site = source.file + ":" + std::to_string(source.line);
        } else {
            step_site = "<source-less>:" + std::to_string(++source_less_step_);
        }
        for (auto& [id, retention] : widget_retention_) {
            if (retention.touched) {
                retention.active = true;
                retention.later_step_sites.clear();
            } else if (live_mode_ && retention.active && !retention.pinned) {
                retention.later_step_sites.insert(step_site);
                if (retention.later_step_sites.size() >= 3) {
                    retention.active = false;
                }
            }
        }

        std::map<std::string, MeasuredElement> measured_widgets;
        for (const auto& [id, widget] : widgets_) {
            const auto retention = widget_retention_.find(id);
            const bool active =
                retention == widget_retention_.end() || retention->second.active;
            if (active && !widget->is_contained()) {
                auto measured = widget->build();
                if (measured.element) {
                    constexpr double title_height = 24.0;
                    const auto content_bounds = measured.ink_bounds;
                    measured.element->to_bottom(title_height);
                    for (auto& region : measured.interaction_regions) {
                        region.bounds.translate(0.0, title_height);
                    }
                    auto titled = std::make_unique<render::Group>();
                    render::TextStyle title_style;
                    title_style.font_size = 14.0;
                    title_style.horizontal_align = render::HorizontalAlign::Center;
                    title_style.vertical_align = render::VerticalAlign::Top;
                    titled->add(std::make_unique<render::Text>(
                        (content_bounds.min_x + content_bounds.max_x) / 2.0,
                        content_bounds.min_y,
                        widget_title(id),
                        title_style,
                        render::Color(70, 78, 92)));
                    titled->add(std::move(measured.element));
                    measured.element = std::move(titled);
                    measured.ink_bounds = render::paint_bounds(*measured.element);
                    measured.layout_size = {
                        measured.ink_bounds.width(), measured.ink_bounds.height()};
                }
                measured_widgets.emplace(id, std::move(measured));
            }
        }

        std::map<std::string, WidgetLayout> layout;
        if (layout_manager_.config().strategy != LayoutStrategy::Free) {
            layout = layout_manager_.calculate_layout(measured_widgets);
            layout_manager_.apply_layout(layout, widgets_);
        }

        Frame frame;
        for (auto& [id, measured] : measured_widgets) {
            if (!measured.element) {
                continue;
            }
            auto* widget = widgets_.at(id).get();
            const double slot_x = widget->x();
            const double slot_y = widget->y();
            measured.element->to_right(slot_x - measured.ink_bounds.min_x);
            measured.element->to_bottom(slot_y - measured.ink_bounds.min_y);
            for (auto& region : measured.interaction_regions) {
                region.bounds.translate(
                    slot_x - measured.ink_bounds.min_x,
                    slot_y - measured.ink_bounds.min_y);
            }
            const auto source_iterator = widget_sources_.find(id);
            frame.add_widget_state(
                id,
                std::move(measured.element),
                widget_title(id),
                source_iterator == widget_sources_.end()
                    ? live::SourceLocation{}
                    : source_iterator->second,
                std::move(measured.interaction_regions));
        }
        
        frames_.push_back(std::move(frame));

        if (live::enabled()) {
            live::Client::instance().send_frame(
                frames_.back().to_display_frame(label, std::move(source)));
        }

        for (auto& [id, widget] : widgets_) {
            widget->clear_transient_state();
        }
        for (auto& [id, retention] : widget_retention_) {
            retention.touched = false;
        }
    
        #ifdef __EMSCRIPTEN__
            render_latest_frame();
        #endif
    }
    
    template<typename WidgetT, typename... Args>
    WidgetT* get_or_create_widget(const std::string& id, Args&&... args) {
        _assert_initialized();
        touch_widget(id);
        
        auto it = widgets_.find(id);
        if (it != widgets_.end()) {
            // Widget exists, return it after casting
            WidgetT* casted = dynamic_cast<WidgetT*>(it->second.get());
            if (!casted)
                throw std::runtime_error("Widget with ID " + id + " already exists, but is of a different type.");
            return casted;
        }
        
        // Create new widget
        auto widget = std::make_unique<WidgetT>(id, std::forward<Args>(args)...);
        WidgetT* result = widget.get();
        widgets_[id] = std::move(widget);
        return result;
    }
    
    // Get widget by base type (for common operations)
    template<typename WidgetBaseT>
    WidgetBaseT* get_widget_typed(const std::string& id) {
        _assert_initialized();
        
        auto it = widgets_.find(id);
        if (it != widgets_.end()) {
            return dynamic_cast<WidgetBaseT*>(it->second.get());
        }

        return nullptr;
    }

    Widget* get_widget(const std::string& id) {
        _assert_initialized();
        
        auto it = widgets_.find(id);
        if (it != widgets_.end()) {
            return it->second.get();
        }

        return nullptr;
    }
    
    void delete_widget(const std::string& id) {
        _assert_initialized();
        
        auto it = widgets_.find(id);
        if (it != widgets_.end()) {
            widgets_.erase(it);
        }
        widget_sources_.erase(id);
        widget_retention_.erase(id);
    }

    void touch_widget(const std::string& id) {
        _assert_initialized();
        auto& retention = widget_retention_[id];
        retention.active = true;
        retention.touched = true;
        retention.later_step_sites.clear();
        note_widget_source(id);
        const auto widget = widgets_.find(id);
        if (widget != widgets_.end() &&
            !widget->second->container_id().empty() &&
            widget->second->container_id() != id) {
            touch_widget(widget->second->container_id());
        }
    }

    void pin_widget(const std::string& id, bool pinned = true) {
        _assert_initialized();
        auto& retention = widget_retention_[id];
        retention.pinned = pinned;
        retention.active = true;
        retention.later_step_sites.clear();
    }
    
    const std::vector<Frame>& frames() const {
        return frames_;
    }
    
    const std::string& output_dir() const {
        return output_dir_;
    }
    
    LayoutManager& layout_manager() {
        return layout_manager_;
    }
    
    const LayoutManager& layout_manager() const {
        return layout_manager_;
    }

private:
    void note_widget_source(const std::string& id) {
        const auto source = live::current_source_location();
        if (!source.empty()) {
            widget_sources_[id] = source;
        }
    }

public:
    void alert(const std::string& message) {
        js_alert(message.c_str());
    }
    void delay(int ms) {
        js_delay(ms);
    }
    void console(const std::string& message, const std::string& type) {
        js_console(message.c_str(), type.c_str());
    }

#ifdef __EMSCRIPTEN__
    // Renders the latest frame in interactive mode
    void render_latest_frame() {
        if (frames_.empty()) {
            return;
        }
        
        // Get the latest frame and convert it to JavaScript function
        const Frame& latest_frame = frames_.back();
        std::string frame_js = latest_frame.to_canvas_js();
        
        // Call JavaScript to append this frame function
        EM_ASM({
            var frameJs = UTF8ToString($0);
            var frameFunction;
            
            try {
                // Evaluate the JavaScript function
                frameFunction = eval("(" + frameJs + ")");
                
                // Append to frameData if it exists, or notify viewer
                if (window.appendFrame && typeof window.appendFrame === 'function') {
                    window.appendFrame(frameFunction);
                } else if (window.edulcni && window.edulcni.onFrameReady) {
                    window.edulcni.onFrameReady(frameFunction);
                }
            } catch (error) {
                console.error('Error evaluating frame function:', error);
            }
        }, frame_js.c_str());
    }
#endif

};

} // namespace internal

} // namespace edulcni 
