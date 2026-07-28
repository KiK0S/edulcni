#include <cassert>

#include "edulcni/live/protocol.hpp"
#include "engine_bridge.hpp"
#include "engine/app.h"
#include "engine/drivers.h"
#include "engine/frame.h"
#include "engine/renderer.h"

namespace {

class RecordingRenderer final : public engine::IRenderer {
public:
    void draw(const engine::Frame&) override {
        ++draw_count;
    }

    void set_view_size(int width, int height) override {
        view_width = width;
        view_height = height;
    }

    int view_width = 0;
    int view_height = 0;
    int draw_count = 0;
};

class RecordingApp final : public engine::IApp {
public:
    void update(const engine::AppContext& context,
                std::span<const engine::InputEvent>,
                engine::Frame&) override {
        last_context = context;
    }

    engine::AppContext last_context;
};

} // namespace

int main() {
    edulcni::live::DisplayFrame source;
    source.min_x = 0.0;
    source.min_y = 0.0;
    source.max_x = 1000.0;
    source.max_y = 1000.0;
    source.label = "regression";
    source.source = {"main.cpp", 42, "\"regression\""};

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
    source.widgets.push_back({
        "demo.values", "values", {"main.cpp", 40, "values"}, 0.0, 0.0, 1000.0, 1000.0});
    source.interaction_regions.push_back({
        "demo.values", 0.0, 0.0, 1000.0, 1000.0, "values"});
    source.interaction_regions.push_back({
        "demo.values", 400.0, 400.0, 600.0, 600.0, "focused value"});

    engine::Frame destination;
    const edulcni::viewer::DisplayViewport viewport{0.0f, 0.0f, 100.0f, 100.0f};
    const auto transform =
        edulcni::viewer::display_transform(source, viewport);
    edulcni::viewer::append_display_frame(
        source, viewport, transform, destination);
    assert(destination.ui.commands.size() == 2);
    assert(destination.ui.commands[0].stroke_width < 1.0f);
    assert(destination.ui.commands[1].font_size < 8.0f);
    assert(edulcni::viewer::contains(source.widgets.front(), transform, 50.0, 50.0));
    const auto* topmost_region = edulcni::viewer::interaction_region_at(
        source, viewport, transform, 50.0, 50.0);
    assert(topmost_region != nullptr);
    assert(topmost_region->tooltip == "focused value");
    assert(edulcni::viewer::interaction_region_at(
        source, viewport, transform, 10.0, 10.0)->tooltip == "values");
    assert(edulcni::viewer::interaction_region_at(
        source, viewport, transform, 101.0, 50.0) == nullptr);

    const auto standard_layout =
        edulcni::viewer::calculate_viewer_layout(1280.0f, 800.0f);
    assert(standard_layout.canvas.x == 24.0f);
    assert(standard_layout.canvas.width == 816.0f);
    assert(standard_layout.source_panel.x == 856.0f);
    assert(standard_layout.source_panel.width == 400.0f);
    const auto compact_layout =
        edulcni::viewer::calculate_viewer_layout(640.0f, 480.0f);
    assert(compact_layout.canvas.width > 0.0f);
    assert(compact_layout.source_panel.x >
           compact_layout.canvas.x + compact_layout.canvas.width);
    assert(compact_layout.footer_line_y < compact_layout.height);

    const auto zoomed =
        edulcni::viewer::display_transform(source, viewport, 2.0, 5.0, -3.0);
    assert(zoomed.scale == transform.scale * 2.0);
    assert(zoomed.offset_x != transform.offset_x);

    edulcni::live::Packet packet;
    std::string error;
    assert(edulcni::live::decode_packet(
        edulcni::live::encode_frame(source), packet, error));
    assert(packet.frame.source.file == "main.cpp");
    assert(packet.frame.source.line == 42);
    assert(packet.frame.widgets.size() == 1);
    assert(packet.frame.widgets.front().title == "values");
    assert(packet.frame.interaction_regions.size() == 2);
    assert(packet.frame.interaction_regions.back().tooltip == "focused value");

    const edulcni::live::SourceDocument document{
        "main.cpp", "int main() { return 0; }\n"};
    assert(edulcni::live::decode_packet(
        edulcni::live::encode_source(document), packet, error));
    assert(packet.source.file == document.file);
    assert(packet.source.contents == document.contents);

    RecordingApp app;
    RecordingRenderer renderer;
    engine::RealtimeDriver driver(app, renderer);
    engine::InputQueue input;
    engine::AppContext wall_context;
    wall_context.delta_seconds = 1.0 / 60.0;
    wall_context.viewport_width = 1440;
    wall_context.viewport_height = 900;
    assert(driver.tick_if_due(wall_context, input));
    assert(app.last_context.viewport_width == 1440);
    assert(app.last_context.viewport_height == 900);
    assert(renderer.view_width == 1440);
    assert(renderer.view_height == 900);
    assert(renderer.draw_count == 1);
}
