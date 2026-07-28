#include <algorithm>
#include <cassert>
#include <deque>
#include <queue>
#include <stack>
#include <string>
#include <utility>
#include <vector>

#include "edulcni.hpp"

namespace {

struct Opaque {};

struct Point {
    double x;
    double y;
};

struct WeightedEdge {
    int to;
    long long weight;
};

struct FlowEdge {
    int to;
    long long cap;
};

struct Line {
    long long slope;
    long long intercept;
};

struct CustomSequence {
    std::vector<int> values;

    const std::vector<int>& edulcni_view() const {
        return values;
    }
};

bool has_widget(const edulcni::live::DisplayFrame& frame,
                const std::string& id) {
    return std::any_of(
        frame.widgets.begin(), frame.widgets.end(),
        [&](const auto& widget) { return widget.id == id; });
}

} // namespace

int main() {
    edulcni::internal::State::instance().initialize_live();

    edulcni::live::value("value", Opaque{});
    edulcni::live::scalar("scalar", 7);
    edulcni::live::annotation("annotation", std::string("ready"));
    edulcni::live::text("text", "hello");
    edulcni::live::string("string", "abc");

    std::vector<Opaque> opaque(2);
    std::vector<int> numbers{1, 2, 3};
    edulcni::live::array("array", opaque);
    edulcni::live::array_focus(
        "array", 0, edulcni::live::FocusRole::candidate, "inspect");
    {
        edulcni::live::SourceScope source(
            "adapter_fixture.cpp", 37, "numbers");
        edulcni::live::array("smoke.some_values", numbers);
    }
    edulcni::live::array("range", numbers);
    edulcni::live::array_highlight("range", 0, 1);
    edulcni::live::matrix("matrix", std::vector<std::vector<int>>{{1, 2}, {3}});
    edulcni::live::table("table", std::vector<std::vector<int>>{{1, 2}});
    edulcni::live::matrix_highlight_cell("matrix", 1, 0);

    std::vector<std::vector<int>> adjacency{{1}, {0, 2}, {1}};
    edulcni::live::graph("graph", adjacency);
    edulcni::live::edges("edge-list", 3,
                         std::vector<std::pair<int, int>>{{0, 1}, {1, 2}});
    edulcni::live::tree("tree", adjacency, 0);
    edulcni::live::tree_edges("tree-edges", 3,
                              std::vector<std::pair<int, int>>{{0, 1}, {1, 2}});
    edulcni::live::forest("forest", std::vector<int>{0, 0, 1});
    edulcni::live::graph_highlight(
        "graph", std::vector<int>{1},
        std::vector<std::pair<int, int>>{{0, 1}});

    std::vector<std::vector<WeightedEdge>> weighted{{{1, 5}}, {{0, 5}}};
    edulcni::live::weighted_graph("weighted", weighted);
    std::vector<std::vector<FlowEdge>> flow{{{1, 8}}, {{0, 0}}};
    edulcni::live::weighted_graph("flow", flow);
    edulcni::live::bipartite_graph(
        "bipartite", std::vector<std::vector<int>>{{0, 1}, {1}}, 2);
    edulcni::live::trie("trie", std::vector<std::string>{"ab", "ac"});

    std::vector<int> segment_storage{0, 6, 3, 3, 1, 2, 3, 0};
    edulcni::live::segment_tree("segment", 3, segment_storage);
    edulcni::live::interval_tree("interval", 3, segment_storage);

    edulcni::live::points("points", std::vector<Point>{{0, 0}, {1, 1}});
    edulcni::live::points(
        "pair-points", std::vector<std::pair<double, double>>{{0, 0}, {1, 1}});
    edulcni::live::segments(
        "segments",
        std::vector<std::pair<Point, Point>>{{{0, 0}, {1, 1}}});
    edulcni::live::polygon("polygon",
                           std::vector<Point>{{0, 0}, {1, 0}, {0, 1}});
    edulcni::live::lines("lines", std::vector<Line>{{1, 0}, {-1, 2}});

    edulcni::live::bits("bits", 5, 4);
    std::queue<int> queue;
    queue.push(1);
    queue.push(2);
    edulcni::live::queue("queue", queue);
    std::stack<int> stack;
    stack.push(1);
    stack.push(2);
    edulcni::live::stack("stack", stack);
    std::priority_queue<int> priority_queue;
    priority_queue.push(1);
    priority_queue.push(3);
    edulcni::live::priority_queue("priority-queue", priority_queue);
    edulcni::live::heap("heap", priority_queue);
    edulcni::live::deque("deque", std::deque<int>{1, 2});
    edulcni::live::histogram("histogram", numbers);
    edulcni::live::transcript("transcript",
                              std::vector<std::string>{"? 1", "! 2"});
    edulcni::live::gauge("gauge", 3, 10);
    edulcni::live::recursion_stack(
        "recursion", std::vector<std::string>{"solve(3)", "solve(2)"});
    edulcni::live::visualize(
        "custom", CustomSequence{{8, 13, 21}});

    edulcni::live::step("adapter smoke");
    assert(!edulcni::internal::State::instance().frames().empty());
    const auto frame =
        edulcni::internal::State::instance().frames().back().to_display_frame();
    const auto widget = std::find_if(
        frame.widgets.begin(), frame.widgets.end(), [](const auto& value) {
            return value.id == "smoke.some_values";
        });
    assert(widget != frame.widgets.end());
    assert(widget->title == "some values");
    assert(widget->source.file == "adapter_fixture.cpp");
    assert(widget->source.line == 37);
    assert(has_widget(frame, "custom"));
    assert(!has_widget(frame, "array.focus"));
    assert(std::any_of(
        frame.interaction_regions.begin(), frame.interaction_regions.end(),
        [](const auto& region) {
            return region.widget_id == "array" &&
                   region.tooltip == "candidate: inspect";
        }));
    assert(std::any_of(
        frame.primitives.begin(), frame.primitives.end(),
        [](const auto& primitive) {
            return primitive.kind == edulcni::live::PrimitiveKind::Text &&
                   primitive.text == "0" && primitive.font_size == 10.0;
        }));

    {
        edulcni::live::SourceScope source(
            "retention_fixture.cpp", 10, "retained");
        edulcni::live::array("retained", numbers);
        edulcni::live::step("retained");
    }
    const auto after_focus = edulcni::internal::State::instance()
        .frames().back().to_display_frame();
    assert(std::none_of(
        after_focus.interaction_regions.begin(),
        after_focus.interaction_regions.end(),
        [](const auto& region) { return region.widget_id == "array"; }));
    {
        edulcni::live::SourceScope source(
            "retention_fixture.cpp", 20, "first");
        edulcni::live::value("current", 1);
        edulcni::live::step("first");
    }
    assert(has_widget(
        edulcni::internal::State::instance().frames().back().to_display_frame(),
        "retained"));
    {
        edulcni::live::SourceScope source(
            "retention_fixture.cpp", 20, "repeat");
        edulcni::live::value("current", 2);
        edulcni::live::step("repeat");
    }
    assert(has_widget(
        edulcni::internal::State::instance().frames().back().to_display_frame(),
        "retained"));
    {
        edulcni::live::SourceScope source(
            "retention_fixture.cpp", 30, "second");
        edulcni::live::value("current", 3);
        edulcni::live::step("second");
    }
    {
        edulcni::live::SourceScope source(
            "retention_fixture.cpp", 40, "third");
        edulcni::live::value("current", 4);
        edulcni::live::step("third");
    }
    assert(!has_widget(
        edulcni::internal::State::instance().frames().back().to_display_frame(),
        "retained"));

    edulcni::live::array("pinned", numbers);
    edulcni::live::pin("pinned");
    for (int line : {50, 60, 70}) {
        edulcni::live::SourceScope source(
            "retention_fixture.cpp", static_cast<std::uint32_t>(line), "pin");
        edulcni::live::value("current", line);
        edulcni::live::step("pin");
    }
    assert(has_widget(
        edulcni::internal::State::instance().frames().back().to_display_frame(),
        "pinned"));
    edulcni::live::remove("pinned");
    edulcni::live::step("removed");
    assert(!has_widget(
        edulcni::internal::State::instance().frames().back().to_display_frame(),
        "pinned"));

    std::vector<int> tracked_values{3, 1, 4};
    {
        const auto frame_count =
            edulcni::internal::State::instance().frames().size();
        auto cursor = edulcni::live::make_tracked_position(
            "cursor", "tracked_values", tracked_values, 0,
            "tracked_fixture.cpp", 90);
        assert(edulcni::internal::State::instance().frames().size() ==
               frame_count + 1);
        ++cursor;
        assert(edulcni::internal::State::instance().frames().size() ==
               frame_count + 2);
        const auto tracked_frame = edulcni::internal::State::instance()
            .frames().back().to_display_frame();
        assert(std::any_of(
            tracked_frame.primitives.begin(), tracked_frame.primitives.end(),
            [](const auto& primitive) {
                return primitive.kind == edulcni::live::PrimitiveKind::Text &&
                       primitive.text == "cursor";
            }));
        cursor = -1;
        cursor = static_cast<int>(tracked_values.size());
    }

    std::vector<std::vector<int>> tracked_matrix{{1, 2}, {3, 4}};
    {
        auto cell = edulcni::live::make_tracked_position(
            "cell", "tracked_matrix", tracked_matrix,
            std::pair<int, int>{0, 1}, "tracked_fixture.cpp", 100);
        cell = {1, 0};
        const auto matrix_frame = edulcni::internal::State::instance()
            .frames().back().to_display_frame();
        assert(std::any_of(
            matrix_frame.primitives.begin(), matrix_frame.primitives.end(),
            [](const auto& primitive) {
                return primitive.kind == edulcni::live::PrimitiveKind::Text &&
                       primitive.text == "cell";
            }));
    }

    edulcni::live::graph("tracked_graph", adjacency);
    edulcni::live::set_marker("tracked_graph", "vertex", 1);
    edulcni::live::step("graph marker");
    const auto graph_marker_frame = edulcni::internal::State::instance()
        .frames().back().to_display_frame();
    assert(std::any_of(
        graph_marker_frame.primitives.begin(),
        graph_marker_frame.primitives.end(),
        [](const auto& primitive) {
            return primitive.kind == edulcni::live::PrimitiveKind::Text &&
                   primitive.text == "vertex";
        }));
}
