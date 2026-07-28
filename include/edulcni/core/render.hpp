/**
 * Rendering primitives for edulcni
 */
#pragma once

#include <string>
#include <vector>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <memory>
#include <string_view>

#include "edulcni/live/display_frame.hpp"

namespace edulcni {
namespace render {

struct Size {
    double width = 0.0;
    double height = 0.0;
};

struct Insets {
    double top = 0.0;
    double right = 0.0;
    double bottom = 0.0;
    double left = 0.0;
};

enum class HorizontalAlign { Left, Center, Right };
enum class VerticalAlign { Top, Middle, Baseline, Bottom };

struct TextStyle {
    double font_size = 14.0;
    double line_height = 1.2;
    HorizontalAlign horizontal_align = HorizontalAlign::Center;
    VerticalAlign vertical_align = VerticalAlign::Middle;
};

struct TextMetrics {
    double width = 0.0;
    double height = 0.0;
    double ascent = 0.0;
    double descent = 0.0;
    std::size_t line_count = 0;
};

inline TextMetrics measure_text(std::string_view text, const TextStyle& style = {}) {
    const double font_size = std::max(0.0, style.font_size);
    const double line_advance = font_size * std::max(0.0, style.line_height);
    std::size_t current_columns = 0;
    std::size_t maximum_columns = 0;
    std::size_t line_count = 1;
    for (char character : text) {
        if (character == '\n') {
            maximum_columns = std::max(maximum_columns, current_columns);
            current_columns = 0;
            ++line_count;
        } else {
            ++current_columns;
        }
    }
    maximum_columns = std::max(maximum_columns, current_columns);

    TextMetrics metrics;
    metrics.width = static_cast<double>(maximum_columns) * font_size * 0.6;
    metrics.height = text.empty()
        ? 0.0
        : font_size + static_cast<double>(line_count - 1) * line_advance;
    metrics.ascent = font_size;
    metrics.descent = 0.0;
    metrics.line_count = text.empty() ? 0 : line_count;
    return metrics;
}

struct AffineTransform {
    double a = 1.0;
    double b = 0.0;
    double c = 0.0;
    double d = 1.0;
    double e = 0.0;
    double f = 0.0;

    std::pair<double, double> apply(double x, double y) const {
        return {a * x + c * y + e, b * x + d * y + f};
    }

    void concatenate(double next_a, double next_b, double next_c,
                     double next_d, double next_e, double next_f) {
        const double old_a = a;
        const double old_b = b;
        const double old_c = c;
        const double old_d = d;
        const double old_e = e;
        const double old_f = f;
        a = old_a * next_a + old_c * next_b;
        b = old_b * next_a + old_d * next_b;
        c = old_a * next_c + old_c * next_d;
        d = old_b * next_c + old_d * next_d;
        e = old_a * next_e + old_c * next_f + old_e;
        f = old_b * next_e + old_d * next_f + old_f;
    }
};

struct Bounds {
    double min_x;
    double min_y;
    double max_x;
    double max_y;

    static Bounds empty() {
        return Bounds{std::numeric_limits<double>::max(),
                      std::numeric_limits<double>::max(),
                      std::numeric_limits<double>::lowest(),
                      std::numeric_limits<double>::lowest()};
    }

    static Bounds from_point(double x, double y) {
        return Bounds{x, y, x, y};
    }

    static Bounds from_rect(double x, double y, double width, double height) {
        return Bounds{x, y, x + width, y + height};
    }

    bool is_empty() const {
        return min_x > max_x || min_y > max_y;
    }

    void expand(double x, double y) {
        if (is_empty()) {
            min_x = max_x = x;
            min_y = max_y = y;
            return;
        }
        min_x = std::min(min_x, x);
        min_y = std::min(min_y, y);
        max_x = std::max(max_x, x);
        max_y = std::max(max_y, y);
    }

    void expand(const Bounds& other) {
        if (other.is_empty()) {
            return;
        }
        if (is_empty()) {
            *this = other;
            return;
        }
        min_x = std::min(min_x, other.min_x);
        min_y = std::min(min_y, other.min_y);
        max_x = std::max(max_x, other.max_x);
        max_y = std::max(max_y, other.max_y);
    }

    void translate(double dx, double dy) {
        if (is_empty()) {
            return;
        }
        min_x += dx;
        max_x += dx;
        min_y += dy;
        max_y += dy;
    }

    double width() const {
        return is_empty() ? 0.0 : (max_x - min_x);
    }

    double height() const {
        return is_empty() ? 0.0 : (max_y - min_y);
    }
};

// Color type
struct Color {
    unsigned char r, g, b, a;
    
    Color(unsigned char r, unsigned char g, unsigned char b, unsigned char a = 255)
        : r(r), g(g), b(b), a(a) {}
    
    static Color Red() { return Color(255, 0, 0); }
    static Color Green() { return Color(0, 255, 0); }
    static Color Blue() { return Color(0, 0, 255); }
    static Color Yellow() { return Color(255, 255, 0); }
    static Color Black() { return Color(0, 0, 0); }
    static Color White() { return Color(255, 255, 255); }
    static Color Gray() { return Color(128, 128, 128); }
    static Color Highlight() { return Color(255, 235, 59); } // Yellow highlight
    static Color Transparent() { return Color(0, 0, 0, 0); }

    std::string to_css() const {
        std::ostringstream ss;
        if (a == 255) {
            ss << "rgb(" << (int)r << "," << (int)g << "," << (int)b << ")";
        } else {
            ss << "rgba(" << (int)r << "," << (int)g << "," << (int)b << "," << (a / 255.0) << ")";
        }
        return ss.str();
    }
};

// Base class for all rendering elements
class Element {
public:
    virtual ~Element() = default;
    virtual std::string to_canvas_js() const = 0;

    // Move the element to the right by the specified amount
    virtual void to_right(double offset) = 0;

    // Move the element down by the specified amount
    virtual void to_bottom(double offset) = 0;

    virtual Bounds bounds() const = 0;

    virtual void append_primitives(live::DisplayFrame& frame,
                                   AffineTransform& transform) const = 0;
};

inline Bounds primitive_bounds(const live::Primitive& primitive) {
    const double half_stroke = std::max(0.0, primitive.stroke_width) / 2.0;
    switch (primitive.kind) {
        case live::PrimitiveKind::Rectangle: {
            Bounds bounds = Bounds::from_point(
                primitive.x1 - half_stroke, primitive.y1 - half_stroke);
            bounds.expand(primitive.x1 + primitive.width + half_stroke,
                          primitive.y1 + primitive.height + half_stroke);
            return bounds;
        }
        case live::PrimitiveKind::Line: {
            Bounds bounds = Bounds::from_point(
                std::min(primitive.x1, primitive.x2) - half_stroke,
                std::min(primitive.y1, primitive.y2) - half_stroke);
            bounds.expand(std::max(primitive.x1, primitive.x2) + half_stroke,
                          std::max(primitive.y1, primitive.y2) + half_stroke);
            return bounds;
        }
        case live::PrimitiveKind::Text: {
            TextStyle style;
            style.font_size = primitive.font_size;
            style.vertical_align = VerticalAlign::Top;
            if (primitive.text_align == live::TextAlign::Left) {
                style.horizontal_align = HorizontalAlign::Left;
            } else if (primitive.text_align == live::TextAlign::Right) {
                style.horizontal_align = HorizontalAlign::Right;
            }
            const auto metrics = measure_text(primitive.text, style);
            double left = primitive.x1;
            if (style.horizontal_align == HorizontalAlign::Center) {
                left -= metrics.width / 2.0;
            } else if (style.horizontal_align == HorizontalAlign::Right) {
                left -= metrics.width;
            }
            Bounds bounds = Bounds::from_point(left, primitive.y1);
            bounds.expand(left + metrics.width, primitive.y1 + metrics.height);
            return bounds;
        }
        case live::PrimitiveKind::Ellipse: {
            Bounds bounds = Bounds::from_point(
                primitive.x1 - primitive.width - half_stroke,
                primitive.y1 - primitive.height - half_stroke);
            bounds.expand(primitive.x1 + primitive.width + half_stroke,
                          primitive.y1 + primitive.height + half_stroke);
            return bounds;
        }
    }
    return Bounds::empty();
}

inline Bounds paint_bounds(const Element& element) {
    live::DisplayFrame frame;
    AffineTransform transform;
    element.append_primitives(frame, transform);
    Bounds bounds = Bounds::empty();
    for (const auto& primitive : frame.primitives) {
        bounds.expand(primitive_bounds(primitive));
    }
    if (frame.primitives.empty()) {
        return element.bounds();
    }
    return bounds;
}

// Container for multiple elements
class Group : public Element {
private:
    std::vector<std::unique_ptr<Element>> children_;
    double x_ = 0, y_ = 0;
    
public:
    Group() = default;
    Group(double x, double y) : x_(x), y_(y) {}
    
    void add(std::unique_ptr<Element> element) {
        children_.push_back(std::move(element));
    }
    
    std::string to_canvas_js() const override {
        std::ostringstream js;
        js << "ctx.save();\n";
        js << "ctx.translate(" << x_ << ", " << y_ << ");\n";
        
        for (const auto& child : children_) {
            js << child->to_canvas_js();
        }
        
        js << "ctx.restore();\n";
        return js.str();
    }
    
    // Move the group and all its children to the right
    void to_right(double offset) override {
        x_ += offset;
    }
    
    // Move the group and all its children down
    void to_bottom(double offset) override {
        y_ += offset;
    }

    Bounds bounds() const override {
        Bounds total = Bounds::empty();
        for (const auto& child : children_) {
            Bounds child_bounds = child->bounds();
            child_bounds.translate(x_, y_);
            total.expand(child_bounds);
        }
        if (children_.empty()) {
            total = Bounds::from_point(x_, y_);
        }
        return total;
    }

    void append_primitives(live::DisplayFrame& frame,
                           AffineTransform& transform) const override {
        AffineTransform local = transform;
        local.concatenate(1.0, 0.0, 0.0, 1.0, x_, y_);
        for (const auto& child : children_) {
            child->append_primitives(frame, local);
        }
    }
};

// Rectangle element
class Rectangle : public Element {
private:
    double x_, y_, width_, height_;
    Color fill_color_;
    Color stroke_color_;
    double stroke_width_ = 1.0;
    
public:
    Rectangle(double x, double y, double width, double height, 
              Color fill = Color(255, 255, 255), 
              Color stroke = Color(0, 0, 0),
              double stroke_width = 1.0)
        : x_(x), y_(y), width_(width), height_(height), 
          fill_color_(fill), stroke_color_(stroke), stroke_width_(stroke_width) {}
    
    std::string to_canvas_js() const override {
        std::ostringstream js;
        js << "ctx.fillStyle = '" << fill_color_.to_css() << "';\n";
        js << "ctx.fillRect(" << x_ << ", " << y_ << ", " << width_ << ", " << height_ << ");\n";
        if (stroke_width_ > 0) {
            js << "ctx.strokeStyle = '" << stroke_color_.to_css() << "';\n";
            js << "ctx.lineWidth = " << stroke_width_ << ";\n";
            js << "ctx.strokeRect(" << x_ << ", " << y_ << ", " << width_ << ", " << height_ << ");\n";
        }
        return js.str();
    }
    
    // Move the rectangle to the right
    void to_right(double offset) override {
        x_ += offset;
    }
    
    // Move the rectangle down
    void to_bottom(double offset) override {
        y_ += offset;
    }

    Bounds bounds() const override {
        const double half_stroke = std::max(0.0, stroke_width_) / 2.0;
        Bounds b = Bounds::from_point(x_ - half_stroke, y_ - half_stroke);
        b.expand(x_ + width_ + half_stroke, y_ + height_ + half_stroke);
        return b;
    }

    void append_primitives(live::DisplayFrame& frame,
                           AffineTransform& transform) const override {
        const auto top_left = transform.apply(x_, y_);
        const auto bottom_right = transform.apply(x_ + width_, y_ + height_);
        live::Primitive primitive;
        primitive.kind = live::PrimitiveKind::Rectangle;
        primitive.x1 = std::min(top_left.first, bottom_right.first);
        primitive.y1 = std::min(top_left.second, bottom_right.second);
        primitive.width = std::abs(bottom_right.first - top_left.first);
        primitive.height = std::abs(bottom_right.second - top_left.second);
        primitive.stroke_width = stroke_width_;
        primitive.fill = {fill_color_.r, fill_color_.g, fill_color_.b, fill_color_.a};
        primitive.stroke = {stroke_color_.r, stroke_color_.g, stroke_color_.b, stroke_color_.a};
        frame.primitives.push_back(std::move(primitive));
    }
};

// Text element
class Text : public Element {
private:
    double x_, y_;
    std::string text_;
    TextStyle style_;
    Color color_ = Color(0, 0, 0);

    double top() const {
        const auto metrics = measure_text(text_, style_);
        switch (style_.vertical_align) {
            case VerticalAlign::Top:
                return y_;
            case VerticalAlign::Bottom:
                return y_ - metrics.height;
            case VerticalAlign::Baseline:
                return y_ - metrics.ascent;
            case VerticalAlign::Middle:
            default:
                return y_ - metrics.height / 2.0;
        }
    }

    double left() const {
        const double width = measure_text(text_, style_).width;
        switch (style_.horizontal_align) {
            case HorizontalAlign::Left:
                return x_;
            case HorizontalAlign::Right:
                return x_ - width;
            case HorizontalAlign::Center:
            default:
                return x_ - width / 2.0;
        }
    }
    
public:
    Text(double x, double y, const std::string& text, 
         const std::string& font = "14px Arial",
         Color color = Color(0, 0, 0),
         const std::string& align = "center")
        : x_(x), y_(y), text_(text), color_(color) {
        style_.font_size = std::strtod(font.c_str(), nullptr);
        if (style_.font_size <= 0.0) {
            style_.font_size = 14.0;
        }
        if (align == "left") {
            style_.horizontal_align = HorizontalAlign::Left;
        } else if (align == "right") {
            style_.horizontal_align = HorizontalAlign::Right;
        }
    }

    Text(double x, double y, std::string text, TextStyle style,
         Color color = Color(0, 0, 0))
        : x_(x), y_(y), text_(std::move(text)), style_(style), color_(color) {}
    
    std::string to_canvas_js() const override {
        std::ostringstream js;
        const char* align = style_.horizontal_align == HorizontalAlign::Left ? "left" :
            (style_.horizontal_align == HorizontalAlign::Right ? "right" : "center");
        js << "ctx.font = '" << style_.font_size << "px monospace';\n";
        js << "ctx.fillStyle = '" << color_.to_css() << "';\n";
        js << "ctx.textAlign = '" << align << "';\n";
        js << "ctx.textBaseline = 'top';\n";
        js << "ctx.fillText('" << text_ << "', " << x_ << ", " << top() << ");\n";
        return js.str();
    }
    
    // Move the text to the right
    void to_right(double offset) override {
        x_ += offset;
    }
    
    // Move the text down
    void to_bottom(double offset) override {
        y_ += offset;
    }

    Bounds bounds() const override {
        const auto metrics = measure_text(text_, style_);
        Bounds b = Bounds::from_point(left(), top());
        b.expand(left() + metrics.width, top() + metrics.height);
        return b;
    }

    void append_primitives(live::DisplayFrame& frame,
                           AffineTransform& transform) const override {
        const auto position = transform.apply(x_, top());
        live::Primitive primitive;
        primitive.kind = live::PrimitiveKind::Text;
        primitive.x1 = position.first;
        primitive.y1 = position.second;
        primitive.fill = {color_.r, color_.g, color_.b, color_.a};
        primitive.text = text_;
        primitive.font_size = style_.font_size;
        if (style_.horizontal_align == HorizontalAlign::Left) {
            primitive.text_align = live::TextAlign::Left;
        } else if (style_.horizontal_align == HorizontalAlign::Right) {
            primitive.text_align = live::TextAlign::Right;
        }
        frame.primitives.push_back(std::move(primitive));
    }
};

// Line element
class Line : public Element {
private:
    double x1_, y1_, x2_, y2_;
    Color color_;
    double width_ = 1.0;
    
public:
    Line(double x1, double y1, double x2, double y2,
         Color color = Color(0, 0, 0),
         double width = 1.0)
        : x1_(x1), y1_(y1), x2_(x2), y2_(y2), color_(color), width_(width) {}
    
    std::string to_canvas_js() const override {
        std::ostringstream js;
        js << "ctx.strokeStyle = '" << color_.to_css() << "';\n";
        js << "ctx.lineWidth = " << width_ << ";\n";
        js << "ctx.beginPath();\n";
        js << "ctx.moveTo(" << x1_ << ", " << y1_ << ");\n";
        js << "ctx.lineTo(" << x2_ << ", " << y2_ << ");\n";
        js << "ctx.stroke();\n";
        return js.str();
    }
    
    // Move the line to the right
    void to_right(double offset) override {
        x1_ += offset;
        x2_ += offset;
    }
    
    // Move the line down
    void to_bottom(double offset) override {
        y1_ += offset;
        y2_ += offset;
    }

    Bounds bounds() const override {
        const double half_stroke = std::max(0.0, width_) / 2.0;
        Bounds b = Bounds::from_point(
            std::min(x1_, x2_) - half_stroke,
            std::min(y1_, y2_) - half_stroke);
        b.expand(std::max(x1_, x2_) + half_stroke,
                 std::max(y1_, y2_) + half_stroke);
        return b;
    }

    void append_primitives(live::DisplayFrame& frame,
                           AffineTransform& transform) const override {
        const auto start = transform.apply(x1_, y1_);
        const auto end = transform.apply(x2_, y2_);
        live::Primitive primitive;
        primitive.kind = live::PrimitiveKind::Line;
        primitive.x1 = start.first;
        primitive.y1 = start.second;
        primitive.x2 = end.first;
        primitive.y2 = end.second;
        primitive.stroke_width = width_;
        primitive.stroke = {color_.r, color_.g, color_.b, color_.a};
        frame.primitives.push_back(std::move(primitive));
    }
};

// Circle element
class Circle : public Element {
private:
    double x_, y_, radius_;
    Color fill_color_;
    Color stroke_color_;
    double stroke_width_ = 1.0;
    
public:
    Circle(double x, double y, double radius,
           Color fill = Color(255, 255, 255),
           Color stroke = Color(0, 0, 0),
           double stroke_width = 1.0)
        : x_(x), y_(y), radius_(radius), 
          fill_color_(fill), stroke_color_(stroke), stroke_width_(stroke_width) {}
    
    std::string to_canvas_js() const override {
        std::ostringstream js;
        js << "ctx.beginPath();\n";
        js << "ctx.arc(" << x_ << ", " << y_ << ", " << radius_ << ", 0, 2 * Math.PI);\n";
        js << "ctx.fillStyle = '" << fill_color_.to_css() << "';\n";
        js << "ctx.fill();\n";
        if (stroke_width_ > 0) {
            js << "ctx.strokeStyle = '" << stroke_color_.to_css() << "';\n";
            js << "ctx.lineWidth = " << stroke_width_ << ";\n";
            js << "ctx.stroke();\n";
        }
        return js.str();
    }
    
    // Move the circle to the right
    void to_right(double offset) override {
        x_ += offset;
    }
    
    // Move the circle down
    void to_bottom(double offset) override {
        y_ += offset;
    }

    Bounds bounds() const override {
        const double half_stroke = std::max(0.0, stroke_width_) / 2.0;
        Bounds b = Bounds::from_point(x_ - radius_ - half_stroke,
                                      y_ - radius_ - half_stroke);
        b.expand(x_ + radius_ + half_stroke, y_ + radius_ + half_stroke);
        return b;
    }

    void append_primitives(live::DisplayFrame& frame,
                           AffineTransform& transform) const override {
        const auto center = transform.apply(x_, y_);
        const double radius_x = radius_ * std::hypot(transform.a, transform.b);
        const double radius_y = radius_ * std::hypot(transform.c, transform.d);
        live::Primitive primitive;
        primitive.kind = live::PrimitiveKind::Ellipse;
        primitive.x1 = center.first;
        primitive.y1 = center.second;
        primitive.width = radius_x;
        primitive.height = radius_y;
        primitive.stroke_width = stroke_width_;
        primitive.fill = {fill_color_.r, fill_color_.g, fill_color_.b, fill_color_.a};
        primitive.stroke = {stroke_color_.r, stroke_color_.g, stroke_color_.b, stroke_color_.a};
        frame.primitives.push_back(std::move(primitive));
    }
};

class Ellipse : public Element {
private:
    double x_, y_, radius_x_, radius_y_;
    Color fill_color_;
    Color stroke_color_;
    double stroke_width_ = 1.0;

public:
    Ellipse(double x, double y, double radius_x, double radius_y,
            Color fill = Color::White(), Color stroke = Color::Black(),
            double stroke_width = 1.0)
        : x_(x), y_(y), radius_x_(radius_x), radius_y_(radius_y),
          fill_color_(fill), stroke_color_(stroke), stroke_width_(stroke_width) {}

    std::string to_canvas_js() const override {
        std::ostringstream js;
        js << "ctx.beginPath();\n";
        js << "ctx.ellipse(" << x_ << ", " << y_ << ", " << radius_x_
           << ", " << radius_y_ << ", 0, 0, 2 * Math.PI);\n";
        js << "ctx.fillStyle = '" << fill_color_.to_css() << "';\n";
        js << "ctx.fill();\n";
        if (stroke_width_ > 0.0) {
            js << "ctx.strokeStyle = '" << stroke_color_.to_css() << "';\n";
            js << "ctx.lineWidth = " << stroke_width_ << ";\n";
            js << "ctx.stroke();\n";
        }
        return js.str();
    }

    void to_right(double offset) override { x_ += offset; }
    void to_bottom(double offset) override { y_ += offset; }

    Bounds bounds() const override {
        const double half_stroke = std::max(0.0, stroke_width_) / 2.0;
        Bounds bounds = Bounds::from_point(
            x_ - radius_x_ - half_stroke, y_ - radius_y_ - half_stroke);
        bounds.expand(x_ + radius_x_ + half_stroke,
                      y_ + radius_y_ + half_stroke);
        return bounds;
    }

    void append_primitives(live::DisplayFrame& frame,
                           AffineTransform& transform) const override {
        const auto center = transform.apply(x_, y_);
        live::Primitive primitive;
        primitive.kind = live::PrimitiveKind::Ellipse;
        primitive.x1 = center.first;
        primitive.y1 = center.second;
        primitive.width = radius_x_ * std::hypot(transform.a, transform.b);
        primitive.height = radius_y_ * std::hypot(transform.c, transform.d);
        primitive.stroke_width = stroke_width_;
        primitive.fill = {fill_color_.r, fill_color_.g, fill_color_.b, fill_color_.a};
        primitive.stroke = {stroke_color_.r, stroke_color_.g, stroke_color_.b, stroke_color_.a};
        frame.primitives.push_back(std::move(primitive));
    }
};

// Transform element for zoom-pan and other transformations
class Transform : public Element {
private:
    double a_, b_, c_, d_, e_, f_;
    
public:
    Transform(double a, double b, double c, double d, double e, double f)
        : a_(a), b_(b), c_(c), d_(d), e_(e), f_(f) {}
    
    std::string to_canvas_js() const override {
        std::ostringstream js;
        js << "ctx.save();\n";
        js << "ctx.transform(" << a_ << ", " << b_ << ", " << c_ << ", " 
           << d_ << ", " << e_ << ", " << f_ << ");\n";
        return js.str();
    }
    
    void to_right(double offset) override {
        e_ += offset;
    }
    
    void to_bottom(double offset) override {
        f_ += offset;
    }

    Bounds bounds() const override {
        return Bounds::empty();
    }

    void append_primitives(live::DisplayFrame&,
                           AffineTransform& transform) const override {
        transform.concatenate(a_, b_, c_, d_, e_, f_);
    }
};

} // namespace render
} // namespace edulcni 
