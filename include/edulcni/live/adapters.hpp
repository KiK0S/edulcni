#pragma once

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <queue>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "edulcni/core/state.hpp"
#include "edulcni/widgets/array.hpp"
#include "edulcni/widgets/binary_mask.hpp"
#include "edulcni/widgets/data_structures.hpp"
#include "edulcni/widgets/geometry.hpp"
#include "edulcni/widgets/graph.hpp"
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

template <typename T>
std::string display_value(const T& value) {
    if constexpr (is_streamable<T>::value) {
        std::ostringstream output;
        output << value;
        return output.str();
    } else {
        (void)value;
        return "<value>";
    }
}

} // namespace detail

inline void ensure_initialized() {
    auto& state = internal::State::instance();
    if (!state.initialized()) {
        state.initialize_live();
    }
}

inline void step(const std::string& label = {}) {
    ensure_initialized();
    internal::State::instance().step(label);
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

template <typename Matrix>
void matrix(const std::string& id, const Matrix& values) {
    ensure_initialized();
    std::vector<std::vector<std::string>> display;
    for (const auto& row : values) {
        auto& display_row = display.emplace_back();
        for (const auto& value : row) {
            display_row.push_back(detail::display_value(value));
        }
    }
    matrix_widget(id, display);
}

inline void graph(const std::string& id,
                  const std::vector<std::vector<int>>& adjacency) {
    ensure_initialized();
    create_graph_widget(id);
    set_graph(id, adjacency);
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

template <typename Points>
void points(const std::string& id, const Points& values) {
    ensure_initialized();
    const auto geometry = create_geometry_widget(id, 800.0, 600.0);
    clear_geometry(geometry);
    for (const auto& point : values) {
        draw_point(geometry, point);
    }
    if (std::begin(values) != std::end(values)) {
        auto_scale_view(geometry);
    }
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

} // namespace live
} // namespace edulcni
