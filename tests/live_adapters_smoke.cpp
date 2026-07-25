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
    edulcni::live::array_highlight("array", 0);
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
}
