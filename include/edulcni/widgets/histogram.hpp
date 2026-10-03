#pragma once

#include <cmath>
#include <stdexcept>
#include "edulcni/widgets/array.hpp"

namespace edulcni {
namespace internal {

class HistogramWidget : public ArrayWidgetBase {
    std::vector<double> heights_;
    std::vector<std::string> labels_;
    struct Rectangle { int first; int last; double height; };
    std::optional<Rectangle> rectangle_;
    static constexpr double BAR_WIDTH = 60.0;
    static constexpr double PLOT_HEIGHT = 180.0;

    double scale() const {
        double maximum = 0.0;
        for (double height : heights_) maximum = std::max(maximum, height);
        return maximum > 0.0 ? PLOT_HEIGHT / maximum : 1.0;
    }

public:
    explicit HistogramWidget(std::string id) : ArrayWidgetBase(std::move(id)) {}

    void update(std::vector<double> heights, std::vector<std::string> labels) {
        for (double height : heights) {
            if (!std::isfinite(height) || height < 0.0) {
                throw std::invalid_argument("histogram heights must be finite and nonnegative");
            }
        }
        heights_ = std::move(heights);
        labels_ = std::move(labels);
        clear_highlights();
        clear_underlines();
        rectangle_.reset();
        calculate_dimensions();
    }

    void set_rectangle(int first, int last, double height) {
        if (first < 0 || last < first || last >= static_cast<int>(size()) ||
            !std::isfinite(height) || height < 0.0) {
            throw std::invalid_argument("invalid histogram rectangle");
        }
        for (int i = first; i <= last; ++i) {
            if (height > heights_[i]) {
                throw std::invalid_argument("histogram rectangle exceeds a bar height");
            }
        }
        rectangle_ = Rectangle{first, last, height};
    }

    size_t size() const override { return heights_.size(); }
    std::vector<std::string> get_display_values() const override { return labels_; }

    void calculate_dimensions() override {
        width_ = BAR_WIDTH * size();
        height_ = heights_.empty() ? 0.0 : PLOT_HEIGHT + 36.0;
    }

    std::optional<render::Bounds> anchor_bounds(const ElementAddress& address) const override {
        if (address.kind != ElementAddressKind::Index) return std::nullopt;
        const int i = address.first;
        if (i == -1 || i == static_cast<int>(size())) {
            return render::Bounds::from_rect(
                i == -1 ? -5.0 : BAR_WIDTH * size(), 0.0, 5.0, PLOT_HEIGHT);
        }
        if (i < 0 || i >= static_cast<int>(size())) return std::nullopt;
        const double height = heights_[i] * scale();
        return render::Bounds::from_rect(i * BAR_WIDTH, PLOT_HEIGHT - height,
                                        BAR_WIDTH, std::max(1.0, height));
    }

    std::unique_ptr<render::Element> render() const override {
        auto group = std::make_unique<render::Group>();
        if (heights_.empty()) return group;
        const double unit = scale();
        render::TextStyle label_style;
        label_style.vertical_align = render::VerticalAlign::Bottom;
        render::TextStyle index_style;
        index_style.font_size = 10.0;
        index_style.vertical_align = render::VerticalAlign::Top;
        for (size_t i = 0; i < size(); ++i) {
            const double x = i * BAR_WIDTH;
            const double height = heights_[i] * unit;
            group->add(std::make_unique<render::Rectangle>(
                x, PLOT_HEIGHT - height, BAR_WIDTH, height,
                highlights_.count(static_cast<int>(i)) ? render::Color::Highlight()
                                                       : render::Color(210, 226, 245),
                render::Color(85, 105, 130), 1.0));
            group->add(std::make_unique<render::Text>(
                x + BAR_WIDTH / 2.0, PLOT_HEIGHT - height - 5.0,
                labels_[i], label_style));
            group->add(std::make_unique<render::Text>(
                x + BAR_WIDTH / 2.0, PLOT_HEIGHT + 10.0,
                std::to_string(i), index_style, render::Color(125, 132, 145)));
            if (underlines_.count(static_cast<int>(i))) {
                group->add(std::make_unique<render::Line>(
                    x + 4.0, PLOT_HEIGHT + 4.0, x + BAR_WIDTH - 4.0,
                    PLOT_HEIGHT + 4.0, render::Color(35, 91, 156), 3.0));
            }
        }
        if (rectangle_) {
            const auto& rect = *rectangle_;
            const double height = rect.height * unit;
            group->add(std::make_unique<render::Rectangle>(
                rect.first * BAR_WIDTH, PLOT_HEIGHT - height,
                (rect.last - rect.first + 1) * BAR_WIDTH, height,
                render::Color(38, 160, 90, 45), render::Color(20, 135, 70), 3.0));
        }
        return group;
    }
};

} // namespace internal
} // namespace edulcni
