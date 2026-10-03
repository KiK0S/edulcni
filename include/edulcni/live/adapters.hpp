#pragma once

#include <algorithm>
#include <cstdint>
#include <deque>
#include <iterator>
#include <queue>
#include <sstream>
#include <stack>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "edulcni/core/state.hpp"
#include "edulcni/widgets/array.hpp"
#include "edulcni/widgets/histogram.hpp"
#include "edulcni/widgets/binary_mask.hpp"
#include "edulcni/widgets/data_structures.hpp"
#include "edulcni/widgets/geometry.hpp"
#include "edulcni/widgets/graph.hpp"
#include "edulcni/widgets/label.hpp"
#include "edulcni/widgets/matrix.hpp"

namespace edulcni {
namespace live {
namespace detail {

template <typename T, typename = void>
struct is_streamable : std::false_type {};

template <typename T>
struct is_streamable<T, std::void_t<decltype(
    std::declval<std::ostringstream&>() << std::declval<const T&>())>>
    : std::true_type {};

template <typename T, typename = void>
struct is_tuple_like : std::false_type {};

template <typename T>
struct is_tuple_like<T, std::void_t<decltype(std::tuple_size<T>::value)>>
    : std::true_type {};

template <typename T>
std::string display_value(const T& value);

template <typename Tuple, std::size_t... Indices>
std::string display_tuple(const Tuple& value,
                          std::index_sequence<Indices...>) {
    std::ostringstream output;
    output << '(';
    std::size_t index = 0;
    ((output << (index++ == 0 ? "" : ", ")
             << display_value(std::get<Indices>(value))), ...);
    output << ')';
    return output.str();
}

template <typename T>
std::string display_value(const T& value) {
    if constexpr (is_streamable<T>::value) {
        std::ostringstream output;
        output << value;
        return output.str();
    } else if constexpr (is_tuple_like<T>::value) {
        return display_tuple(value,
                             std::make_index_sequence<std::tuple_size<T>::value>{});
    } else {
        (void)value;
        return "<value>";
    }
}

template <typename T, typename = void>
struct has_member_first : std::false_type {};

template <typename T>
struct has_member_first<T, std::void_t<decltype(std::declval<const T&>().first)>>
    : std::true_type {};

template <typename T, typename = void>
struct has_member_second : std::false_type {};

template <typename T>
struct has_member_second<T, std::void_t<decltype(std::declval<const T&>().second)>>
    : std::true_type {};

template <typename T, typename = void>
struct has_member_to : std::false_type {};

template <typename T>
struct has_member_to<T, std::void_t<decltype(std::declval<const T&>().to)>>
    : std::true_type {};

template <typename T, typename = void>
struct has_member_weight : std::false_type {};

template <typename T>
struct has_member_weight<T, std::void_t<decltype(std::declval<const T&>().weight)>>
    : std::true_type {};

template <typename T, typename = void>
struct has_member_cost : std::false_type {};

template <typename T>
struct has_member_cost<T, std::void_t<decltype(std::declval<const T&>().cost)>>
    : std::true_type {};

template <typename T, typename = void>
struct has_member_cap : std::false_type {};

template <typename T>
struct has_member_cap<T, std::void_t<decltype(std::declval<const T&>().cap)>>
    : std::true_type {};

template <typename T, typename = void>
struct has_member_slope : std::false_type {};

template <typename T>
struct has_member_slope<T, std::void_t<decltype(std::declval<const T&>().slope)>>
    : std::true_type {};

template <typename T, typename = void>
struct has_member_intercept : std::false_type {};

template <typename T>
struct has_member_intercept<T,
                            std::void_t<decltype(std::declval<const T&>().intercept)>>
    : std::true_type {};

template <typename T, typename = void>
struct has_member_point : std::false_type {};

template <typename T>
struct has_member_point<T,
                        std::void_t<decltype(std::declval<const T&>().point)>>
    : std::true_type {};

template <typename T, typename = void>
struct has_member_direction : std::false_type {};

template <typename T>
struct has_member_direction<
    T, std::void_t<decltype(std::declval<const T&>().direction)>>
    : std::true_type {};

template <typename T, typename = void>
struct has_member_x : std::false_type {};

template <typename T>
struct has_member_x<T, std::void_t<decltype(std::declval<const T&>().x)>>
    : std::true_type {};

template <typename T>
decltype(auto) first(const T& value) {
    if constexpr (has_member_first<T>::value) {
        return (value.first);
    } else {
        return (std::get<0>(value));
    }
}

template <typename T>
decltype(auto) second(const T& value) {
    if constexpr (has_member_second<T>::value) {
        return (value.second);
    } else {
        return (std::get<1>(value));
    }
}

template <typename T>
int edge_target(const T& edge) {
    if constexpr (std::is_integral_v<std::decay_t<T>>) {
        return static_cast<int>(edge);
    } else if constexpr (has_member_to<T>::value) {
        return static_cast<int>(edge.to);
    } else {
        return static_cast<int>(first(edge));
    }
}

template <typename T>
std::string edge_weight(const T& edge) {
    if constexpr (has_member_weight<T>::value) {
        return display_value(edge.weight);
    } else if constexpr (has_member_cost<T>::value) {
        return display_value(edge.cost);
    } else if constexpr (has_member_cap<T>::value) {
        return display_value(edge.cap);
    } else if constexpr (has_member_second<T>::value) {
        return display_value(edge.second);
    } else {
        return display_value(edge);
    }
}

template <typename T>
double point_x(const T& point) {
    if constexpr (has_member_x<T>::value) {
        return static_cast<double>(point.x);
    } else {
        return static_cast<double>(first(point));
    }
}

template <typename T>
double point_y(const T& point) {
    if constexpr (has_member_x<T>::value) {
        return static_cast<double>(point.y);
    } else {
        return static_cast<double>(second(point));
    }
}

struct DisplayPoint {
    double x;
    double y;
};

template <typename T, typename = void>
struct is_range : std::false_type {};

template <typename T>
struct is_range<T, std::void_t<
    decltype(std::begin(std::declval<const T&>())),
    decltype(std::end(std::declval<const T&>()))>> : std::true_type {};

template <typename T, typename = void>
struct has_edulcni_view : std::false_type {};

template <typename T>
struct has_edulcni_view<T, std::void_t<
    decltype(std::declval<const T&>().edulcni_view())>> : std::true_type {};

template <typename T>
using range_element_t = std::decay_t<
    decltype(*std::begin(std::declval<const T&>()))>;

} // namespace detail

inline void ensure_initialized() {
    auto& state = internal::State::instance();
    if (!state.initialized()) {
        state.initialize_live();
    }
}

inline void step(const std::string& label = {}) {
    ensure_initialized();
    internal::State::instance().step(label, current_source_location());
}

inline void remove(const std::string& id) {
    ensure_initialized();
    internal::State::instance().delete_widget(id);
}

inline void pin(const std::string& id) {
    ensure_initialized();
    internal::State::instance().pin_widget(id);
}

inline void unpin(const std::string& id) {
    ensure_initialized();
    internal::State::instance().pin_widget(id, false);
}

inline void set_marker(const std::string& id,
                       const std::string& name,
                       int index) {
    ensure_initialized();
    auto& state = internal::State::instance();
    state.touch_widget(id);
    if (auto* widget = state.get_widget(id)) {
        widget->set_marker(name, internal::ElementAddress::index(index));
    }
}

inline void set_marker(const std::string& id,
                       const std::string& name,
                       const std::pair<int, int>& cell) {
    ensure_initialized();
    auto& state = internal::State::instance();
    state.touch_widget(id);
    if (auto* widget = state.get_widget(id)) {
        widget->set_marker(
            name, internal::ElementAddress::cell(cell.first, cell.second));
    }
}

inline void remove_marker(const std::string& id,
                          const std::string& name) {
    if (!internal::State::instance().initialized()) {
        return;
    }
    if (auto* widget = internal::State::instance().get_widget(id)) {
        widget->remove_marker(name);
    }
}

template <typename T>
void value(const std::string& id, const T& current) {
    ensure_initialized();
    label_widget(id, detail::display_value(current));
}

template <typename T>
void scalar(const std::string& id, const T& current) {
    value(id, current);
}

template <typename T>
void annotation(const std::string& id, const T& current) {
    value(id, current);
}

enum class FocusRole {
    active,
    candidate,
    changed,
    accepted,
    result,
    rejected
};

inline const char* focus_role_name(FocusRole role) {
    switch (role) {
        case FocusRole::active: return "active";
        case FocusRole::candidate: return "candidate";
        case FocusRole::changed: return "changed";
        case FocusRole::accepted: return "accepted";
        case FocusRole::result: return "result";
        case FocusRole::rejected: return "rejected";
    }
    return "active";
}

inline std::string focus_text(FocusRole role,
                              const std::string& label = {}) {
    std::string text = focus_role_name(role);
    if (!label.empty()) {
        text += ": " + label;
    }
    return text;
}

inline void text(const std::string& id, const std::string& current) {
    value(id, current);
}

inline void string(const std::string& id, const std::string& current) {
    ensure_initialized();
    string_widget(id, current);
}

template <typename Range>
void array(const std::string& id, const Range& values) {
    ensure_initialized();
    std::vector<std::string> display;
    using std::begin;
    using std::end;
    for (auto iterator = begin(values); iterator != end(values); ++iterator) {
        display.push_back(detail::display_value(*iterator));
    }
    vector_widget(id, display);
}

inline void array_highlight(const std::string& id, int index) {
    ensure_initialized();
    internal::State::instance().touch_widget(id);
    if (auto* widget = internal::State::instance()
                           .get_widget_typed<internal::ArrayWidgetBase>(id)) {
        widget->clear_highlights();
        widget->highlight(index);
        widget->make_visuals_persistent();
    }
}

inline void array_highlight(const std::string& id, int first, int last) {
    ensure_initialized();
    internal::State::instance().touch_widget(id);
    if (auto* widget = internal::State::instance()
                           .get_widget_typed<internal::ArrayWidgetBase>(id)) {
        widget->clear_highlights();
        for (int index = first; index <= last; ++index) {
            widget->highlight(index);
        }
        widget->make_visuals_persistent();
    }
}

template <typename Indices>
void array_underline(const std::string& id, const Indices& indices) {
    ensure_initialized();
    auto& state = internal::State::instance();
    state.touch_widget(id);
    if (auto* widget = state.get_widget_typed<internal::ArrayWidgetBase>(id)) {
        widget->clear_underlines();
        for (const auto& index : indices) widget->underline(static_cast<int>(index));
    }
}

template <typename T, typename Container>
void array_underline(const std::string& id, std::stack<T, Container> indices) {
    std::vector<T> values;
    while (!indices.empty()) {
        values.push_back(indices.top());
        indices.pop();
    }
    array_underline(id, values);
}

template <typename T, typename Container>
void array_underline(const std::string& id, std::queue<T, Container> indices) {
    std::vector<T> values;
    while (!indices.empty()) {
        values.push_back(indices.front());
        indices.pop();
    }
    array_underline(id, values);
}

template <typename Matrix>
void matrix(const std::string& id, const Matrix& values) {
    ensure_initialized();
    internal::State::instance().touch_widget(id);
    std::vector<std::vector<std::string>> display;
    for (const auto& row : values) {
        auto& display_row = display.emplace_back();
        for (const auto& value : row) {
            display_row.push_back(detail::display_value(value));
        }
    }
    matrix_widget(id, display);
}

template <typename Matrix>
void table(const std::string& id, const Matrix& values) {
    matrix(id, values);
}

inline void visualize(const std::string& id, const std::string& current) {
    string(id, current);
}

template <typename T,
          std::enable_if_t<
              !detail::has_edulcni_view<T>::value &&
              detail::is_range<T>::value &&
              detail::is_range<detail::range_element_t<T>>::value,
              int> = 0>
void visualize(const std::string& id, const T& current) {
    matrix(id, current);
}

template <typename T,
          std::enable_if_t<
              !detail::has_edulcni_view<T>::value &&
              detail::is_range<T>::value &&
              !detail::is_range<detail::range_element_t<T>>::value,
              int> = 0>
void visualize(const std::string& id, const T& current) {
    array(id, current);
}

template <typename T,
          std::enable_if_t<
              !detail::has_edulcni_view<T>::value &&
              !detail::is_range<T>::value,
              int> = 0>
void visualize(const std::string& id, const T& current) {
    value(id, current);
}

template <typename T,
          std::enable_if_t<detail::has_edulcni_view<T>::value, int> = 0>
void visualize(const std::string& id, const T& current) {
    visualize(id, current.edulcni_view());
}

inline void matrix_highlight_cell(const std::string& id, int row, int column) {
    ensure_initialized();
    internal::State::instance().touch_widget(id);
    if (auto* widget = internal::State::instance()
                           .get_widget_typed<internal::MatrixWidgetBase>(id)) {
        widget->clear_highlights();
        widget->highlight(row, column);
        widget->make_visuals_persistent();
    }
}

template <typename Indices,
          std::enable_if_t<
              !std::is_integral<typename std::decay<Indices>::type>::value,
              int> = 0>
void array_focus(const std::string& id,
                 const Indices& indices,
                 FocusRole role = FocusRole::active,
                 const std::string& label = {}) {
    ensure_initialized();
    internal::State::instance().touch_widget(id);
    if (auto* widget = internal::State::instance()
                           .get_widget_typed<internal::ArrayWidgetBase>(id)) {
        widget->clear_highlights();
        const auto tooltip = focus_text(role, label);
        for (const auto& index : indices) {
            const int value = static_cast<int>(index);
            widget->highlight(value);
            widget->set_focus_tooltip(
                internal::ElementAddress::index(value), tooltip);
        }
        widget->mark_focus_visuals_transient();
    }
}

template <typename Index,
          std::enable_if_t<
              std::is_integral<typename std::decay<Index>::type>::value,
              int> = 0>
void array_focus(const std::string& id,
                 Index index,
                 FocusRole role = FocusRole::active,
                 const std::string& label = {}) {
    array_focus(id, std::vector<int>{static_cast<int>(index)}, role, label);
}

inline void array_focus(const std::string& id,
                        int first,
                        int last,
                        FocusRole role = FocusRole::active,
                        const std::string& label = {}) {
    std::vector<int> indices;
    for (int index = first; index <= last; ++index) {
        indices.push_back(index);
    }
    array_focus(id, indices, role, label);
}

template <typename Cells>
void matrix_focus(const std::string& id,
                  const Cells& cells,
                  FocusRole role = FocusRole::active,
                  const std::string& label = {}) {
    ensure_initialized();
    internal::State::instance().touch_widget(id);
    if (auto* widget = internal::State::instance()
                           .get_widget_typed<internal::MatrixWidgetBase>(id)) {
        widget->clear_highlights();
        const auto tooltip = focus_text(role, label);
        for (const auto& cell : cells) {
            const int row = static_cast<int>(detail::first(cell));
            const int column = static_cast<int>(detail::second(cell));
            widget->highlight(row, column);
            widget->set_focus_tooltip(
                internal::ElementAddress::cell(row, column), tooltip);
        }
        widget->mark_focus_visuals_transient();
    }
}

inline void matrix_focus(const std::string& id,
                         int row,
                         int column,
                         FocusRole role = FocusRole::active,
                         const std::string& label = {}) {
    matrix_focus(id, std::vector<std::pair<int, int>>{{row, column}}, role, label);
}

inline void graph(const std::string& id,
                  const std::vector<std::vector<int>>& adjacency) {
    ensure_initialized();
    create_graph_widget(id);
    set_graph(id, adjacency);
}

template <typename Adjacency>
void graph(const std::string& id, const Adjacency& adjacency) {
    ensure_initialized();
    const auto size = static_cast<std::size_t>(
        std::distance(std::begin(adjacency), std::end(adjacency)));
    std::vector<std::vector<int>> projected(size);
    std::size_t from = 0;
    for (const auto& outgoing : adjacency) {
        for (const auto& edge : outgoing) {
            const int to = detail::edge_target(edge);
            if (to >= 0 && static_cast<std::size_t>(to) < size) {
                projected[from].push_back(to);
            }
        }
        ++from;
    }
    graph(id, projected);
}

template <typename Edges>
void edges(const std::string& id,
           int vertex_count,
           const Edges& edge_list,
           bool directed = false) {
    ensure_initialized();
    const int count = std::max(0, vertex_count);
    std::vector<std::vector<int>> adjacency(static_cast<std::size_t>(count));
    for (const auto& edge : edge_list) {
        const int from = static_cast<int>(detail::first(edge));
        const int to = static_cast<int>(detail::second(edge));
        if (from < 0 || to < 0 || from >= count || to >= count) {
            continue;
        }
        adjacency[static_cast<std::size_t>(from)].push_back(to);
        if (!directed) {
            adjacency[static_cast<std::size_t>(to)].push_back(from);
        }
    }
    graph(id, adjacency);
}

template <typename Adjacency>
void weighted_graph(const std::string& id, const Adjacency& adjacency) {
    ensure_initialized();
    graph(id, adjacency);
    std::vector<std::string> labels;
    std::size_t from = 0;
    for (const auto& outgoing : adjacency) {
        for (const auto& edge : outgoing) {
            std::ostringstream label;
            label << from << " -> " << detail::edge_target(edge)
                  << ": " << detail::edge_weight(edge);
            labels.push_back(label.str());
        }
        ++from;
    }
    vector_widget(id + ".weights", labels);
}

template <typename LeftAdjacency>
void bipartite_graph(const std::string& id,
                     const LeftAdjacency& left_adjacency,
                     int right_size) {
    ensure_initialized();
    const int left_size = static_cast<int>(
        std::distance(std::begin(left_adjacency), std::end(left_adjacency)));
    const int safe_right_size = std::max(0, right_size);
    std::vector<std::vector<int>> adjacency(
        static_cast<std::size_t>(left_size + safe_right_size));
    int left = 0;
    for (const auto& outgoing : left_adjacency) {
        for (const auto& edge : outgoing) {
            const int right = detail::edge_target(edge);
            if (right < 0 || right >= safe_right_size) {
                continue;
            }
            const int right_vertex = left_size + right;
            adjacency[static_cast<std::size_t>(left)].push_back(right_vertex);
            adjacency[static_cast<std::size_t>(right_vertex)].push_back(left);
        }
        ++left;
    }
    create_graph_widget(id);
    set_bipartite(id, adjacency);
    std::vector<std::string> labels;
    labels.reserve(adjacency.size());
    for (int vertex = 0; vertex < left_size; ++vertex) {
        labels.push_back("L" + std::to_string(vertex));
    }
    for (int vertex = 0; vertex < safe_right_size; ++vertex) {
        labels.push_back("R" + std::to_string(vertex));
    }
    if (auto* widget = internal::State::instance()
                           .get_widget_typed<internal::GraphWidgetBase>(id)) {
        widget->set_vertex_labels(labels);
    }
}

template <typename Vertices, typename Edges>
void graph_highlight(const std::string& id,
                     const Vertices& vertices,
                     const Edges& edge_list) {
    ensure_initialized();
    internal::State::instance().touch_widget(id);
    clear_graph_highlights(id);
    for (const auto& vertex : vertices) {
        highlight_vertex(id, static_cast<int>(vertex));
    }
    for (const auto& edge : edge_list) {
        highlight_edge(id,
                       static_cast<int>(detail::first(edge)),
                       static_cast<int>(detail::second(edge)));
    }
    if (auto* widget = internal::State::instance()
                           .get_widget_typed<internal::GraphWidgetBase>(id)) {
        widget->make_visuals_persistent();
    }
}

template <typename Vertices, typename Edges>
void graph_focus(const std::string& id,
                 const Vertices& vertices,
                 const Edges& edge_list,
                 FocusRole role = FocusRole::active,
                 const std::string& label = {}) {
    graph_highlight(id, vertices, edge_list);
    if (auto* widget = internal::State::instance()
                           .get_widget_typed<internal::GraphWidgetBase>(id)) {
        const auto tooltip = focus_text(role, label);
        for (const auto& vertex : vertices) {
            widget->set_focus_tooltip(
                internal::ElementAddress::index(
                    static_cast<int>(vertex)),
                tooltip);
        }
        widget->set_widget_focus_tooltip(tooltip);
        widget->mark_focus_visuals_transient();
    }
}

template <typename Path>
void graph_path_focus(const std::string& id,
                      const Path& path,
                      FocusRole role = FocusRole::result,
                      const std::string& label = {}) {
    std::vector<int> vertices;
    std::vector<std::pair<int, int>> edges;
    for (const auto& vertex : path) {
        vertices.push_back(static_cast<int>(vertex));
    }
    for (std::size_t index = 1; index < vertices.size(); ++index) {
        edges.push_back({vertices[index - 1], vertices[index]});
    }
    graph_focus(id, vertices, edges, role, label);
}

template <typename Adjacency>
void tree(const std::string& id, const Adjacency& adjacency, int root = 0) {
    ensure_initialized();
    const auto size = static_cast<std::size_t>(
        std::distance(std::begin(adjacency), std::end(adjacency)));
    std::vector<std::vector<int>> projected(size);
    std::size_t from = 0;
    for (const auto& outgoing : adjacency) {
        for (const auto& edge : outgoing) {
            const int to = detail::edge_target(edge);
            if (to >= 0 && static_cast<std::size_t>(to) < size) {
                projected[from].push_back(to);
            }
        }
        ++from;
    }
    create_graph_widget(id);
    set_tree(id, projected, root);
}

template <typename Edges>
void tree_edges(const std::string& id,
                int vertex_count,
                const Edges& edge_list,
                int root = 0) {
    const int count = std::max(0, vertex_count);
    std::vector<std::vector<int>> adjacency(static_cast<std::size_t>(count));
    for (const auto& edge : edge_list) {
        const int from = static_cast<int>(detail::first(edge));
        const int to = static_cast<int>(detail::second(edge));
        if (from < 0 || to < 0 || from >= count || to >= count) {
            continue;
        }
        adjacency[static_cast<std::size_t>(from)].push_back(to);
        adjacency[static_cast<std::size_t>(to)].push_back(from);
    }
    tree(id, adjacency, root);
}

template <typename Parents>
void forest(const std::string& id, const Parents& parents) {
    ensure_initialized();
    const std::size_t size = static_cast<std::size_t>(
        std::distance(std::begin(parents), std::end(parents)));
    std::vector<std::vector<int>> adjacency(size + 1);
    const int root = static_cast<int>(size);
    std::size_t vertex = 0;
    for (const auto& parent_value : parents) {
        const int parent = static_cast<int>(parent_value);
        if (parent >= 0 && static_cast<std::size_t>(parent) < size &&
            parent != static_cast<int>(vertex)) {
            adjacency[static_cast<std::size_t>(parent)].push_back(
                static_cast<int>(vertex));
        } else {
            adjacency.back().push_back(static_cast<int>(vertex));
        }
        ++vertex;
    }
    create_graph_widget(id);
    set_tree(id, adjacency, root);
}

template <typename Storage>
void segment_tree(const std::string& id,
                  std::size_t leaf_count,
                  const Storage& one_based_storage) {
    ensure_initialized();
    SegmentTreeView view(id, leaf_count);
    const std::size_t storage_size = static_cast<std::size_t>(
        std::distance(std::begin(one_based_storage), std::end(one_based_storage)));
    const std::size_t count = std::min(view.node_count(),
                                       storage_size > 0 ? storage_size - 1 : 0);
    auto iterator = std::begin(one_based_storage);
    if (storage_size > 0) {
        ++iterator;
    }
    for (std::size_t index = 0; index < count; ++index, ++iterator) {
        view.set_value(index, detail::display_value(*iterator));
    }
}

template <typename Nodes>
void segment_tree_focus(const std::string& id,
                        std::size_t leaf_count,
                        const Nodes& one_based_nodes,
                        FocusRole role = FocusRole::changed,
                        const std::string& label = {}) {
    ensure_initialized();
    SegmentTreeView view(id, leaf_count);
    view.clear_highlights();
    auto* widget = internal::State::instance()
        .get_widget_typed<internal::GraphWidgetBase>(id);
    const auto tooltip = focus_text(role, label);
    for (const auto& node : one_based_nodes) {
        const int index = static_cast<int>(node);
        if (index > 0) {
            view.highlight_node(static_cast<std::size_t>(index - 1));
            if (widget) {
                widget->set_focus_tooltip(
                    internal::ElementAddress::index(index - 1), tooltip);
            }
        }
    }
    if (widget) {
        widget->mark_focus_visuals_transient();
    }
}

inline void segment_tree_range_focus(
    const std::string& id,
    std::size_t leaf_count,
    int left,
    int right,
    FocusRole role = FocusRole::active,
    const std::string& label = {}) {
    ensure_initialized();
    SegmentTreeView view(id, leaf_count);
    view.clear_highlights();
    if (left <= right && right >= 0) {
        view.highlight_range(static_cast<std::size_t>(std::max(0, left)),
                             static_cast<std::size_t>(right));
    }
    if (auto* widget = internal::State::instance()
                           .get_widget_typed<internal::GraphWidgetBase>(id)) {
        widget->set_widget_focus_tooltip(focus_text(role, label));
        widget->mark_focus_visuals_transient();
    }
}

template <typename Storage>
void interval_tree(const std::string& id,
                   std::size_t leaf_count,
                   const Storage& one_based_storage) {
    segment_tree(id, leaf_count, one_based_storage);
}

template <typename Points>
void points(const std::string& id, const Points& values) {
    ensure_initialized();
    const auto geometry = create_geometry_widget(id, 800.0, 600.0);
    clear_geometry(geometry);
    for (const auto& point : values) {
        draw_point(geometry, detail::DisplayPoint{
                                 detail::point_x(point), detail::point_y(point)});
    }
    if (std::begin(values) != std::end(values)) {
        auto_scale_view(geometry);
    }
}

template <typename Points>
void points_focus(const std::string& id,
                  const Points& values,
                  FocusRole role = FocusRole::active,
                  const std::string& label = {}) {
    ensure_initialized();
    internal::State::instance().touch_widget(id);
    const GeometryIDType geometry_id(id);
    clear_highlights(geometry_id);
    for (const auto& point : values) {
        highlight_point(geometry_id, detail::DisplayPoint{
                                         detail::point_x(point),
                                         detail::point_y(point)});
    }
    if (auto* widget = internal::State::instance()
                           .get_widget_typed<internal::GeometryWidgetBase>(id)) {
        widget->set_widget_focus_tooltip(focus_text(role, label));
        widget->mark_focus_visuals_transient();
    }
}

template <typename Segments>
void segments(const std::string& id, const Segments& values) {
    ensure_initialized();
    const auto geometry = create_geometry_widget(id, 800.0, 600.0);
    clear_geometry(geometry);
    bool any = false;
    for (const auto& segment : values) {
        const auto& start = detail::first(segment);
        const auto& finish = detail::second(segment);
        draw_segment(geometry,
                     detail::DisplayPoint{detail::point_x(start), detail::point_y(start)},
                     detail::DisplayPoint{detail::point_x(finish), detail::point_y(finish)});
        any = true;
    }
    if (any) {
        auto_scale_view(geometry);
    }
}

template <typename Points>
void polygon(const std::string& id, const Points& values) {
    ensure_initialized();
    const auto geometry = create_geometry_widget(id, 800.0, 600.0);
    clear_geometry(geometry);
    std::vector<detail::DisplayPoint> display;
    for (const auto& point : values) {
        display.push_back(
            {detail::point_x(point), detail::point_y(point)});
    }
    if (!display.empty()) {
        draw_polygon(geometry, display);
        auto_scale_view(geometry);
    }
}

template <typename Halfplanes>
void halfplanes(const std::string& id, const Halfplanes& values) {
    ensure_initialized();
    const auto geometry = create_geometry_widget(id, 480.0, 360.0);
    clear_geometry(geometry);
    bool any = false;
    for (const auto& halfplane : values) {
        using Halfplane = std::decay_t<decltype(halfplane)>;
        static_assert(
            detail::has_member_point<Halfplane>::value &&
                detail::has_member_direction<Halfplane>::value,
            "halfplanes() values must expose .point and .direction");
        draw_halfplane(
            geometry,
            detail::DisplayPoint{
                detail::point_x(halfplane.point),
                detail::point_y(halfplane.point)},
            detail::DisplayPoint{
                detail::point_x(halfplane.direction),
                detail::point_y(halfplane.direction)},
            "rgba(100, 181, 246, 0.28)", "blue");
        any = true;
    }
    if (any) {
        auto_scale_view(geometry);
    }
}

template <typename Points>
void points_overlay(const std::string& id, const Points& values,
                    const std::string& color = "red") {
    ensure_initialized();
    const GeometryIDType geometry(id);
    bool any = false;
    for (const auto& point : values) {
        draw_point(
            geometry,
            detail::DisplayPoint{
                detail::point_x(point), detail::point_y(point)},
            color);
        any = true;
    }
    if (any) {
        auto_scale_view(geometry);
    }
}

template <typename Points>
void polygon_overlay(const std::string& id, const Points& values) {
    ensure_initialized();
    const GeometryIDType geometry(id);
    std::vector<detail::DisplayPoint> display;
    for (const auto& point : values) {
        display.push_back(
            {detail::point_x(point), detail::point_y(point)});
    }
    if (!display.empty()) {
        draw_polygon(
            geometry, display, "transparent", "green", 2.0, false);
        auto_scale_view(geometry);
    }
}

template <typename Lines>
void lines(const std::string& id, const Lines& values) {
    ensure_initialized();
    LineContainerView view(id);
    std::vector<LineContainerView::LineDefinition> display;
    for (const auto& line : values) {
        double slope;
        double intercept;
        if constexpr (detail::has_member_slope<std::decay_t<decltype(line)>>::value &&
                      detail::has_member_intercept<std::decay_t<decltype(line)>>::value) {
            slope = static_cast<double>(line.slope);
            intercept = static_cast<double>(line.intercept);
        } else {
            slope = static_cast<double>(detail::first(line));
            intercept = static_cast<double>(detail::second(line));
        }
        display.push_back({slope, intercept,
                           "y = " + detail::display_value(slope) + "x + " +
                               detail::display_value(intercept)});
    }
    view.set_lines(display);
}

inline void bits(const std::string& id, std::uint64_t value, int width) {
    ensure_initialized();
    width = std::max(1, std::min(width, 64));
    std::vector<int> display;
    display.reserve(static_cast<std::size_t>(width));
    for (int bit = width - 1; bit >= 0; --bit) {
        display.push_back(static_cast<int>((value >> bit) & 1u));
    }
    vector_widget(id, display);
}

template <typename Queue>
void queue(const std::string& id, Queue values) {
    ensure_initialized();
    std::vector<std::string> display;
    while (!values.empty()) {
        display.push_back(detail::display_value(values.front()));
        values.pop();
    }
    vector_widget(id, display);
}

template <typename Stack>
void stack(const std::string& id, Stack values) {
    ensure_initialized();
    std::vector<std::string> display;
    while (!values.empty()) {
        display.push_back(detail::display_value(values.top()));
        values.pop();
    }
    std::reverse(display.begin(), display.end());
    vector_widget(id, display);
}

template <typename Heap>
void priority_queue(const std::string& id, Heap values) {
    ensure_initialized();
    std::vector<std::string> display;
    while (!values.empty()) {
        display.push_back(detail::display_value(values.top()));
        values.pop();
    }
    vector_widget(id, display);
}

template <typename Heap>
void heap(const std::string& id, Heap values) {
    priority_queue(id, std::move(values));
}

template <typename Range>
void deque(const std::string& id, const Range& values) {
    array(id, values);
}

template <typename Range>
void histogram(const std::string& id, const Range& values) {
    ensure_initialized();
    std::vector<double> heights;
    std::vector<std::string> labels;
    for (const auto& value : values) {
        heights.push_back(static_cast<double>(value));
        labels.push_back(detail::display_value(value));
    }
    auto* widget = internal::State::instance()
        .get_or_create_widget<internal::HistogramWidget>(id);
    widget->update(std::move(heights), std::move(labels));
}

inline void histogram_rectangle(const std::string& id, int first, int last,
                                double height) {
    ensure_initialized();
    auto& state = internal::State::instance();
    state.touch_widget(id);
    if (auto* widget = state.get_widget_typed<internal::HistogramWidget>(id)) {
        widget->set_rectangle(first, last, height);
    }
}

template <typename Range>
void transcript(const std::string& id, const Range& entries) {
    array(id, entries);
}

template <typename T, typename Maximum>
void gauge(const std::string& id, const T& current, const Maximum& maximum) {
    value(id, detail::display_value(current) + " / " +
                  detail::display_value(maximum));
}

template <typename Range>
void recursion_stack(const std::string& id, const Range& frames) {
    array(id, frames);
}

template <typename Words>
void trie(const std::string& id, const Words& words) {
    ensure_initialized();
    std::vector<std::vector<int>> adjacency(1);
    std::vector<std::string> labels(1, "root");
    std::vector<std::vector<std::pair<char, int>>> transitions(1);
    for (const auto& word : words) {
        int node = 0;
        for (const char symbol : word) {
            auto& outgoing = transitions[static_cast<std::size_t>(node)];
            auto found = std::find_if(outgoing.begin(), outgoing.end(),
                                      [symbol](const auto& transition) {
                                          return transition.first == symbol;
                                      });
            if (found == outgoing.end()) {
                const int child = static_cast<int>(adjacency.size());
                outgoing.push_back({symbol, child});
                adjacency.emplace_back();
                transitions.emplace_back();
                labels.push_back(std::string(1, symbol));
                adjacency[static_cast<std::size_t>(node)].push_back(child);
                node = child;
            } else {
                node = found->second;
            }
        }
        labels[static_cast<std::size_t>(node)] += "*";
    }
    create_graph_widget(id);
    set_tree(id, adjacency, 0);
    if (auto* widget = internal::State::instance()
                           .get_widget_typed<internal::GraphWidgetBase>(id)) {
        widget->set_vertex_labels(labels);
    }
}

template <typename T, typename Container>
void visualize(const std::string& id,
               const std::queue<T, Container>& current) {
    queue(id, current);
}

template <typename T, typename Container>
void visualize(const std::string& id,
               const std::stack<T, Container>& current) {
    stack(id, current);
}

template <typename T, typename Container, typename Compare>
void visualize(
    const std::string& id,
    const std::priority_queue<T, Container, Compare>& current) {
    priority_queue(id, current);
}

} // namespace live
} // namespace edulcni
