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

#include "edulcni/live/display_frame.hpp"

namespace edulcni {
namespace render {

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
        Bounds b = Bounds::from_point(x_, y_);
        b.expand(x_ + width_, y_ + height_);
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
    std::string font_ = "14px Arial";
    Color color_ = Color(0, 0, 0);
    std::string align_ = "center";
    
public:
    Text(double x, double y, const std::string& text, 
         const std::string& font = "14px Arial",
         Color color = Color(0, 0, 0),
         const std::string& align = "center")
        : x_(x), y_(y), text_(text), font_(font), color_(color), align_(align) {}
    
    std::string to_canvas_js() const override {
        std::ostringstream js;
        js << "ctx.font = '" << font_ << "';\n";
        js << "ctx.fillStyle = '" << color_.to_css() << "';\n";
        js << "ctx.textAlign = '" << align_ << "';\n";
        js << "ctx.fillText('" << text_ << "', " << x_ << ", " << y_ << ");\n";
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
        double approx_width = std::max(10.0, static_cast<double>(text_.size()) * 8.0);
        double approx_height = 18.0;
        double left = x_;

        if (align_ == "center") {
            left -= approx_width / 2.0;
        } else if (align_ == "right") {
            left -= approx_width;
        }

        Bounds b = Bounds::from_point(left, y_ - approx_height / 2.0);
        b.expand(left + approx_width, y_ + approx_height / 2.0);
        return b;
    }

    void append_primitives(live::DisplayFrame& frame,
                           AffineTransform& transform) const override {
        const auto position = transform.apply(x_, y_);
        live::Primitive primitive;
        primitive.kind = live::PrimitiveKind::Text;
        primitive.x1 = position.first;
        primitive.y1 = position.second;
        primitive.fill = {color_.r, color_.g, color_.b, color_.a};
        primitive.text = text_;
        primitive.font_size = std::strtod(font_.c_str(), nullptr);
        if (primitive.font_size <= 0.0) {
            primitive.font_size = 14.0;
        }
        if (align_ == "left") {
            primitive.text_align = live::TextAlign::Left;
        } else if (align_ == "right") {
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
        Bounds b = Bounds::from_point(x1_, y1_);
        b.expand(x2_, y2_);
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
        Bounds b = Bounds::from_point(x_ - radius_, y_ - radius_);
        b.expand(x_ + radius_, y_ + radius_);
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
