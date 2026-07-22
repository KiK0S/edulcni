/**
 * Array widget for edulcni
 */
#pragma once

#include <vector>
#include <unordered_set>
#include <type_traits>
#include <algorithm>
#include <sstream>
#include <string>
#include "edulcni/core/widget.hpp"
#include "edulcni/core/state.hpp"
#include "edulcni/core/render.hpp"
#include "edulcni/core/measurement.hpp"

namespace edulcni {
namespace internal {

class LabelWidget : public Widget {
  
public:
    LabelWidget(std::string id) : Widget(std::move(id)) {}
    const static constexpr double CELL_WIDTH = 60;
    const static constexpr double CELL_HEIGHT = 40;
    // Calculate dimensions based on array size
    void calculate_dimensions() override {
        render::LabeledBoxStyle style;
        style.minimum_size = {CELL_WIDTH, CELL_HEIGHT};
        const auto layout = render::layout_labeled_box({display_text()}, style);
        width_ = layout.size.width;
        height_ = layout.size.height;
    }

    std::string value_;

    // Generate rendering instructions for the array
    std::unique_ptr<render::Element> render() const override {
        
        // Create a group to hold all elements
        auto group = std::make_unique<render::Group>();
        
        render::LabeledBoxStyle style;
        style.minimum_size = {CELL_WIDTH, CELL_HEIGHT};
        const auto layout = render::layout_labeled_box({display_text()}, style);
        group->add(std::make_unique<render::Rectangle>(
            0, 0, layout.size.width, layout.size.height,
            render::Color::White(), render::Color::Black(), 1.0
        ));
        
        // Cell value
        group->add(std::make_unique<render::Text>(
            layout.size.width / 2, layout.line_y.front(), display_text(),
            style.text_style, render::Color::Black()
        ));
        return group;
    }

    void update(std::string label) {
        value_ = std::move(label);
        calculate_dimensions();
    }

private:
    std::string display_text() const { return id_ + ": " + value_; }
};

} // namespace internal

// Type deduction function to create the right widget type
template<typename T>
void label_widget(const std::string& id, T val) {
   
    auto* widget = internal::State::instance()
        .get_or_create_widget<internal::LabelWidget>(id);
    widget->update(edulcni::internal::to_string_any(val));
}

} // namespace edulcni 
