/**
 * Matrix widget for edulcni
 */
#pragma once

#include <vector>
#include <unordered_set>
#include <type_traits>
#include <algorithm>
#include <sstream>
#include <string>
#include <utility>
#include "edulcni/core/widget.hpp"
#include "edulcni/core/state.hpp"
#include "edulcni/core/render.hpp"
#include "edulcni/core/measurement.hpp"
#include "edulcni/utils/to_string.hpp"

namespace edulcni {
namespace internal {


// Type-erased base matrix widget
class MatrixWidgetBase : public Widget {
protected:
    // Hash function for pair
    struct PairHash {
        template <class T1, class T2>
        std::size_t operator() (const std::pair<T1, T2>& pair) const {
            return std::hash<T1>()(pair.first) ^ std::hash<T2>()(pair.second);
        }
    };

    std::unordered_set<std::pair<int, int>, PairHash> highlights_;
    size_t rows_ = 0;
    size_t cols_ = 0;
    
    // Constants for layout
    static constexpr double CELL_WIDTH = 60;
    static constexpr double CELL_HEIGHT = 40;
    static constexpr double ROW_INDEX_WIDTH = 21;
    static constexpr double COLUMN_INDEX_HEIGHT = 21;
    static constexpr double PADDING = 5;

    std::vector<double> column_widths() const {
        const auto values = get_display_values();
        std::size_t column_count = 0;
        for (const auto& row : values) {
            column_count = std::max(column_count, row.size());
        }
        std::vector<double> widths(column_count, CELL_WIDTH);
        render::LabeledBoxStyle style;
        style.minimum_size = {CELL_WIDTH, CELL_HEIGHT};
        for (const auto& row : values) {
            for (std::size_t column = 0; column < row.size(); ++column) {
                widths[column] = std::max(
                    widths[column],
                    render::layout_labeled_box({row[column]}, style).size.width);
            }
        }
        return widths;
    }
    
    
public:
    MatrixWidgetBase(std::string id) : Widget(std::move(id)) {}
    
    void highlight(int row, int col) {
        highlights_.insert(std::make_pair(row, col));
    }
    
    void clear_highlights() {
        highlights_.clear();
    }

    void clear_focus_highlights() override {
        clear_highlights();
    }
    
    virtual size_t num_rows() const = 0;
    virtual size_t num_cols() const = 0;
    virtual std::vector<std::vector<std::string>> get_display_values() const = 0;

    std::optional<render::Bounds> anchor_bounds(
        const ElementAddress& address) const override {
        if (address.kind != ElementAddressKind::Cell) {
            return std::nullopt;
        }
        const auto values = get_display_values();
        const int row = address.first;
        const int column = address.second;
        if (row < 0 || row >= static_cast<int>(values.size()) ||
            column < 0 || column >= static_cast<int>(values[row].size())) {
            return std::nullopt;
        }
        const auto widths = column_widths();
        double x = ROW_INDEX_WIDTH;
        for (int current = 0; current < column; ++current) {
            x += widths[current] + PADDING;
        }
        const double y =
            COLUMN_INDEX_HEIGHT + row * (CELL_HEIGHT + PADDING);
        return render::Bounds::from_rect(
            x, y, widths[column], CELL_HEIGHT);
    }
    
    // Calculate dimensions based on matrix size
    void calculate_dimensions() override {
        const auto values = get_display_values();
        rows_ = values.size();
        cols_ = 0;
        for (const auto& row : values) cols_ = std::max(cols_, row.size());
        std::vector<double> column_widths(cols_, CELL_WIDTH);
        render::LabeledBoxStyle style;
        style.minimum_size = {CELL_WIDTH, CELL_HEIGHT};
        for (const auto& row : values) {
            for (std::size_t column = 0; column < row.size(); ++column) {
                column_widths[column] = std::max(
                    column_widths[column],
                    render::layout_labeled_box({row[column]}, style).size.width);
            }
        }
        width_ = rows_ > 0 ? ROW_INDEX_WIDTH : 0.0;
        for (double width : column_widths) width_ += width;
        if (cols_ > 1) width_ += static_cast<double>(cols_ - 1) * PADDING;
        height_ = rows_ > 0
            ? COLUMN_INDEX_HEIGHT + rows_ * CELL_HEIGHT +
                static_cast<double>(rows_ - 1) * PADDING
            : 0.0;
    }
    
    // Generate rendering instructions for the matrix
    std::unique_ptr<render::Element> render() const override {
        // Get string representation of values
        std::vector<std::vector<std::string>> values = get_display_values();
        
        // Create a group to hold all elements
        auto group = std::make_unique<render::Group>();
        
        std::size_t column_count = 0;
        for (const auto& row : values) column_count = std::max(column_count, row.size());
        std::vector<double> column_widths(column_count, CELL_WIDTH);
        render::LabeledBoxStyle style;
        style.minimum_size = {CELL_WIDTH, CELL_HEIGHT};
        for (const auto& row : values) {
            for (std::size_t column = 0; column < row.size(); ++column) {
                column_widths[column] = std::max(
                    column_widths[column],
                    render::layout_labeled_box({row[column]}, style).size.width);
            }
        }
        std::vector<double> column_x(column_count, 0.0);
        if (!column_x.empty()) {
            column_x[0] = ROW_INDEX_WIDTH;
        }
        for (std::size_t column = 1; column < column_count; ++column) {
            column_x[column] = column_x[column - 1] +
                column_widths[column - 1] + PADDING;
        }

        render::TextStyle index_style;
        index_style.font_size = 10.0;
        index_style.horizontal_align = render::HorizontalAlign::Center;
        index_style.vertical_align = render::VerticalAlign::Top;
        const render::Color index_color(125, 132, 145);

        for (std::size_t column = 0; column < column_count; ++column) {
            group->add(std::make_unique<render::Text>(
                column_x[column] + column_widths[column] / 2.0, 3.0,
                std::to_string(column), index_style, index_color));
        }

        for (size_t i = 0; i < values.size(); i++) {
            const double row_y =
                COLUMN_INDEX_HEIGHT + i * (CELL_HEIGHT + PADDING);
            group->add(std::make_unique<render::Text>(
                ROW_INDEX_WIDTH / 2.0, row_y + 12.0,
                std::to_string(i), index_style, index_color));

            for (size_t j = 0; j < values[i].size(); j++) {
                double x = column_x[j];
                double y = row_y;
                
                // Create a cell group
                auto cell_group = std::make_unique<render::Group>(x, y);
                
                // Cell background
                render::Color bgColor = render::Color::White();
                if (highlights_.find(std::make_pair(i, j)) != highlights_.end()) {
                    bgColor = render::Color::Highlight();
                }
                
                cell_group->add(std::make_unique<render::Rectangle>(
                    0, 0, column_widths[j], CELL_HEIGHT,
                    bgColor, render::Color::Black(), 1.0
                ));
                
                // Cell value
                cell_group->add(std::make_unique<render::Text>(
                    column_widths[j] / 2,
                    render::layout_labeled_box({values[i][j]}, style).line_y.front(),
                    values[i][j], style.text_style, render::Color::Black()
                ));
                
                // Add cell to main group
                group->add(std::move(cell_group));
            }
        }
        
        return group;
    }
};

// Typed matrix widget implementation
template<typename T>
class MatrixWidget : public MatrixWidgetBase {
private:
    std::vector<std::vector<T>> data_;
    
public:
    MatrixWidget(std::string id) : MatrixWidgetBase(std::move(id)) {}
    
    void update(const std::vector<std::vector<T>>& matrix) {
        data_ = matrix;
        clear_highlights();
        calculate_dimensions();
    }
    
    size_t num_rows() const override {
        return data_.size();
    }
    
    size_t num_cols() const override {
        size_t columns = 0;
        for (const auto& row : data_) columns = std::max(columns, row.size());
        return columns;
    }
    
    std::vector<std::vector<std::string>> get_display_values() const override {
        std::vector<std::vector<std::string>> result;
        for (const auto& row : data_) {
            std::vector<std::string> row_result;
            for (const auto& item : row) {
                row_result.push_back(to_string_any(item));
            }
            result.push_back(std::move(row_result));
        }
        return result;
    }
};

} // namespace internal

// Function to create and update a matrix widget
template<typename T>
void matrix_widget(const std::string& id, const std::vector<std::vector<T>>& matrix) {
    auto* widget = internal::State::instance()
        .get_or_create_widget<internal::MatrixWidget<T>>(id);
    widget->update(matrix);
}

// Common operations that work with any matrix widget type
void matrix_highlight(const std::string& id, int row, int col);
void matrix_clear_highlights(const std::string& id);

// Get widget dimensions
std::pair<double, double> matrix_dimensions(const std::string& id);

} // namespace edulcni
