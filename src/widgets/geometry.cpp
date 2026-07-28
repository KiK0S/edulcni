/**
 * Geometry widget implementation for edulcni
 */
#include "edulcni/widgets/geometry.hpp"
#include "edulcni/core/state.hpp"
#include "edulcni/core/render.hpp"
#include <iostream>
#include <sstream>
#include <cmath>

namespace edulcni {

// ============================================================================
// NON-TEMPLATE FUNCTION IMPLEMENTATIONS
// ============================================================================

GeometryIDType create_geometry_widget(const std::string& id, double width, double height, double grid_spacing) {
    auto& state = internal::State::instance();
    auto widget = state.get_or_create_widget<internal::GeometryWidgetBase>(id, width, height);
    widget->set_grid_spacing(grid_spacing);
    return id;
}

void clear_geometry(const GeometryIDType& widget_id) {
    auto& state = internal::State::instance();
    if (auto* widget = state.get_widget_typed<internal::GeometryWidgetBase>(widget_id)) {
        widget->clear_all_elements();
    }
}

void clear_highlights(const GeometryIDType& widget_id) {
    auto& state = internal::State::instance();
    if (auto* widget = state.get_widget_typed<internal::GeometryWidgetBase>(widget_id)) {
        widget->clear_highlights();
    }
}

void set_grid(const GeometryIDType& widget_id, bool enabled, double spacing, const std::string& color) {
    auto& state = internal::State::instance();
    if (auto* widget = state.get_widget_typed<internal::GeometryWidgetBase>(widget_id)) {
        widget->set_grid_enabled(enabled);
        widget->set_grid_spacing(spacing);
        widget->set_grid_color(color);
    }
}

void set_coordinate_system(const GeometryIDType& widget_id, bool show_axes,
                          double origin_x, double origin_y, double scale_x, double scale_y) {
    auto& state = internal::State::instance();
    if (auto* widget = state.get_widget_typed<internal::GeometryWidgetBase>(widget_id)) {
        widget->set_axes_enabled(show_axes);
        if (origin_x >= 0 && origin_y >= 0) {
            widget->set_origin(origin_x, origin_y);
        }
        widget->set_scale(scale_x, scale_y);
    }
}

void enable_zoom_pan(const GeometryIDType& widget_id, bool enabled, double min_zoom, double max_zoom) {
    auto& state = internal::State::instance();
    if (auto* widget = state.get_widget_typed<internal::GeometryWidgetBase>(widget_id)) {
        widget->set_zoom_pan_enabled(enabled);
        widget->set_zoom_limits(min_zoom, max_zoom);
    }
}

void auto_scale_view(const GeometryIDType& widget_id, double padding_factor) {
    auto& state = internal::State::instance();
    if (auto* widget = state.get_widget_typed<internal::GeometryWidgetBase>(widget_id)) {
        widget->auto_scale(padding_factor);
    }
}

void register_geometry_click_handler(const GeometryIDType& widget_id, 
                                    std::function<void(double x, double y)> callback) {
    auto& state = internal::State::instance();
    if (auto* widget = state.get_widget_typed<internal::GeometryWidgetBase>(widget_id)) {
        widget->set_click_handler(std::move(callback));
    }
}

// ============================================================================
// WIDGET METHOD IMPLEMENTATIONS
// ============================================================================

namespace internal {

std::unique_ptr<render::Element> GeometryWidgetBase::render() const {
    auto group = std::make_unique<render::Group>();
    
    // Render grid and axes in screen coordinates (not affected by world transform)
    if (grid_enabled_) {
        render_grid(group.get());
    }
    if (axes_enabled_) {
        render_axes(group.get());
    }
    
    // Create a separate group for geometric elements
    auto elements_group = std::make_unique<render::Group>();
    
    // Apply combined transformation: zoom-pan + coordinate system
    double final_scale_x = scale_x_;
    double final_scale_y = scale_y_;
    double final_origin_x = origin_x_;
    double final_origin_y = origin_y_;
    
    if (zoom_pan_.enabled) {
        final_scale_x *= zoom_pan_.scale_x;
        final_scale_y *= zoom_pan_.scale_y;
        final_origin_x += zoom_pan_.offset_x;
        final_origin_y += zoom_pan_.offset_y;
    }
    
    elements_group->add(std::make_unique<render::Transform>(
        final_scale_x, 0, 0, final_scale_y, final_origin_x, final_origin_y
    ));
    
    // Render all geometric elements within this transformed group
    for (const auto& element : elements_) {
        render_element(elements_group.get(), element);
    }
    
    group->add(std::move(elements_group));
    
    return group;
}

void GeometryWidgetBase::render_grid(render::Group* group) const {
    if (!grid_enabled_ || grid_spacing_ <= 0) return;
    
    render::Color grid_color(224, 224, 224); // Default light gray
    if (grid_color_ == "#d0d0d0") {
        grid_color = render::Color(208, 208, 208);
    }
    
    for (double x = 0; x <= width_; x += grid_spacing_) {
        group->add(std::make_unique<render::Line>(x, 0, x, height_, grid_color, 0.5));
    }
    
    for (double y = 0; y <= height_; y += grid_spacing_) {
        group->add(std::make_unique<render::Line>(0, y, width_, y, grid_color, 0.5));
    }
}

void GeometryWidgetBase::render_axes(render::Group* group) const {
    if (!axes_enabled_) return;
    
    render::Color axis_color = render::Color::Black();
    
    group->add(std::make_unique<render::Line>(0, origin_y_, width_, origin_y_, axis_color, 1.0));
    group->add(std::make_unique<render::Line>(origin_x_, 0, origin_x_, height_, axis_color, 1.0));
    
    double tick_length = 8.0;
    int num_ticks = 5;

    for (int i = 0; i <= num_ticks; ++i) {
        double x = i * (width_ / num_ticks);
        group->add(std::make_unique<render::Line>(x, origin_y_ - tick_length/2, x, origin_y_ + tick_length/2, axis_color, 1.0));
        double world_x = (x - origin_x_) / scale_x_;
        group->add(std::make_unique<render::Text>(x, origin_y_ + 20, std::to_string(static_cast<int>(world_x)), "10px Arial", axis_color, "center"));
    }
    
    for (int i = 0; i <= num_ticks; ++i) {
        double y = i * (height_ / num_ticks);
        group->add(std::make_unique<render::Line>(origin_x_ - tick_length/2, y, origin_x_ + tick_length/2, y, axis_color, 1.0));
        double world_y = (y - origin_y_) / scale_y_;
        group->add(std::make_unique<render::Text>(origin_x_ - 10, y, std::to_string(static_cast<int>(world_y)), "10px Arial", axis_color, "right"));
    }
    
    group->add(std::make_unique<render::Text>(width_ - 20, origin_y_ - 10, "x", "12px Arial", axis_color, "center"));
    group->add(std::make_unique<render::Text>(origin_x_ + 10, 20, "y", "12px Arial", axis_color, "center"));
}

void GeometryWidgetBase::render_element(render::Group* group, const GeometryElement& element) const {
    const double final_scale_x =
        scale_x_ * (zoom_pan_.enabled ? zoom_pan_.scale_x : 1.0);
    const double final_scale_y =
        scale_y_ * (zoom_pan_.enabled ? zoom_pan_.scale_y : 1.0);
    const double final_origin_x =
        origin_x_ + (zoom_pan_.enabled ? zoom_pan_.offset_x : 0.0);
    const double final_origin_y =
        origin_y_ + (zoom_pan_.enabled ? zoom_pan_.offset_y : 0.0);
    const double decoration_scale = std::max(
        1e-9, std::min(std::abs(final_scale_x), std::abs(final_scale_y)));

    const double world_x1 = (0.0 - final_origin_x) / final_scale_x;
    const double world_x2 = (width_ - final_origin_x) / final_scale_x;
    const double world_y1 = (0.0 - final_origin_y) / final_scale_y;
    const double world_y2 = (height_ - final_origin_y) / final_scale_y;
    const double visible_min_x = std::min(world_x1, world_x2);
    const double visible_max_x = std::max(world_x1, world_x2);
    const double visible_min_y = std::min(world_y1, world_y2);
    const double visible_max_y = std::max(world_y1, world_y2);

    auto clip_infinite_line = [&](double x, double y, double dx, double dy,
                                  double& clipped_x1, double& clipped_y1,
                                  double& clipped_x2, double& clipped_y2) {
        double first = std::numeric_limits<double>::lowest();
        double last = std::numeric_limits<double>::max();

        auto clip_axis = [&](double position, double direction,
                             double minimum, double maximum) {
            if (std::abs(direction) < 1e-12) {
                return position >= minimum && position <= maximum;
            }
            double enter = (minimum - position) / direction;
            double leave = (maximum - position) / direction;
            if (enter > leave) {
                std::swap(enter, leave);
            }
            first = std::max(first, enter);
            last = std::min(last, leave);
            return first <= last;
        };

        if (!clip_axis(x, dx, visible_min_x, visible_max_x) ||
            !clip_axis(y, dy, visible_min_y, visible_max_y)) {
            return false;
        }
        clipped_x1 = x + first * dx;
        clipped_y1 = y + first * dy;
        clipped_x2 = x + last * dx;
        clipped_y2 = y + last * dy;
        return true;
    };

     switch (element.type) {
        case GeometryElement::Type::POINT: {
            if (element.data.size() >= 3) {
                double world_x = element.data[0];
                double world_y = element.data[1];
                double radius = element.data[2] / decoration_scale;
                
                render::Color point_color = render::Color::Black();
                if (element.color == "red") point_color = render::Color::Red();
                else if (element.color == "blue") point_color = render::Color::Blue();
                else if (element.color == "green") point_color = render::Color::Green();
                else if (element.color == "yellow") point_color = render::Color::Yellow();
                else if (element.color == "purple") point_color = render::Color(128, 0, 128);
                else if (element.color == "cyan") point_color = render::Color(0, 255, 255);
                else if (element.color == "gray") point_color = render::Color(128, 128, 128);
                
                group->add(std::make_unique<render::Circle>(
                    world_x, world_y, radius, point_color, render::Color::Black(), 1.0
                ));
                
                if (!element.label.empty()) {
                    group->add(std::make_unique<render::Text>(
                        world_x + radius + 5.0 / decoration_scale, world_y,
                        element.label, "12px Arial",
                        render::Color::Black(), "left"
                    ));
                }
            }
            break;
        }
        
        case GeometryElement::Type::SEGMENT: {
            if (element.data.size() >= 4) {
                double world_x1 = element.data[0];
                double world_y1 = element.data[1];
                double world_x2 = element.data[2];
                double world_y2 = element.data[3];
                double width = element.data.size() > 4 ? element.data[4] : 1.0;
                
                render::Color line_color = render::Color::Black();
                if (element.color == "red") line_color = render::Color::Red();
                else if (element.color == "blue") line_color = render::Color::Blue();
                else if (element.color == "green") line_color = render::Color::Green();
                else if (element.color == "purple") line_color = render::Color(128, 0, 128);
                else if (element.color == "orange") line_color = render::Color(255, 165, 0);
                
                group->add(std::make_unique<render::Line>(
                    world_x1, world_y1, world_x2, world_y2, line_color, width
                ));
            }
            break;
        }
        
        case GeometryElement::Type::LINE: {
            if (element.data.size() >= 4) {
                double world_x = element.data[0];
                double world_y = element.data[1];
                double dx = element.data[2];
                double dy = element.data[3];
                double width = element.data.size() > 4 ? element.data[4] : 1.0;
                
                double clipped_x1;
                double clipped_y1;
                double clipped_x2;
                double clipped_y2;
                if (!clip_infinite_line(
                        world_x, world_y, dx, dy,
                        clipped_x1, clipped_y1, clipped_x2, clipped_y2)) {
                    break;
                }
                
                render::Color line_color = render::Color::Black();
                if (element.color == "red") line_color = render::Color::Red();
                else if (element.color == "blue") line_color = render::Color::Blue();
                else if (element.color == "green") line_color = render::Color::Green();
                
                group->add(std::make_unique<render::Line>(
                    clipped_x1, clipped_y1, clipped_x2, clipped_y2,
                    line_color, width
                ));
            }
            break;
        }
        
        case GeometryElement::Type::CIRCLE: {
            if (element.data.size() >= 3) {
                double world_x = element.data[0];
                double world_y = element.data[1];
                double radius = element.data[2];
                
                render::Color fill_color = render::Color(255, 255, 255, 0); 
                render::Color stroke_color = render::Color::Black();
                
                if (element.stroke_color == "red") stroke_color = render::Color::Red();
                else if (element.stroke_color == "blue") stroke_color = render::Color::Blue();
                else if (element.stroke_color == "green") stroke_color = render::Color::Green();
                else if (element.stroke_color == "brown") stroke_color = render::Color(139, 69, 19);
                else if (element.stroke_color == "gold") stroke_color = render::Color(255, 215, 0);
                
                if (element.fill) {
                    if (element.color.rfind("rgba", 0) == 0) {
                        // basic parsing for example colors
                        if (element.color.find("255, 0, 0") != std::string::npos) fill_color = render::Color(255, 0, 0, 76); // 0.3 alpha
                        else if (element.color.find("0, 255, 0") != std::string::npos) fill_color = render::Color(0, 255, 0, 76);
                        else if (element.color.find("0, 0, 255") != std::string::npos) fill_color = render::Color(0, 0, 255, 51); // 0.2 alpha
                        else if (element.color.find("255, 165, 0") != std::string::npos) fill_color = render::Color(255, 165, 0, 51);
                        else if (element.color.find("255, 255, 0") != std::string::npos) fill_color = render::Color(255, 255, 0, 102); // 0.4 alpha
                    }
                }
                
                group->add(std::make_unique<render::Circle>(
                    world_x, world_y, radius, fill_color, stroke_color, element.stroke_width
                ));
            }
            break;
        }
        
        case GeometryElement::Type::POLYGON: {
            if (element.data.size() >= 6) { 
                render::Color stroke_color = render::Color::Black();
                if (element.stroke_color == "red") stroke_color = render::Color::Red();
                else if (element.stroke_color == "blue") stroke_color = render::Color::Blue();
                else if (element.stroke_color == "green") stroke_color = render::Color::Green();
                else if (element.stroke_color == "gold") stroke_color = render::Color(255, 215, 0);
                
                for (size_t i = 0; i < element.data.size() - 2; i += 2) {
                    group->add(std::make_unique<render::Line>(
                        element.data[i], element.data[i+1], element.data[i+2], element.data[i+3], 
                        stroke_color, element.stroke_width
                    ));
                }
                
                if (element.data.size() >= 4) {
                    group->add(std::make_unique<render::Line>(
                        element.data[element.data.size() - 2],
                        element.data.back(), element.data[0], element.data[1],
                        stroke_color, element.stroke_width
                    ));
                }
            }
            break;
        }
        
        case GeometryElement::Type::HALFPLANE: {
             if (element.data.size() >= 4) {
                double world_x = element.data[0];
                double world_y = element.data[1];
                double dx = element.data[2];
                double dy = element.data[3];
                const double direction_length = std::hypot(dx, dy);
                if (direction_length < 1e-12) {
                    break;
                }
                
                render::Color boundary_color = render::Color::Black();
                if (element.stroke_color == "blue") boundary_color = render::Color::Blue();
                else if (element.stroke_color == "orange") boundary_color = render::Color(255, 165, 0);
                
                double clipped_x1;
                double clipped_y1;
                double clipped_x2;
                double clipped_y2;
                if (!clip_infinite_line(
                        world_x, world_y, dx, dy,
                        clipped_x1, clipped_y1, clipped_x2, clipped_y2)) {
                    break;
                }

                const double normal_x = -dy / direction_length;
                const double normal_y = dx / direction_length;
                const std::pair<double, double> corners[] = {
                    {visible_min_x, visible_min_y},
                    {visible_min_x, visible_max_y},
                    {visible_max_x, visible_min_y},
                    {visible_max_x, visible_max_y},
                };
                double maximum_inside_distance = 0.0;
                for (const auto& corner : corners) {
                    maximum_inside_distance = std::max(
                        maximum_inside_distance,
                        (corner.first - world_x) * normal_x +
                            (corner.second - world_y) * normal_y);
                }
                const double hatch_spacing = 10.0 / decoration_scale;
                const render::Color hatch_color(100, 181, 246, 72);
                for (double distance = hatch_spacing / 2.0;
                     distance <= maximum_inside_distance;
                     distance += hatch_spacing) {
                    double hatch_x1;
                    double hatch_y1;
                    double hatch_x2;
                    double hatch_y2;
                    if (clip_infinite_line(
                            world_x + normal_x * distance,
                            world_y + normal_y * distance,
                            dx, dy,
                            hatch_x1, hatch_y1, hatch_x2, hatch_y2)) {
                        group->add(std::make_unique<render::Line>(
                            hatch_x1, hatch_y1, hatch_x2, hatch_y2,
                            hatch_color, 6.0));
                    }
                }
                
                group->add(std::make_unique<render::Line>(
                    clipped_x1, clipped_y1, clipped_x2, clipped_y2,
                    boundary_color, 1.0
                ));

                const double direction_x = dx / direction_length;
                const double direction_y = dy / direction_length;
                const double arrow_length = 28.0 / decoration_scale;
                const double arrow_head = 7.0 / decoration_scale;
                const double center_x = (clipped_x1 + clipped_x2) / 2.0;
                const double center_y = (clipped_y1 + clipped_y2) / 2.0;
                const double arrow_start_x =
                    center_x - direction_x * arrow_length / 2.0;
                const double arrow_start_y =
                    center_y - direction_y * arrow_length / 2.0;
                const double arrow_end_x =
                    center_x + direction_x * arrow_length / 2.0;
                const double arrow_end_y =
                    center_y + direction_y * arrow_length / 2.0;
                group->add(std::make_unique<render::Line>(
                    arrow_start_x, arrow_start_y, arrow_end_x, arrow_end_y,
                    boundary_color, 2.0));
                group->add(std::make_unique<render::Line>(
                    arrow_end_x, arrow_end_y,
                    arrow_end_x - direction_x * arrow_head +
                        normal_x * arrow_head,
                    arrow_end_y - direction_y * arrow_head +
                        normal_y * arrow_head,
                    boundary_color, 2.0));
                group->add(std::make_unique<render::Line>(
                    arrow_end_x, arrow_end_y,
                    arrow_end_x - direction_x * arrow_head -
                        normal_x * arrow_head,
                    arrow_end_y - direction_y * arrow_head -
                        normal_y * arrow_head,
                    boundary_color, 2.0));
            }
            break;
        }
        
        case GeometryElement::Type::VECTOR: {
            if (element.data.size() >= 6) {
                double world_x = element.data[0];
                double world_y = element.data[1];
                double dx = element.data[2];
                double dy = element.data[3];
                double width = element.data[4];
                double head_size = element.data[5] / decoration_scale;
                
                render::Color vector_color = render::Color::Red();
                if (element.color == "purple") vector_color = render::Color(128, 0, 128);
                else if (element.color == "orange") vector_color = render::Color(255, 165, 0);
                
                double world_x2 = world_x + dx;
                double world_y2 = world_y + dy;
                
                group->add(std::make_unique<render::Line>(
                    world_x, world_y, world_x2, world_y2, vector_color, width
                ));
                
                double angle = atan2(dy, dx);
                double arrow_angle1 = angle + M_PI * 5.0 / 6.0;
                double arrow_angle2 = angle - M_PI * 5.0 / 6.0;
                
                double world_x3 = world_x2 + head_size * cos(arrow_angle1);
                double world_y3 = world_y2 + head_size * sin(arrow_angle1);
                double world_x4 = world_x2 + head_size * cos(arrow_angle2);
                double world_y4 = world_y2 + head_size * sin(arrow_angle2);
                
                group->add(std::make_unique<render::Line>(
                    world_x2, world_y2, world_x3, world_y3, vector_color, width
                ));
                
                group->add(std::make_unique<render::Line>(
                    world_x2, world_y2, world_x4, world_y4, vector_color, width
                ));
                
                if (!element.label.empty()) {
                    group->add(std::make_unique<render::Text>(
                        world_x2 + 5.0 / decoration_scale, world_y2,
                        element.label, "12px Arial",
                        render::Color::Black(), "left"
                    ));
                }
            }
            break;
        }
        
        case GeometryElement::Type::LABEL:
            break;
    }
}

} // namespace internal

} // namespace edulcni 
