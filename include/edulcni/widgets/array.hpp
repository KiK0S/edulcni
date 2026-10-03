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
#include "edulcni/utils/to_string.hpp"

namespace edulcni {

DEFINE_WIDGET_TYPE(Array)

template<typename Iterator>
ArrayIDType array_widget(const ArrayIDType& id, Iterator begin, Iterator end);
template<typename T>
ArrayIDType vector_widget(const ArrayIDType& id, const std::vector<T>& v);
template<typename T, size_t N>
ArrayIDType array_widget(const ArrayIDType& id, const T (&arr)[N]);
ArrayIDType array_widget(const ArrayIDType& id, std::initializer_list<int> v);
ArrayIDType string_widget(const ArrayIDType& id, const std::string& s);
ArrayIDType bigint_widget(const ArrayIDType& id, const std::string& s);
ArrayIDType bitint_widget(const ArrayIDType& id, int x);

// Common operations that work with any array widget type
void highlight_single(const ArrayIDType& id, int index);
void highlight_subsegment(const ArrayIDType& id, int start, int end);
template<typename Iterator>
void highlight_subsequence(const ArrayIDType& id, Iterator begin, Iterator end);
void highlight_subsequence(const ArrayIDType& id, std::initializer_list<int> indices);
void clear_highlights(const ArrayIDType& id);

// Get widget dimensions
std::pair<double, double> array_dimensions(const ArrayIDType& id);

namespace internal {

// Type-erased base array widget
class ArrayWidgetBase : public Widget {
protected:
    std::unordered_set<int> highlights_;
    std::unordered_set<int> underlines_;
    
    // Constants for layout
    static constexpr double CELL_WIDTH = 60;
    static constexpr double CELL_HEIGHT = 40;
    static constexpr double INDEX_HEIGHT = 16;
    static constexpr double PADDING = 5;

    std::vector<double> cell_widths() const {
        const auto values = get_display_values();
        std::vector<double> widths;
        widths.reserve(values.size());
        render::LabeledBoxStyle style;
        style.minimum_size = {CELL_WIDTH, CELL_HEIGHT};
        for (const auto& value : values) {
            widths.push_back(render::layout_labeled_box({value}, style).size.width);
        }
        return widths;
    }
    
public:
    ArrayWidgetBase(std::string id) : Widget(std::move(id)) {}
    
    void highlight(int index) {
        highlights_.insert(index);
    }
    
    void clear_highlights() {
        highlights_.clear();
    }

    void clear_focus_highlights() override {
        clear_highlights();
    }
    
    void underline(int index) { underlines_.insert(index); }
    void clear_underlines() { underlines_.clear(); }

    virtual size_t size() const = 0;
    virtual std::vector<std::string> get_display_values() const = 0;
    
    // Calculate dimensions based on array size
    void calculate_dimensions() override {
        const auto values = get_display_values();
        const auto widths = cell_widths();
        width_ = 0.0;
        height_ = values.empty() ? 0.0 : CELL_HEIGHT + INDEX_HEIGHT;
        for (const double width : widths) width_ += width;
        if (values.size() > 1) {
            width_ += static_cast<double>(values.size() - 1) * PADDING;
        }
    }

    std::optional<render::Bounds> anchor_bounds(
        const ElementAddress& address) const override {
        if (address.kind != ElementAddressKind::Index) {
            return std::nullopt;
        }
        const auto widths = cell_widths();
        const int index = address.first;
        double x = 0.0;
        if (index == -1) {
            return render::Bounds::from_rect(
                -PADDING, 0.0, PADDING, CELL_HEIGHT);
        }
        if (index == static_cast<int>(widths.size())) {
            for (double width : widths) x += width + PADDING;
            x -= widths.empty() ? 0.0 : PADDING;
            return render::Bounds::from_rect(
                x, 0.0, PADDING, CELL_HEIGHT);
        }
        if (index < 0 || index >= static_cast<int>(widths.size())) {
            return std::nullopt;
        }
        for (int current = 0; current < index; ++current) {
            x += widths[current] + PADDING;
        }
        return render::Bounds::from_rect(
            x, 0.0, widths[index], CELL_HEIGHT);
    }
    
    // Generate rendering instructions for the array
    std::unique_ptr<render::Element> render() const override {
        // Get string representation of values
        std::vector<std::string> values = get_display_values();
        
        // Create a group to hold all elements
        auto group = std::make_unique<render::Group>();
        
        render::LabeledBoxStyle style;
        style.minimum_size = {CELL_WIDTH, CELL_HEIGHT};
        double x = 0.0;
        for (size_t i = 0; i < values.size(); i++) {
            const auto layout = render::layout_labeled_box({values[i]}, style);
            double y = 0;
            
            // Create a cell group
            auto cell_group = std::make_unique<render::Group>(x, y);
            
            // Cell background
            render::Color bgColor = render::Color::White();
            if (highlights_.find(i) != highlights_.end()) {
                bgColor = render::Color::Highlight();
            }
            
            cell_group->add(std::make_unique<render::Rectangle>(
                0, 0, layout.size.width, layout.size.height,
                bgColor, render::Color::Black(), 1.0
            ));
            
            // Cell value
            cell_group->add(std::make_unique<render::Text>(
                layout.size.width / 2, layout.line_y.front(), values[i],
                style.text_style, render::Color::Black()
            ));

            render::TextStyle index_style;
            index_style.font_size = 10.0;
            index_style.horizontal_align = render::HorizontalAlign::Center;
            index_style.vertical_align = render::VerticalAlign::Top;
            cell_group->add(std::make_unique<render::Text>(
                layout.size.width / 2, CELL_HEIGHT + 3.0,
                std::to_string(i), index_style, render::Color(125, 132, 145)));
            
            if (underlines_.count(static_cast<int>(i))) {
                cell_group->add(std::make_unique<render::Line>(
                    3.0, CELL_HEIGHT - 3.0, layout.size.width - 3.0,
                    CELL_HEIGHT - 3.0, render::Color(35, 91, 156), 3.0));
            }

            // Add cell to main group
            group->add(std::move(cell_group));
            x += layout.size.width + PADDING;
        }
        
        return group;
    }
};

// Typed array widget implementation
template<typename T>
class ArrayWidget : public ArrayWidgetBase {
private:
    std::vector<T> data_;
    
public:
    ArrayWidget(std::string id) : ArrayWidgetBase(std::move(id)) {}
    
    template<typename Iterator>
    void update(Iterator begin, Iterator end) {
        data_.clear();
        data_.insert(data_.end(), begin, end);
        clear_highlights();
        clear_underlines();
        calculate_dimensions();
    }
    
    size_t size() const override {
        return data_.size();
    }
    
    std::vector<std::string> get_display_values() const override {
        std::vector<std::string> result;
        for (const auto& item : data_) {
            result.push_back(to_string_any(item));
        }
        return result;
    }
};

} // namespace internal

// Type deduction function to create the right widget type
template<typename Iterator>
ArrayIDType array_widget(const ArrayIDType& id, Iterator begin, Iterator end) {
    using ValueType = typename std::iterator_traits<Iterator>::value_type;
    
    auto* widget = internal::State::instance()
        .get_or_create_widget<internal::ArrayWidget<ValueType>>(id);
    widget->update(begin, end);
    return id;
}


template<typename T>
ArrayIDType vector_widget(const ArrayIDType& id, const std::vector<T>& v) {
    return array_widget(id, v.begin(), v.end());
}

// Overload for C-style arrays
template<typename T, size_t N>
ArrayIDType array_widget(const ArrayIDType& id, const T (&arr)[N]) {
    return array_widget(id, std::begin(arr), std::end(arr));
}

} // namespace edulcni 
