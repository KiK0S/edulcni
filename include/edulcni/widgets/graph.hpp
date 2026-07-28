/**
 * Graph widget for edulcni
 */
#pragma once

#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <string>
#include <memory>
#include <iostream>
#include <set>
#include <cmath>
#include <functional>
#include <queue>
#include "edulcni/core/widget.hpp"
#include "edulcni/core/state.hpp"
#include "edulcni/core/render.hpp"
#include "edulcni/core/measurement.hpp"

namespace edulcni {
namespace internal {

// Represents a vertex in the graph
struct Vertex {
    int id;
    double x, y;        // Position
    std::string label;  // Display label
    std::vector<std::string> label_lines;
    render::Size size{40.0, 40.0};
    bool highlighted = false;
    render::Color fill_color = render::Color(200, 200, 255);
    render::Color stroke_color = render::Color::Black();

    Vertex(int id, double x, double y, std::string label)
        : id(id), x(x), y(y), label(std::move(label)), label_lines{this->label} {}
};

// Represents an edge in the graph
struct Edge {
    int from;
    int to;
    bool highlighted = false;
    
    Edge(int from, int to) : from(from), to(to) {}
};

inline void measure_vertex(Vertex& vertex) {
    if (vertex.label_lines.empty()) {
        vertex.label_lines.push_back(vertex.label);
    }
    render::LabeledBoxStyle style;
    style.minimum_size = {40.0, 40.0};
    vertex.size = render::layout_labeled_box(vertex.label_lines, style).size;
}

inline std::unique_ptr<render::Element> render_measured_graph(
    const std::vector<Vertex>& vertices, const std::vector<Edge>& edges) {
    auto group = std::make_unique<render::Group>();
    for (const auto& edge : edges) {
        if (edge.from < 0 || edge.to < 0 ||
            static_cast<std::size_t>(edge.from) >= vertices.size() ||
            static_cast<std::size_t>(edge.to) >= vertices.size()) {
            continue;
        }
        const auto& from = vertices[edge.from];
        const auto& to = vertices[edge.to];
        group->add(std::make_unique<render::Line>(
            from.x, from.y, to.x, to.y,
            edge.highlighted ? render::Color::Red() : render::Color(100, 100, 100),
            edge.highlighted ? 2.0 : 1.0));
    }

    render::LabeledBoxStyle style;
    style.minimum_size = {40.0, 40.0};
    for (const auto& vertex : vertices) {
        const double stroke_width = vertex.highlighted ? 2.0 : 1.0;
        group->add(std::make_unique<render::Ellipse>(
            vertex.x, vertex.y, vertex.size.width / 2.0,
            vertex.size.height / 2.0,
            vertex.highlighted ? render::Color::Yellow() : vertex.fill_color,
            vertex.highlighted ? render::Color::Black() : vertex.stroke_color,
            stroke_width));
        const auto layout = render::layout_labeled_box(vertex.label_lines, style);
        const double top = vertex.y - vertex.size.height / 2.0;
        for (std::size_t line = 0; line < vertex.label_lines.size(); ++line) {
            group->add(std::make_unique<render::Text>(
                vertex.x, top + layout.line_y[line], vertex.label_lines[line],
                style.text_style, render::Color::Black()));
        }
    }
    return group;
}

// Base strategy class for graph rendering
class GraphStrategy {
public:
    virtual ~GraphStrategy() = default;
    
    // Layout vertices based on the strategy
    virtual void layout_vertices(std::vector<Vertex>& vertices, 
                                const std::vector<Edge>& edges,
                                const std::vector<std::vector<int>>& adj_list) = 0;
    
    // Render the graph using the strategy
    virtual std::unique_ptr<render::Element> render(const std::vector<Vertex>& vertices,
                                                   const std::vector<Edge>& edges) const = 0;
};

// Circular layout strategy (default)
class CircularStrategy : public GraphStrategy {
public:
    void layout_vertices(std::vector<Vertex>& vertices, 
                        const std::vector<Edge>& edges,
                        const std::vector<std::vector<int>>& adj_list) override {
        int n = vertices.size();
        if (n == 0) return;
        
        double circumference = 0.0;
        double maximum_width = 0.0;
        double maximum_height = 0.0;
        for (const auto& vertex : vertices) {
            circumference += vertex.size.width + 20.0;
            maximum_width = std::max(maximum_width, vertex.size.width);
            maximum_height = std::max(maximum_height, vertex.size.height);
        }
        double radius = n == 1 ? 0.0 : std::max(60.0, circumference / (2.0 * M_PI));
        if (n > 1) {
            const double chord_factor = 2.0 * std::sin(M_PI / n);
            for (int i = 0; i < n; ++i) {
                const int next = (i + 1) % n;
                const double required_chord =
                    (vertices[i].size.width + vertices[next].size.width) / 2.0 + 20.0;
                radius = std::max(radius, required_chord / chord_factor);
            }
        }
        double center_x = radius + maximum_width / 2.0 + 20.0;
        double center_y = radius + maximum_height / 2.0 + 20.0;
        
        for (int i = 0; i < n; i++) {
            double angle = 2.0 * M_PI * i / n;
            vertices[i].x = center_x + radius * cos(angle);
            vertices[i].y = center_y + radius * sin(angle);
        }
    }
    
    std::unique_ptr<render::Element> render(const std::vector<Vertex>& vertices,
                                           const std::vector<Edge>& edges) const override {
        auto group = std::make_unique<render::Group>();
        
        // Render edges first (so they appear behind vertices)
        for (const auto& edge : edges) {
            const Vertex* from_vertex = nullptr;
            const Vertex* to_vertex = nullptr;
            
            // Find the vertices for this edge
            for (const auto& v : vertices) {
                if (v.id == edge.from) from_vertex = &v;
                if (v.id == edge.to) to_vertex = &v;
            }
            
            if (from_vertex && to_vertex) {
                render::Color edge_color = edge.highlighted ? 
                    render::Color::Red() : render::Color(100, 100, 100);
                
                double stroke_width = edge.highlighted ? 2.0 : 1.0;
                
                group->add(std::make_unique<render::Line>(
                    from_vertex->x, from_vertex->y, to_vertex->x, to_vertex->y, 
                    edge_color, stroke_width
                ));
            }
        }
        
        // Render vertices
        for (const auto& vertex : vertices) {
            render::Color bg_color = vertex.highlighted ?
                render::Color::Yellow() : vertex.fill_color;
            render::Color border_color = vertex.highlighted ?
                render::Color::Black() : vertex.stroke_color;
            double stroke_width = vertex.highlighted ? 2.0 : 1.0;

            group->add(std::make_unique<render::Circle>(
                vertex.x, vertex.y, 20,
                bg_color, border_color, stroke_width
            ));
            
            group->add(std::make_unique<render::Text>(
                vertex.x, vertex.y, vertex.label,
                "14px Arial", render::Color::Black(), "center"
            ));
        }
        
        return group;
    }
};

// Tree layout strategy
class TreeStrategy : public GraphStrategy {
private:
    int root_;
    
public:
    TreeStrategy(int root = 0) : root_(root) {}
    
    void layout_vertices(std::vector<Vertex>& vertices, 
                        const std::vector<Edge>& edges,
                        const std::vector<std::vector<int>>& adj_list) override {
        (void)edges;
        const int n = static_cast<int>(vertices.size());
        if (n == 0) return;

        std::vector<std::vector<int>> children(n);
        std::vector<int> depth(n, -1);
        std::vector<int> roots;
        const int preferred_root = root_ >= 0 && root_ < n ? root_ : 0;
        std::vector<int> candidates{preferred_root};
        for (int i = 0; i < n; ++i) if (i != preferred_root) candidates.push_back(i);
        for (int candidate : candidates) {
            if (depth[candidate] != -1) continue;
            roots.push_back(candidate);
            depth[candidate] = 0;
            std::queue<int> queue;
            queue.push(candidate);
            while (!queue.empty()) {
                const int vertex = queue.front();
                queue.pop();
                if (static_cast<std::size_t>(vertex) >= adj_list.size()) continue;
                for (int neighbor : adj_list[vertex]) {
                    if (neighbor < 0 || neighbor >= n || depth[neighbor] != -1) continue;
                    depth[neighbor] = depth[vertex] + 1;
                    children[vertex].push_back(neighbor);
                    queue.push(neighbor);
                }
            }
        }

        int maximum_depth = 0;
        for (int value : depth) maximum_depth = std::max(maximum_depth, value);
        std::vector<double> level_heights(maximum_depth + 1, 0.0);
        for (int i = 0; i < n; ++i) {
            level_heights[depth[i]] = std::max(level_heights[depth[i]], vertices[i].size.height);
        }
        std::vector<double> level_centers(level_heights.size(), 0.0);
        double top = 20.0;
        for (std::size_t level = 0; level < level_heights.size(); ++level) {
            level_centers[level] = top + level_heights[level] / 2.0;
            top += level_heights[level] + 40.0;
        }

        std::vector<double> subtree_width(n, 0.0);
        std::function<double(int)> measure = [&](int vertex) {
            double child_width = 0.0;
            for (int child : children[vertex]) {
                if (child_width > 0.0) child_width += 20.0;
                child_width += measure(child);
            }
            subtree_width[vertex] = std::max(vertices[vertex].size.width, child_width);
            return subtree_width[vertex];
        };
        for (int root : roots) measure(root);

        std::function<void(int, double)> place = [&](int vertex, double left) {
            vertices[vertex].x = left + subtree_width[vertex] / 2.0;
            vertices[vertex].y = level_centers[depth[vertex]];
            double child_width = 0.0;
            for (int child : children[vertex]) {
                if (child_width > 0.0) child_width += 20.0;
                child_width += subtree_width[child];
            }
            double child_left = left + (subtree_width[vertex] - child_width) / 2.0;
            for (int child : children[vertex]) {
                place(child, child_left);
                child_left += subtree_width[child] + 20.0;
            }
        };
        double left = 20.0;
        for (int root : roots) {
            place(root, left);
            left += subtree_width[root] + 40.0;
        }
    }
    
    std::unique_ptr<render::Element> render(const std::vector<Vertex>& vertices,
                                           const std::vector<Edge>& edges) const override {
        auto group = std::make_unique<render::Group>();
        
        // Render edges first
        for (const auto& edge : edges) {
            const Vertex* from_vertex = nullptr;
            const Vertex* to_vertex = nullptr;
            
            for (const auto& v : vertices) {
                if (v.id == edge.from) from_vertex = &v;
                if (v.id == edge.to) to_vertex = &v;
            }
            
            if (from_vertex && to_vertex) {
                render::Color edge_color = edge.highlighted ? 
                    render::Color::Red() : render::Color(100, 100, 100);
                
                double stroke_width = edge.highlighted ? 2.0 : 1.0;
                
                group->add(std::make_unique<render::Line>(
                    from_vertex->x, from_vertex->y, to_vertex->x, to_vertex->y, 
                    edge_color, stroke_width
                ));
            }
        }
        
        // Render vertices
        for (const auto& vertex : vertices) {
            render::Color bg_color = vertex.highlighted ?
                render::Color::Yellow() : vertex.fill_color;
            render::Color border_color = vertex.highlighted ?
                render::Color::Black() : vertex.stroke_color;
            double stroke_width = vertex.highlighted ? 2.0 : 1.0;

            group->add(std::make_unique<render::Circle>(
                vertex.x, vertex.y, 20,
                bg_color, border_color, stroke_width
            ));
            
            group->add(std::make_unique<render::Text>(
                vertex.x, vertex.y, vertex.label,
                "14px Arial", render::Color::Black(), "center"
            ));
        }
        
        return group;
    }
};

// BFS layered layout strategy
class BFSLayeredStrategy : public GraphStrategy {
private:
    int start_vertex_;
    
public:
    BFSLayeredStrategy(int start_vertex = 0) : start_vertex_(start_vertex) {}
    
    void layout_vertices(std::vector<Vertex>& vertices, 
                        const std::vector<Edge>& edges,
                        const std::vector<std::vector<int>>& adj_list) override {
        (void)edges;
        const int n = static_cast<int>(vertices.size());
        if (n == 0) return;

        std::vector<int> layer(n, -1);
        std::queue<int> q;
        const int start = start_vertex_ >= 0 && start_vertex_ < n ? start_vertex_ : 0;
        q.push(start);
        layer[start] = 0;
        
        while (!q.empty()) {
            int v = q.front();
            q.pop();
            
            if (static_cast<std::size_t>(v) >= adj_list.size()) continue;
            for (int neighbor : adj_list[v]) {
                if (neighbor >= 0 && neighbor < n && layer[neighbor] == -1) {
                    layer[neighbor] = layer[v] + 1;
                    q.push(neighbor);
                }
            }
        }
        
        int max_layer = *std::max_element(layer.begin(), layer.end());
        std::vector<std::vector<int>> layers(max_layer + 1);
        std::vector<int> unreachable;
        for (int i = 0; i < n; ++i) {
            if (layer[i] < 0) unreachable.push_back(i);
            else layers[layer[i]].push_back(i);
        }

        double y = 20.0;
        double reachable_width = 0.0;
        for (const auto& current_layer : layers) {
            double width = 0.0;
            double height = 0.0;
            for (int vertex : current_layer) {
                if (width > 0.0) width += 20.0;
                width += vertices[vertex].size.width;
                height = std::max(height, vertices[vertex].size.height);
            }
            double x = 20.0;
            for (int vertex : current_layer) {
                vertices[vertex].x = x + vertices[vertex].size.width / 2.0;
                vertices[vertex].y = y + height / 2.0;
                x += vertices[vertex].size.width + 20.0;
            }
            reachable_width = std::max(reachable_width, width);
            y += height + 40.0;
        }

        double unreachable_y = 20.0;
        const double unreachable_x = reachable_width + 60.0;
        for (int vertex : unreachable) {
            vertices[vertex].x = unreachable_x + vertices[vertex].size.width / 2.0;
            vertices[vertex].y = unreachable_y + vertices[vertex].size.height / 2.0;
            unreachable_y += vertices[vertex].size.height + 20.0;
        }
    }
    
    std::unique_ptr<render::Element> render(const std::vector<Vertex>& vertices,
                                           const std::vector<Edge>& edges) const override {
        auto group = std::make_unique<render::Group>();
        
        // Render edges first
        for (const auto& edge : edges) {
            const Vertex* from_vertex = nullptr;
            const Vertex* to_vertex = nullptr;
            
            for (const auto& v : vertices) {
                if (v.id == edge.from) from_vertex = &v;
                if (v.id == edge.to) to_vertex = &v;
            }
            
            if (from_vertex && to_vertex) {
                render::Color edge_color = edge.highlighted ? 
                    render::Color::Red() : render::Color(100, 100, 100);
                
                double stroke_width = edge.highlighted ? 2.0 : 1.0;
                
                group->add(std::make_unique<render::Line>(
                    from_vertex->x, from_vertex->y, to_vertex->x, to_vertex->y, 
                    edge_color, stroke_width
                ));
            }
        }
        
        // Render vertices
        for (const auto& vertex : vertices) {
            render::Color bg_color = vertex.highlighted ?
                render::Color::Yellow() : vertex.fill_color;
            render::Color border_color = vertex.highlighted ?
                render::Color::Black() : vertex.stroke_color;
            double stroke_width = vertex.highlighted ? 2.0 : 1.0;

            group->add(std::make_unique<render::Circle>(
                vertex.x, vertex.y, 20,
                bg_color, border_color, stroke_width
            ));

            group->add(std::make_unique<render::Text>(
                vertex.x, vertex.y, vertex.label,
                "14px Arial", render::Color::Black(), "center"
            ));
        }
        
        return group;
    }
};

// Bipartite graph layout strategy
class BipartiteStrategy : public GraphStrategy {
public:
    void layout_vertices(std::vector<Vertex>& vertices, 
                        const std::vector<Edge>& edges,
                        const std::vector<std::vector<int>>& adj_list) override {
        const int n = static_cast<int>(vertices.size());
        if (n == 0) return;

        std::vector<int> color(n, -1);
        std::queue<int> q;
        for (int start = 0; start < n; ++start) {
            if (color[start] != -1) continue;
            color[start] = 0;
            q.push(start);
            while (!q.empty()) {
                int v = q.front();
                q.pop();
                if (static_cast<std::size_t>(v) >= adj_list.size()) continue;
                for (int neighbor : adj_list[v]) {
                    if (neighbor < 0 || neighbor >= n) continue;
                    if (color[neighbor] == -1) {
                        color[neighbor] = 1 - color[v];
                        q.push(neighbor);
                    } else if (color[neighbor] == color[v]) {
                        CircularStrategy().layout_vertices(vertices, edges, adj_list);
                        return;
                    }
                }
            }
        }

        std::vector<int> left_pos, right_pos;
        double left_width = 0.0;
        double right_width = 0.0;
        for (int i = 0; i < n; i++) {
            if (color[i] == 0) {
                left_pos.push_back(i);
                left_width = std::max(left_width, vertices[i].size.width);
            } else {
                right_pos.push_back(i);
                right_width = std::max(right_width, vertices[i].size.width);
            }
        }

        const auto place_column = [&](const std::vector<int>& partition, double center_x) {
            double y = 20.0;
            for (int vertex : partition) {
                vertices[vertex].x = center_x;
                vertices[vertex].y = y + vertices[vertex].size.height / 2.0;
                y += vertices[vertex].size.height + 20.0;
            }
        };
        place_column(left_pos, 20.0 + left_width / 2.0);
        place_column(right_pos, 20.0 + left_width + 60.0 + right_width / 2.0);
    }
    
    std::unique_ptr<render::Element> render(const std::vector<Vertex>& vertices,
                                           const std::vector<Edge>& edges) const override {
        auto group = std::make_unique<render::Group>();
        
        // Render edges first
        for (const auto& edge : edges) {
            const Vertex* from_vertex = nullptr;
            const Vertex* to_vertex = nullptr;
            
            for (const auto& v : vertices) {
                if (v.id == edge.from) from_vertex = &v;
                if (v.id == edge.to) to_vertex = &v;
            }
            
            if (from_vertex && to_vertex) {
                render::Color edge_color = edge.highlighted ? 
                    render::Color::Red() : render::Color(100, 100, 100);
                
                double stroke_width = edge.highlighted ? 2.0 : 1.0;
                
                group->add(std::make_unique<render::Line>(
                    from_vertex->x, from_vertex->y, to_vertex->x, to_vertex->y, 
                    edge_color, stroke_width
                ));
            }
        }
        
        // Render vertices
        for (const auto& vertex : vertices) {
            render::Color bg_color = vertex.highlighted ? 
                render::Color::Yellow() : render::Color(200, 200, 255);
            
            group->add(std::make_unique<render::Circle>(
                vertex.x, vertex.y, 20,
                bg_color, render::Color::Black(), 1.0
            ));
            
            group->add(std::make_unique<render::Text>(
                vertex.x, vertex.y, vertex.label,
                "14px Arial", render::Color::Black(), "center"
            ));
        }
        
        return group;
    }
};

// Planar graph layout strategy
class PlanarStrategy : public GraphStrategy {
public:
    void layout_vertices(std::vector<Vertex>& vertices, 
                        const std::vector<Edge>& edges,
                        const std::vector<std::vector<int>>& adj_list) override {
        // For now, use circular layout as fallback
        // In a full implementation, this would use a proper planar embedding algorithm
        CircularStrategy().layout_vertices(vertices, edges, adj_list);
    }
    
    std::unique_ptr<render::Element> render(const std::vector<Vertex>& vertices,
                                           const std::vector<Edge>& edges) const override {
        auto group = std::make_unique<render::Group>();
        
        // Build adjacency list for face detection
        std::unordered_map<int, std::vector<int>> adj;
        for (const auto& edge : edges) {
            adj[edge.from].push_back(edge.to);
            adj[edge.to].push_back(edge.from);
        }
        
        // Simple face detection (naive approach)
        std::vector<std::vector<int>> faces;
        std::set<std::set<int>> seen_faces;
        
        auto is_new_face = [&](const std::vector<int>& face) {
            std::set<int> s(face.begin(), face.end());
            return seen_faces.insert(s).second;
        };
        
        // Find faces using DFS
        for (const auto& edge : edges) {
            int u = edge.from, v = edge.to;
            std::vector<int> path = {u, v};
            std::set<int> visited = {u, v};
            bool found = false;
            
            std::function<void(int,int)> dfs = [&](int curr, int prev) {
                if (found) return;
                for (int w : adj[curr]) {
                    if (w == prev) continue;
                    if (w == u && path.size() > 2) {
                        if (is_new_face(path)) {
                            faces.push_back(path);
                        }
                        found = true;
                        return;
                    }
                    if (!visited.count(w)) {
                        path.push_back(w);
                        visited.insert(w);
                        dfs(w, curr);
                        path.pop_back();
                        visited.erase(w);
                    }
                }
            };
            dfs(v, u);
        }
        
        // Draw faces as polygons
        for (const auto& face : faces) {
            std::vector<std::pair<double,double>> pts;
            for (int idx : face) {
                for (const auto& v : vertices) {
                    if (v.id == idx) {
                        pts.emplace_back(v.x, v.y);
                        break;
                    }
                }
            }
            
            if (pts.size() >= 3) {
                // Create polygon outline
                for (size_t i = 0; i < pts.size(); i++) {
                    size_t next = (i + 1) % pts.size();
                    group->add(std::make_unique<render::Line>(
                        pts[i].first, pts[i].second, pts[next].first, pts[next].second,
                        render::Color(173, 216, 230, 100), 1.0
                    ));
                }
            }
        }
        
        // Draw edges
        for (const auto& edge : edges) {
            const Vertex* from_vertex = nullptr;
            const Vertex* to_vertex = nullptr;
            
            for (const auto& v : vertices) {
                if (v.id == edge.from) from_vertex = &v;
                if (v.id == edge.to) to_vertex = &v;
            }
            
            if (from_vertex && to_vertex) {
                render::Color edge_color = edge.highlighted ? 
                    render::Color::Red() : render::Color::Black();
                
                double stroke_width = edge.highlighted ? 2.0 : 1.0;
                
                group->add(std::make_unique<render::Line>(
                    from_vertex->x, from_vertex->y, to_vertex->x, to_vertex->y, 
                    edge_color, stroke_width
                ));
            }
        }
        
        // Draw vertices
        for (const auto& vertex : vertices) {
            render::Color bg_color = vertex.highlighted ?
                render::Color::Yellow() : vertex.fill_color;
            render::Color border_color = vertex.highlighted ?
                render::Color::Black() : vertex.stroke_color;
            double stroke_width = vertex.highlighted ? 3.0 : 2.0;

            group->add(std::make_unique<render::Circle>(
                vertex.x, vertex.y, 18,
                bg_color, border_color, stroke_width
            ));
            
            group->add(std::make_unique<render::Text>(
                vertex.x, vertex.y, vertex.label,
                "16px Arial", render::Color::Black(), "center"
            ));
        }
        
        return group;
    }
};

// Type-erased base graph widget
class GraphWidgetBase : public Widget {
protected:
    std::vector<Vertex> vertices_;
    std::vector<Edge> edges_;
    std::unique_ptr<GraphStrategy> strategy_;
    
    // Constants for layout
    static constexpr double NODE_RADIUS = 20;
    static constexpr double PADDING = 40;
    
public:
    GraphWidgetBase(std::string id) : Widget(std::move(id)) {
        // Default to circular strategy
        strategy_ = std::make_unique<CircularStrategy>();
    }
    
    void set_strategy(std::unique_ptr<GraphStrategy> strategy) {
        strategy_ = std::move(strategy);
        if (!vertices_.empty()) {
            for (auto& vertex : vertices_) measure_vertex(vertex);
            strategy_->layout_vertices(vertices_, edges_, get_adjacency_list());
            calculate_dimensions();
        }
    }
    
    void set_graph(const std::vector<std::vector<int>>& adj_list) {
        // Clear existing data
        vertices_.clear();
        edges_.clear();
        
        // Create vertices
        int n = adj_list.size();
        for (int i = 0; i < n; i++) {
            vertices_.emplace_back(i, 0, 0, std::to_string(i));
            measure_vertex(vertices_.back());
        }
        
        // Create edges (avoiding duplicates for undirected graphs)
        std::set<std::pair<int, int>> edge_set;
        
        for (int i = 0; i < n; i++) {
            for (int neighbor : adj_list[i]) {
                // Ensure we don't add the same edge twice for undirected graphs
                int min_v = std::min(i, neighbor);
                int max_v = std::max(i, neighbor);
                
                auto edge_pair = std::make_pair(min_v, max_v);
                if (edge_set.find(edge_pair) == edge_set.end()) {
                    edges_.emplace_back(i, neighbor);
                    edge_set.insert(edge_pair);
                }
            }
        }
        
        // Layout vertices using current strategy
        strategy_->layout_vertices(vertices_, edges_, adj_list);
        calculate_dimensions();
    }
    
    void set_tree(const std::vector<std::vector<int>>& adj_list, int root = 0) {
        set_strategy(std::make_unique<TreeStrategy>(root));
        set_graph(adj_list);
    }
    
    void set_bfs_layered(const std::vector<std::vector<int>>& adj_list, int start = 0) {
        set_strategy(std::make_unique<BFSLayeredStrategy>(start));
        set_graph(adj_list);
    }
    
    void set_bipartite(const std::vector<std::vector<int>>& adj_list) {
        set_strategy(std::make_unique<BipartiteStrategy>());
        set_graph(adj_list);
    }
    
    void set_planar(const std::vector<std::vector<int>>& adj_list) {
        set_strategy(std::make_unique<PlanarStrategy>());
        set_graph(adj_list);
    }
    
    void highlight_vertex(int id, bool highlight = true) {
        for (auto& vertex : vertices_) {
            if (vertex.id == id) {
                vertex.highlighted = highlight;
                break;
            }
        }
    }

    void set_vertex_label(int id, const std::string& label) {
        for (auto& vertex : vertices_) {
            if (vertex.id == id) {
                vertex.label = label;
                vertex.label_lines = {label};
                refresh_layout();
                break;
            }
        }
    }

    void set_vertex_labels(const std::vector<std::string>& labels) {
        size_t limit = std::min(vertices_.size(), labels.size());
        for (size_t i = 0; i < limit; ++i) {
            vertices_[i].label = labels[i];
            vertices_[i].label_lines = {labels[i]};
        }
        refresh_layout();
    }

    void set_vertex_label_lines(int id, const std::vector<std::string>& lines) {
        for (auto& vertex : vertices_) {
            if (vertex.id == id) {
                vertex.label_lines = lines;
                vertex.label = lines.empty() ? std::string{} : lines.front();
                refresh_layout();
                break;
            }
        }
    }

    void set_vertex_label_lines(const std::vector<std::vector<std::string>>& lines) {
        const size_t limit = std::min(vertices_.size(), lines.size());
        for (size_t i = 0; i < limit; ++i) {
            vertices_[i].label_lines = lines[i];
            vertices_[i].label = lines[i].empty() ? std::string{} : lines[i].front();
        }
        refresh_layout();
    }

    void set_vertex_color(int id, render::Color fill, render::Color stroke = render::Color::Black()) {
        for (auto& vertex : vertices_) {
            if (vertex.id == id) {
                vertex.fill_color = fill;
                vertex.stroke_color = stroke;
                break;
            }
        }
    }

    void set_vertex_colors(const std::vector<render::Color>& fills,
                           render::Color stroke = render::Color::Black()) {
        size_t limit = std::min(vertices_.size(), fills.size());
        for (size_t i = 0; i < limit; ++i) {
            vertices_[i].fill_color = fills[i];
            vertices_[i].stroke_color = stroke;
        }
    }

    void highlight_edge(int from, int to, bool highlight = true) {
        for (auto& edge : edges_) {
            // Check both directions for undirected graphs
            if ((edge.from == from && edge.to == to) ||
                (edge.from == to && edge.to == from)) {
                edge.highlighted = highlight;
                break;
            }
        }
    }
    
    void clear_highlights() {
        for (auto& vertex : vertices_) {
            vertex.highlighted = false;
        }
        
        for (auto& edge : edges_) {
            edge.highlighted = false;
        }
    }

    void clear_focus_highlights() override {
        clear_highlights();
    }

    std::optional<render::Bounds> anchor_bounds(
        const ElementAddress& address) const override {
        if (address.kind != ElementAddressKind::Index) {
            return std::nullopt;
        }
        for (const auto& vertex : vertices_) {
            if (vertex.id == address.first) {
                return render::Bounds::from_rect(
                    vertex.x - vertex.size.width / 2.0,
                    vertex.y - vertex.size.height / 2.0,
                    vertex.size.width,
                    vertex.size.height);
            }
        }
        return std::nullopt;
    }
    
    // Calculate dimensions based on vertex positions
    void calculate_dimensions() override {
        if (vertices_.empty()) {
            width_ = 400;  // Default width
            height_ = 400; // Default height
            return;
        }
        
        double min_x = std::numeric_limits<double>::max();
        double min_y = std::numeric_limits<double>::max();
        double max_x = std::numeric_limits<double>::lowest();
        double max_y = std::numeric_limits<double>::lowest();
        
        for (const auto& vertex : vertices_) {
            min_x = std::min(min_x, vertex.x - vertex.size.width / 2.0);
            min_y = std::min(min_y, vertex.y - vertex.size.height / 2.0);
            max_x = std::max(max_x, vertex.x + vertex.size.width / 2.0);
            max_y = std::max(max_y, vertex.y + vertex.size.height / 2.0);
        }

        width_ = max_x - min_x;
        height_ = max_y - min_y;
    }

    // Generate rendering instructions for the graph
    std::unique_ptr<render::Element> render() const override {
        return render_measured_graph(vertices_, edges_);
    }
    
private:
    void refresh_layout() {
        for (auto& vertex : vertices_) measure_vertex(vertex);
        if (strategy_ && !vertices_.empty()) {
            strategy_->layout_vertices(vertices_, edges_, get_adjacency_list());
        }
        calculate_dimensions();
    }

    std::vector<std::vector<int>> get_adjacency_list() const {
        std::vector<std::vector<int>> adj_list(vertices_.size());
        for (const auto& edge : edges_) {
            adj_list[edge.from].push_back(edge.to);
            adj_list[edge.to].push_back(edge.from);
        }
        return adj_list;
    }
};

// Graph widget implementation
class GraphWidget : public GraphWidgetBase {
public:
    GraphWidget(std::string id) : GraphWidgetBase(std::move(id)) {}
};

} // namespace internal

// Function to create a graph widget from an adjacency list
internal::GraphWidget* create_graph_widget(const std::string& id);

// Set the graph data from an adjacency list
void set_graph(const std::string& graph_id, const std::vector<std::vector<int>>& adj_list);

// Set graph with specific strategy
void set_tree(const std::string& graph_id, const std::vector<std::vector<int>>& adj_list, int root = 0);
void set_bfs_layered(const std::string& graph_id, const std::vector<std::vector<int>>& adj_list, int start = 0);
void set_bipartite(const std::string& graph_id, const std::vector<std::vector<int>>& adj_list);
void set_planar(const std::string& graph_id, const std::vector<std::vector<int>>& adj_list);

// Highlight operations
void highlight_vertex(const std::string& graph_id, int vertex_id, bool highlight = true);
void highlight_edge(const std::string& graph_id, int from, int to, bool highlight = true);
void clear_graph_highlights(const std::string& graph_id);

// Get widget dimensions
std::pair<double, double> graph_dimensions(const std::string& graph_id);

} // namespace edulcni 
