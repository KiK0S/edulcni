#include <cassert>
#include <cmath>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "edulcni.hpp"
#include "edulcni/core/measurement.hpp"

namespace {

constexpr double kEpsilon = 1e-6;

bool contains(const edulcni::render::Bounds& outer,
              const edulcni::render::Bounds& inner) {
    return inner.min_x + kEpsilon >= outer.min_x &&
           inner.min_y + kEpsilon >= outer.min_y &&
           inner.max_x <= outer.max_x + kEpsilon &&
           inner.max_y <= outer.max_y + kEpsilon;
}

bool overlaps(const edulcni::render::Bounds& first,
              const edulcni::render::Bounds& second) {
    return first.min_x < second.max_x - kEpsilon &&
           second.min_x < first.max_x - kEpsilon &&
           first.min_y < second.max_y - kEpsilon &&
           second.min_y < first.max_y - kEpsilon;
}

void assert_nodes_do_not_overlap(const edulcni::internal::MeasuredElement& measured) {
    edulcni::live::DisplayFrame frame;
    edulcni::render::AffineTransform transform;
    measured.element->append_primitives(frame, transform);
    std::vector<edulcni::render::Bounds> nodes;
    for (const auto& primitive : frame.primitives) {
        if (primitive.kind == edulcni::live::PrimitiveKind::Ellipse) {
            nodes.push_back(edulcni::render::primitive_bounds(primitive));
        }
    }
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        for (std::size_t j = i + 1; j < nodes.size(); ++j) {
            assert(!overlaps(nodes[i], nodes[j]));
        }
    }
}

void assert_frame_contains_primitives(const edulcni::live::DisplayFrame& frame) {
    const edulcni::render::Bounds frame_bounds{
        frame.min_x, frame.min_y, frame.max_x, frame.max_y};
    for (const auto& primitive : frame.primitives) {
        assert(contains(frame_bounds, edulcni::render::primitive_bounds(primitive)));
    }
}

void test_primitive_measurement() {
    edulcni::render::TextStyle style;
    style.font_size = 20.0;
    const auto metrics = edulcni::render::measure_text("abcd", style);
    assert(std::abs(metrics.width - 48.0) < kEpsilon);
    assert(std::abs(metrics.height - 20.0) < kEpsilon);

    edulcni::render::Rectangle rectangle(10, 20, 30, 40,
                                         edulcni::render::Color::White(),
                                         edulcni::render::Color::Black(), 4.0);
    const auto bounds = rectangle.bounds();
    assert(std::abs(bounds.min_x - 8.0) < kEpsilon);
    assert(std::abs(bounds.max_y - 62.0) < kEpsilon);
}

void test_adaptive_collections() {
    auto& state = edulcni::internal::State::instance();

    const std::vector<std::string> values{"1", "123456789012345"};
    edulcni::vector_widget("array", values);
    const auto array_size = edulcni::array_dimensions("array");
    assert(array_size.first > 190.0);

    edulcni::matrix_widget(
        "matrix", std::vector<std::vector<std::string>>{
            {"1", "123456789012345"}, {"2222222222"}});
    const auto matrix_size = edulcni::matrix_dimensions("matrix");
    assert(matrix_size.first > 210.0);
    assert(matrix_size.second == 106.0);

    edulcni::label_widget("long-label", std::string(40, 'x'));
    auto* label = state.get_widget("long-label");
    assert(label && label->width() > 300.0);

    state.step("adaptive collections");
    assert_frame_contains_primitives(state.frames().back().to_display_frame());
    state.delete_widget("array");
    state.delete_widget("matrix");
    state.delete_widget("long-label");
}

void test_nested_composition() {
    auto& state = edulcni::internal::State::instance();
    edulcni::label_widget("left", std::string(30, 'L'));
    edulcni::label_widget("right", std::string(35, 'R'));
    edulcni::compare_h_widget("comparison", "left", "right");
    state.step("comparison");

    const auto frame = state.frames().back().to_display_frame();
    std::vector<edulcni::render::Bounds> rectangles;
    for (const auto& primitive : frame.primitives) {
        if (primitive.kind == edulcni::live::PrimitiveKind::Rectangle) {
            rectangles.push_back(edulcni::render::primitive_bounds(primitive));
        }
    }
    assert(rectangles.size() == 2);
    assert(!overlaps(rectangles[0], rectangles[1]));
    assert_frame_contains_primitives(frame);
    state.delete_widget("comparison");
    state.delete_widget("left");
    state.delete_widget("right");
}

void test_root_layout_strategies() {
    const auto make_measured = [](double width, double height) {
        edulcni::internal::MeasuredElement measured;
        measured.element = std::make_unique<edulcni::render::Rectangle>(
            0.0, 0.0, width, height);
        measured.ink_bounds = edulcni::render::paint_bounds(*measured.element);
        measured.layout_size = {measured.ink_bounds.width(),
                                measured.ink_bounds.height()};
        return measured;
    };

    for (auto strategy : {edulcni::internal::LayoutStrategy::Flow,
                          edulcni::internal::LayoutStrategy::VerticalStack,
                          edulcni::internal::LayoutStrategy::HorizontalStack,
                          edulcni::internal::LayoutStrategy::Grid}) {
        std::map<std::string, edulcni::internal::MeasuredElement> measured;
        measured.emplace("a", make_measured(900.0, 40.0));
        measured.emplace("b", make_measured(100.0, 80.0));
        measured.emplace("c", make_measured(200.0, 60.0));
        edulcni::internal::LayoutConfig config;
        config.strategy = strategy;
        config.center_vertically = true;
        config.grid_columns = 2;
        edulcni::internal::LayoutManager manager(config);
        const auto layout = manager.calculate_layout(measured);
        assert(layout.size() == measured.size());
        for (const auto& [id, slot] : layout) {
            (void)id;
            assert(slot.x >= config.margin - kEpsilon);
            assert(slot.y >= config.margin - kEpsilon);
        }
    }

    std::map<std::string, edulcni::internal::MeasuredElement> measured;
    measured.emplace("a", make_measured(200.0, 40.0));
    measured.emplace("b", make_measured(200.0, 80.0));
    measured.emplace("c", make_measured(400.0, 60.0));
    measured.emplace("d", make_measured(900.0, 30.0));
    edulcni::internal::LayoutConfig config;
    config.strategy = edulcni::internal::LayoutStrategy::Flow;
    edulcni::internal::LayoutManager manager(config);
    const auto layout = manager.calculate_layout(measured);
    assert(std::abs(layout.at("a").y - 40.0) < kEpsilon);
    assert(std::abs(layout.at("b").y - 20.0) < kEpsilon);
    const double first_row_width =
        layout.at("a").width + config.padding + layout.at("b").width;
    assert(std::abs(
        layout.at("a").x -
        (config.canvas_width - first_row_width) / 2.0) < kEpsilon);
    assert(std::abs(
        layout.at("b").x -
        (layout.at("a").x + layout.at("a").width + config.padding)) <
        kEpsilon);
    assert(layout.at("c").y > layout.at("b").y + layout.at("b").height);
    assert(layout.at("d").x == config.margin);
    assert(layout.at("d").y > layout.at("c").y + layout.at("c").height);
}

void test_graph_strategies() {
    const std::vector<std::vector<int>> adjacency{
        {1, 2}, {0, 3}, {0, 4}, {1}, {2}};
    const std::vector<std::string> labels{
        "root with a long label", "left child", "right child is wider",
        "leaf one", "leaf two"};

    const auto verify = [&](auto configure) {
        edulcni::internal::GraphWidget graph("graph-regression");
        configure(graph, adjacency);
        graph.set_vertex_labels(labels);
        auto measured = graph.build();
        assert_nodes_do_not_overlap(measured);
    };
    verify([](auto& graph, const auto& value) { graph.set_tree(value, 0); });
    verify([](auto& graph, const auto& value) { graph.set_bfs_layered(value, 0); });
    verify([](auto& graph, const auto& value) { graph.set_bipartite(value); });
    verify([](auto& graph, const auto& value) { graph.set_graph(value); });
}

void test_segment_tree_layout() {
    auto& state = edulcni::internal::State::instance();
    edulcni::SegmentTreeView tree("segment", 8);
    for (std::size_t index = 0; index < tree.node_count(); ++index) {
        tree.set_value(index, index % 2 == 0
            ? std::string("-123456") : std::to_string(index * 111));
    }
    state.step("segment tree");

    const auto frame = state.frames().back().to_display_frame();
    std::vector<edulcni::render::Bounds> nodes;
    std::vector<edulcni::render::Bounds> labels;
    for (const auto& primitive : frame.primitives) {
        if (primitive.kind == edulcni::live::PrimitiveKind::Ellipse) {
            nodes.push_back(edulcni::render::primitive_bounds(primitive));
        } else if (primitive.kind == edulcni::live::PrimitiveKind::Text &&
                   primitive.text != "segment") {
            labels.push_back(edulcni::render::primitive_bounds(primitive));
        }
    }
    assert(nodes.size() == tree.node_count());
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        for (std::size_t j = i + 1; j < nodes.size(); ++j) {
            assert(!overlaps(nodes[i], nodes[j]));
        }
    }
    for (const auto& label : labels) {
        bool contained = false;
        for (const auto& node : nodes) contained = contained || contains(node, label);
        assert(contained);
    }
    assert_frame_contains_primitives(frame);
    state.delete_widget("segment");
}

}  // namespace

int main() {
    edulcni::internal::State::instance().initialize_live();
    test_primitive_measurement();
    test_adaptive_collections();
    test_nested_composition();
    test_root_layout_strategies();
    test_graph_strategies();
    test_segment_tree_layout();
}
