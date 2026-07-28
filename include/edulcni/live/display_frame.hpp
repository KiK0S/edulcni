#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "edulcni/live/source.hpp"

namespace edulcni {
namespace live {

enum class PrimitiveKind : std::uint8_t {
    Rectangle = 1,
    Line = 2,
    Text = 3,
    Ellipse = 4,
};

enum class TextAlign : std::uint8_t {
    Left = 0,
    Center = 1,
    Right = 2,
};

struct Primitive {
    PrimitiveKind kind = PrimitiveKind::Rectangle;
    double x1 = 0.0;
    double y1 = 0.0;
    double x2 = 0.0;
    double y2 = 0.0;
    double width = 0.0;
    double height = 0.0;
    double stroke_width = 1.0;
    double font_size = 14.0;
    struct Color {
        std::uint8_t r = 0;
        std::uint8_t g = 0;
        std::uint8_t b = 0;
        std::uint8_t a = 255;
    };

    Color fill{0, 0, 0, 0};
    Color stroke{0, 0, 0, 255};
    TextAlign text_align = TextAlign::Center;
    std::string text;
};

} // namespace live
} // namespace edulcni

// Xeppelin links the regular Edulcni archive into ASan-enabled solutions.
// Disable libc++'s optional size/capacity poisoning for this cross-boundary
// transport vector so inline vector operations agree in every translation unit.
#if defined(_LIBCPP_VERSION) && defined(__clang__)
#if __has_feature(address_sanitizer)
namespace std {
template <>
struct __asan_annotate_container_with_allocator<
    allocator<edulcni::live::Primitive>> : false_type {};
} // namespace std
#endif
#endif

namespace edulcni {
namespace live {

struct DisplayFrame {
    std::string label;
    SourceLocation source;
    double min_x = 0.0;
    double min_y = 0.0;
    double max_x = 0.0;
    double max_y = 0.0;
    std::vector<Primitive> primitives;
    struct Widget {
        std::string id;
        std::string title;
        SourceLocation source;
        double min_x = 0.0;
        double min_y = 0.0;
        double max_x = 0.0;
        double max_y = 0.0;
    };
    std::vector<Widget> widgets;

    struct InteractionRegion {
        std::string widget_id;
        double min_x = 0.0;
        double min_y = 0.0;
        double max_x = 0.0;
        double max_y = 0.0;
        std::string tooltip;
    };
    std::vector<InteractionRegion> interaction_regions;
};

struct SourceDocument {
    std::string file;
    std::string contents;
};

} // namespace live
} // namespace edulcni
