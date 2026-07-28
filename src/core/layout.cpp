/**
 * Layout system implementation for edulcni widgets
 */

#include "edulcni/core/layout.hpp"
#include "edulcni/core/widget.hpp"
#include "edulcni/core/state.hpp"
#include <algorithm>
#include <cmath>

namespace edulcni {
namespace internal {

std::map<std::string, WidgetLayout> LayoutManager::calculate_vertical_layout(
    const std::map<std::string, MeasuredElement>& widgets) const {
    std::map<std::string, WidgetLayout> layout;
    if (widgets.empty()) {
        return layout;
    }

    double total_height = 0;
    for (const auto& [id, measured] : widgets) {
        (void)id;
        total_height += measured.layout_size.height;
    }
    total_height += (widgets.size() - 1) * config_.padding;

    double start_y = config_.margin;
    if (config_.center_vertically) {
        start_y = std::max(config_.margin,
                           (config_.canvas_height - total_height) / 2.0);
    }

    double current_y = start_y;
    for (const auto& [id, measured] : widgets) {
        WidgetLayout slot;
        slot.width = measured.layout_size.width;
        slot.height = measured.layout_size.height;
        slot.x = config_.center_horizontally
            ? std::max(config_.margin,
                       (config_.canvas_width - slot.width) / 2.0)
            : config_.margin;
        slot.y = current_y;
        layout[id] = slot;
        current_y += slot.height + config_.padding;
    }
    return layout;
}

std::map<std::string, WidgetLayout> LayoutManager::calculate_horizontal_layout(
    const std::map<std::string, MeasuredElement>& widgets) const {
    std::map<std::string, WidgetLayout> layout;
    if (widgets.empty()) {
        return layout;
    }

    double total_width = 0;
    for (const auto& [id, measured] : widgets) {
        (void)id;
        total_width += measured.layout_size.width;
    }
    total_width += (widgets.size() - 1) * config_.padding;

    double start_x = config_.margin;
    if (config_.center_horizontally) {
        start_x = std::max(config_.margin,
                           (config_.canvas_width - total_width) / 2.0);
    }

    double current_x = start_x;
    for (const auto& [id, measured] : widgets) {
        WidgetLayout slot;
        slot.width = measured.layout_size.width;
        slot.height = measured.layout_size.height;
        slot.x = current_x;
        slot.y = config_.center_vertically
            ? std::max(config_.margin,
                       (config_.canvas_height - slot.height) / 2.0)
            : config_.margin;
        layout[id] = slot;
        current_x += slot.width + config_.padding;
    }
    return layout;
}

std::map<std::string, WidgetLayout> LayoutManager::calculate_grid_layout(
    const std::map<std::string, MeasuredElement>& widgets) const {
    std::map<std::string, WidgetLayout> layout;
    if (widgets.empty()) {
        return layout;
    }

    const std::size_t columns = static_cast<std::size_t>(
        std::max(1, config_.grid_columns));
    const std::size_t rows = (widgets.size() + columns - 1) / columns;
    std::vector<double> column_widths(columns, 0.0);
    std::vector<double> row_heights(rows, 0.0);
    std::vector<std::pair<std::string, const MeasuredElement*>> ordered;
    ordered.reserve(widgets.size());

    std::size_t index = 0;
    for (const auto& [id, measured] : widgets) {
        ordered.push_back({id, &measured});
        column_widths[index % columns] = std::max(
            column_widths[index % columns], measured.layout_size.width);
        row_heights[index / columns] = std::max(
            row_heights[index / columns], measured.layout_size.height);
        ++index;
    }

    double total_width = 0.0;
    for (double width : column_widths) total_width += width;
    total_width += (columns - 1) * config_.padding;
    double total_height = 0.0;
    for (double height : row_heights) total_height += height;
    total_height += (rows - 1) * config_.padding;

    const double start_x = config_.center_horizontally
        ? std::max(config_.margin, (config_.canvas_width - total_width) / 2.0)
        : config_.margin;
    const double start_y = config_.center_vertically
        ? std::max(config_.margin, (config_.canvas_height - total_height) / 2.0)
        : config_.margin;

    std::vector<double> column_x(columns, start_x);
    for (std::size_t column = 1; column < columns; ++column) {
        column_x[column] = column_x[column - 1] +
            column_widths[column - 1] + config_.padding;
    }
    std::vector<double> row_y(rows, start_y);
    for (std::size_t row = 1; row < rows; ++row) {
        row_y[row] = row_y[row - 1] + row_heights[row - 1] + config_.padding;
    }

    for (std::size_t i = 0; i < ordered.size(); ++i) {
        const std::size_t column = i % columns;
        const std::size_t row = i / columns;
        const auto& measured = *ordered[i].second;
        WidgetLayout slot;
        slot.width = measured.layout_size.width;
        slot.height = measured.layout_size.height;
        slot.x = column_x[column] + (column_widths[column] - slot.width) / 2.0;
        slot.y = row_y[row] + (row_heights[row] - slot.height) / 2.0;
        layout[ordered[i].first] = slot;
    }
    return layout;
}

std::map<std::string, WidgetLayout> LayoutManager::calculate_flow_layout(
    const std::map<std::string, MeasuredElement>& widgets) const {
    std::map<std::string, WidgetLayout> layout;
    if (widgets.empty()) {
        return layout;
    }

    struct Row {
        std::vector<std::pair<std::string, const MeasuredElement*>> widgets;
        double width = 0.0;
        double height = 0.0;
    };

    const double available_width =
        std::max(0.0, config_.canvas_width - 2.0 * config_.margin);
    std::vector<Row> rows(1);
    for (const auto& [id, measured] : widgets) {
        Row* row = &rows.back();
        const double required_width = row->widgets.empty()
            ? measured.layout_size.width
            : row->width + config_.padding + measured.layout_size.width;
        if (!row->widgets.empty() && required_width > available_width) {
            rows.emplace_back();
            row = &rows.back();
        }

        if (!row->widgets.empty()) {
            row->width += config_.padding;
        }
        row->widgets.push_back({id, &measured});
        row->width += measured.layout_size.width;
        row->height = std::max(row->height, measured.layout_size.height);
    }

    double total_height = 0.0;
    for (const auto& row : rows) {
        total_height += row.height;
    }
    total_height += (rows.size() - 1) * config_.padding;

    double current_y = config_.center_vertically
        ? std::max(config_.margin,
                   (config_.canvas_height - total_height) / 2.0)
        : config_.margin;
    for (const auto& row : rows) {
        double current_x = config_.center_horizontally
            ? std::max(config_.margin,
                       (config_.canvas_width - row.width) / 2.0)
            : config_.margin;
        for (const auto& [id, measured] : row.widgets) {
            WidgetLayout slot;
            slot.width = measured->layout_size.width;
            slot.height = measured->layout_size.height;
            slot.x = current_x;
            slot.y = current_y + (row.height - slot.height) / 2.0;
            layout[id] = slot;
            current_x += slot.width + config_.padding;
        }
        current_y += row.height + config_.padding;
    }
    return layout;
}

std::map<std::string, WidgetLayout> LayoutManager::calculate_layout(
    const std::map<std::string, MeasuredElement>& widgets) const {
    
    switch (config_.strategy) {
        case LayoutStrategy::Flow:
            return calculate_flow_layout(widgets);
        case LayoutStrategy::VerticalStack:
            return calculate_vertical_layout(widgets);
        case LayoutStrategy::HorizontalStack:
            return calculate_horizontal_layout(widgets);
        case LayoutStrategy::Grid:
            return calculate_grid_layout(widgets);
        case LayoutStrategy::Free:
            // Return empty layout - widgets keep their current positions
            return {};
        default:
            return calculate_vertical_layout(widgets);
    }
}

void LayoutManager::apply_layout(
    const std::map<std::string, WidgetLayout>& layout,
    std::map<std::string, std::unique_ptr<Widget>>& widgets) const {
    
    for (const auto& [widget_id, widget_layout] : layout) {
        auto it = widgets.find(widget_id);
        if (it != widgets.end()) {
            it->second->set_position(widget_layout.x, widget_layout.y);
        }
    }
}

} // namespace internal

// Public API implementations
void set_layout_strategy(internal::LayoutStrategy strategy) {
    auto& state = internal::State::instance();
    auto config = state.layout_manager().config();
    config.strategy = strategy;
    state.layout_manager().set_config(config);
}

void set_canvas_size(double width, double height) {
    auto& state = internal::State::instance();
    auto config = state.layout_manager().config();
    config.canvas_width = width;
    config.canvas_height = height;
    state.layout_manager().set_config(config);
}

void set_layout_margins(double margin, double padding) {
    auto& state = internal::State::instance();
    auto config = state.layout_manager().config();
    config.margin = margin;
    config.padding = padding;
    state.layout_manager().set_config(config);
}

void set_grid_columns(int columns) {
    auto& state = internal::State::instance();
    auto config = state.layout_manager().config();
    config.grid_columns = columns;
    state.layout_manager().set_config(config);
}

void enable_auto_layout(bool enabled) {
    auto& state = internal::State::instance();
    auto config = state.layout_manager().config();
    if (enabled && config.strategy == internal::LayoutStrategy::Free) {
        config.strategy = internal::LayoutStrategy::Flow;
    } else if (!enabled) {
        config.strategy = internal::LayoutStrategy::Free;
    }
    state.layout_manager().set_config(config);
}

void disable_auto_layout() {
    enable_auto_layout(false);
}

// Manual positioning functions - these automatically disable auto-layout
void set_widget_position(const std::string& id, double x, double y) {
    // Switch to free layout to prevent auto-layout from overriding manual positioning
    auto& state = internal::State::instance();
    auto config = state.layout_manager().config();
    config.strategy = internal::LayoutStrategy::Free;
    state.layout_manager().set_config(config);
    
    // Set the widget position
    auto* widget = state.get_widget(id);
    if (widget) {
        widget->set_position(x, y);
    }
}

void center_widget_horizontally(const std::string& id, double canvas_width) {
    // Switch to free layout
    auto& state = internal::State::instance();
    auto config = state.layout_manager().config();
    config.strategy = internal::LayoutStrategy::Free;
    config.canvas_width = canvas_width; // Update canvas width for consistency
    state.layout_manager().set_config(config);
    
    auto* widget = state.get_widget(id);
    if (widget) {
        widget->calculate_dimensions();
        double x = (canvas_width - widget->width()) / 2;
        widget->set_position(x, widget->y());
    }
}

void center_widget_vertically(const std::string& id, double canvas_height) {
    // Switch to free layout
    auto& state = internal::State::instance();
    auto config = state.layout_manager().config();
    config.strategy = internal::LayoutStrategy::Free;
    config.canvas_height = canvas_height; // Update canvas height for consistency
    state.layout_manager().set_config(config);
    
    auto* widget = state.get_widget(id);
    if (widget) {
        widget->calculate_dimensions();
        double y = (canvas_height - widget->height()) / 2;
        widget->set_position(widget->x(), y);
    }
}

void center_widget(const std::string& id, double canvas_width, double canvas_height) {
    // Switch to free layout
    auto& state = internal::State::instance();
    auto config = state.layout_manager().config();
    config.strategy = internal::LayoutStrategy::Free;
    config.canvas_width = canvas_width;
    config.canvas_height = canvas_height;
    state.layout_manager().set_config(config);
    
    auto* widget = state.get_widget(id);
    if (widget) {
        widget->calculate_dimensions();
        double x = (canvas_width - widget->width()) / 2;
        double y = (canvas_height - widget->height()) / 2;
        widget->set_position(x, y);
    }
}

void position_widget_bottom_center(const std::string& id, double canvas_width, double canvas_height, double bottom_margin) {
    // Switch to free layout
    auto& state = internal::State::instance();
    auto config = state.layout_manager().config();
    config.strategy = internal::LayoutStrategy::Free;
    config.canvas_width = canvas_width;
    config.canvas_height = canvas_height;
    state.layout_manager().set_config(config);
    
    auto* widget = state.get_widget(id);
    if (widget) {
        widget->calculate_dimensions();
        double x = (canvas_width - widget->width()) / 2;
        double y = canvas_height - widget->height() - bottom_margin;
        widget->set_position(x, y);
    }
}

} // namespace edulcni 
