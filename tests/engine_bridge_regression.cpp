#include <cassert>

#include "engine_bridge.hpp"
#include "engine/frame.h"

int main() {
    edulcni::live::DisplayFrame source;
    source.min_x = 0.0;
    source.min_y = 0.0;
    source.max_x = 1000.0;
    source.max_y = 1000.0;

    edulcni::live::Primitive line;
    line.kind = edulcni::live::PrimitiveKind::Line;
    line.x2 = 1000.0;
    line.y2 = 1000.0;
    line.stroke_width = 2.0;
    source.primitives.push_back(line);

    edulcni::live::Primitive text;
    text.kind = edulcni::live::PrimitiveKind::Text;
    text.text = "scaled";
    text.font_size = 14.0;
    source.primitives.push_back(text);

    engine::Frame destination;
    edulcni::viewer::append_display_frame(source, 100.0f, 100.0f, destination);
    assert(destination.ui.commands.size() == 2);
    assert(destination.ui.commands[0].stroke_width < 1.0f);
    assert(destination.ui.commands[1].font_size < 8.0f);
}
