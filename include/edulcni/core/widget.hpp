/**
 * Widget base class for edulcni
 */
#pragma once

#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <memory>
#include <tuple>
#include <utility>
#include <vector>
#include "edulcni/core/render.hpp"

namespace edulcni {
namespace internal {

enum class ElementAddressKind {
    Index,
    Cell,
};

struct ElementAddress {
    ElementAddressKind kind = ElementAddressKind::Index;
    int first = 0;
    int second = 0;

    static ElementAddress index(int value) {
        return {ElementAddressKind::Index, value, 0};
    }

    static ElementAddress cell(int row, int column) {
        return {ElementAddressKind::Cell, row, column};
    }

    bool operator<(const ElementAddress& other) const {
        if (kind != other.kind) {
            return kind < other.kind;
        }
        return std::tie(first, second) < std::tie(other.first, other.second);
    }
};

struct WidgetInteractionRegion {
    render::Bounds bounds = render::Bounds::empty();
    std::string tooltip;
};

struct MeasuredElement {
    std::unique_ptr<render::Element> element;
    render::Bounds ink_bounds = render::Bounds::empty();
    render::Size layout_size;
    std::vector<WidgetInteractionRegion> interaction_regions;
};

class Widget {
protected:
    std::string id_;
    double width_ = 0;  // Widget width
    double height_ = 0; // Widget height
    double x_ = 0;      // Widget x position on canvas
    double y_ = 0;      // Widget y position on canvas
    std::string container_id_; // ID of container widget that includes this widget, if any
    std::map<ElementAddress, std::string> transient_tooltips_;
    std::string transient_widget_tooltip_;
    std::map<std::string, ElementAddress> markers_;
    bool transient_visuals_ = false;
    
public:
    Widget(std::string id) : id_(std::move(id)) {}
    virtual ~Widget() = default;
    
    const std::string& id() const { return id_; }
    
    // Dimension accessors
    virtual double width() const { return width_; }
    virtual double height() const { return height_; }
    
    // Position accessors
    virtual double x() const { return x_; }
    virtual double y() const { return y_; }
    virtual void set_position(double x, double y) { x_ = x; y_ = y; }
    
    // Calculate dimensions based on content (to be implemented by derived classes)
    virtual void calculate_dimensions() = 0;
    
    // Generate rendering instructions
    virtual std::unique_ptr<render::Element> render() const = 0;

    virtual std::optional<render::Bounds> anchor_bounds(
        const ElementAddress&) const {
        return std::nullopt;
    }

    virtual void clear_focus_highlights() {}

    void set_focus_tooltip(const ElementAddress& address, std::string tooltip) {
        transient_tooltips_[address] = std::move(tooltip);
        transient_visuals_ = true;
    }

    void mark_focus_visuals_transient() {
        transient_visuals_ = true;
    }

    void set_widget_focus_tooltip(std::string tooltip) {
        transient_widget_tooltip_ = std::move(tooltip);
        transient_visuals_ = true;
    }

    void make_visuals_persistent() {
        transient_visuals_ = false;
        transient_tooltips_.clear();
        transient_widget_tooltip_.clear();
    }

    void clear_transient_state() {
        if (transient_visuals_) {
            clear_focus_highlights();
        }
        transient_visuals_ = false;
        transient_tooltips_.clear();
        transient_widget_tooltip_.clear();
    }

    void set_marker(std::string name, const ElementAddress& address) {
        markers_[std::move(name)] = address;
    }

    void remove_marker(const std::string& name) {
        markers_.erase(name);
    }

    MeasuredElement build() {
        MeasuredElement measured;
        auto content = render();
        auto decorated = std::make_unique<render::Group>();
        if (content) {
            decorated->add(std::move(content));
        }

        std::map<ElementAddress, std::size_t> marker_levels;
        for (const auto& [name, address] : markers_) {
            const auto anchor = anchor_bounds(address);
            if (!anchor || anchor->is_empty()) {
                continue;
            }
            const std::size_t level = marker_levels[address]++;
            const double center_x = (anchor->min_x + anchor->max_x) / 2.0;
            const double tip_y = anchor->min_y - 3.0;
            const double label_y = tip_y - 24.0 - 16.0 * level;
            decorated->add(std::make_unique<render::Line>(
                center_x, label_y + 10.0, center_x, tip_y,
                render::Color(35, 91, 156), 1.5));
            decorated->add(std::make_unique<render::Line>(
                center_x, tip_y, center_x - 4.0, tip_y - 6.0,
                render::Color(35, 91, 156), 1.5));
            decorated->add(std::make_unique<render::Line>(
                center_x, tip_y, center_x + 4.0, tip_y - 6.0,
                render::Color(35, 91, 156), 1.5));
            render::TextStyle marker_style;
            marker_style.font_size = 11.0;
            marker_style.horizontal_align = render::HorizontalAlign::Center;
            marker_style.vertical_align = render::VerticalAlign::Bottom;
            decorated->add(std::make_unique<render::Text>(
                center_x, label_y + 10.0, name, marker_style,
                render::Color(35, 91, 156)));
        }

        measured.element = std::move(decorated);
        if (measured.element) {
            measured.ink_bounds = render::paint_bounds(*measured.element);
            measured.layout_size = {
                measured.ink_bounds.width(), measured.ink_bounds.height()};
        }
        if (!transient_widget_tooltip_.empty() &&
            !measured.ink_bounds.is_empty()) {
            measured.interaction_regions.push_back(
                {measured.ink_bounds, transient_widget_tooltip_});
        }
        for (const auto& [address, tooltip] : transient_tooltips_) {
            const auto bounds = anchor_bounds(address);
            if (bounds && !bounds->is_empty() && !tooltip.empty()) {
                measured.interaction_regions.push_back({*bounds, tooltip});
            }
        }
        width_ = measured.layout_size.width;
        height_ = measured.layout_size.height;
        return measured;
    }
    
    // Handle click events (override in derived classes)
    virtual void handle_click(double relative_x, double relative_y) {}
    
    // Check if a point is within widget bounds
    virtual bool contains_point(double x, double y) const {
        double relative_x = x - x_;
        double relative_y = y - y_;
        return relative_x >= 0 && relative_x <= width_ && 
               relative_y >= 0 && relative_y <= height_;
    }
    
    // Set the container ID for this widget (empty string if not contained)
    void set_container_id(const std::string& container_id) {
        container_id_ = container_id;
    }
    
    // Get the container ID for this widget
    const std::string& container_id() const {
        return container_id_;
    }
    
    // Check if this widget is contained by another widget
    bool is_contained() const {
        return !container_id_.empty();
    }
};

} // namespace internal

// Click handling utility functions
void handle_widget_click(const std::string& widget_id, double x, double y);
void register_widget_click_handler(const std::string& widget_id);

#define DEFINE_WIDGET_TYPE(name) \
    struct name##IDType { \
        std::string value; \
        name##IDType() = default; \
        name##IDType(const char* s) : value(s) {} \
        name##IDType(const std::string& s) : value(s) {} \
        name##IDType(std::string&& s) : value(std::move(s)) {} \
        operator const std::string&() const { return value; } \
        operator std::string&() { return value; } \
        bool operator==(const name##IDType& other) const { return value == other.value; } \
        bool operator!=(const name##IDType& other) const { return value != other.value; } \
        bool operator<(const name##IDType& other) const { return value < other.value; } \
    };

} // namespace edulcni 
