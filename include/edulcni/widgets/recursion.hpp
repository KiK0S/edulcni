#pragma once

#include "edulcni/widgets/array.hpp"
#include "edulcni/widgets/label.hpp"
#include "edulcni/widgets/compare_h.hpp"
#include "edulcni/widgets/binary_mask.hpp"
#include "edulcni/core/measurement.hpp"
#include "edulcni/utils/stack.hpp"
#include <functional>
#include <map>

namespace edulcni {


DEFINE_WIDGET_TYPE(Recursion)

// Recursion widget stack visualization modes
enum class RecursionStackMode {
    FullTree,
    CurrentStack
};

namespace internal {

class RecursionWidget : public Widget {
    std::unique_ptr<Stack<std::string>> stack_;

    static constexpr double FRAME_WIDTH = 200;
    static constexpr double FRAME_HEIGHT = 60;
    static constexpr double FRAME_PADDING = 10;
    static constexpr double SIBLING_SPACING = 20;

    struct FrameLayout {
        int parent = -1;
        int depth = 0;
        std::string text;
        double x = 0.0;
        double y = 0.0;
        render::Size size;
        double subtree_width = 0.0;
    };

    std::vector<FrameLayout> build_layout() const {
        const auto snapshot = stack_->get_snapshot();
        std::vector<FrameLayout> frames;
        frames.reserve(snapshot.size());
        std::vector<int> active_path;
        render::LabeledBoxStyle style;
        style.minimum_size = {FRAME_WIDTH, FRAME_HEIGHT};

        for (const auto& [depth, text] : snapshot) {
            FrameLayout frame;
            frame.depth = std::max(0, depth);
            frame.text = text;
            frame.size = render::layout_labeled_box({text}, style).size;
            if (frame.depth > 0 &&
                static_cast<std::size_t>(frame.depth - 1) < active_path.size()) {
                frame.parent = active_path[frame.depth - 1];
            }
            frames.push_back(std::move(frame));
            active_path.resize(static_cast<std::size_t>(frame.depth + 1));
            active_path[frame.depth] = static_cast<int>(frames.size() - 1);
        }

        std::vector<std::vector<int>> children(frames.size());
        std::vector<int> roots;
        for (std::size_t i = 0; i < frames.size(); ++i) {
            if (frames[i].parent >= 0) {
                children[frames[i].parent].push_back(static_cast<int>(i));
            } else {
                roots.push_back(static_cast<int>(i));
            }
        }

        std::function<double(int)> measure_subtree = [&](int index) {
            double children_width = 0.0;
            for (int child : children[index]) {
                if (children_width > 0.0) children_width += SIBLING_SPACING;
                children_width += measure_subtree(child);
            }
            frames[index].subtree_width = std::max(
                frames[index].size.width, children_width);
            return frames[index].subtree_width;
        };
        for (int root : roots) measure_subtree(root);

        std::map<int, double> level_heights;
        for (const auto& frame : frames) {
            level_heights[frame.depth] = std::max(
                level_heights[frame.depth], frame.size.height);
        }
        std::map<int, double> level_y;
        double y = 0.0;
        for (const auto& [depth, height] : level_heights) {
            level_y[depth] = y;
            y += height + FRAME_PADDING;
        }

        std::function<void(int, double)> place_subtree = [&](int index, double left) {
            auto& frame = frames[index];
            frame.x = left + (frame.subtree_width - frame.size.width) / 2.0;
            frame.y = level_y[frame.depth];
            double children_width = 0.0;
            for (int child : children[index]) {
                if (children_width > 0.0) children_width += SIBLING_SPACING;
                children_width += frames[child].subtree_width;
            }
            double child_left = left + (frame.subtree_width - children_width) / 2.0;
            for (int child : children[index]) {
                place_subtree(child, child_left);
                child_left += frames[child].subtree_width + SIBLING_SPACING;
            }
        };
        double left = 0.0;
        for (int root : roots) {
            place_subtree(root, left);
            left += frames[root].subtree_width + SIBLING_SPACING;
        }
        return frames;
    }


    void calculate_dimensions() override {
        const auto frames = build_layout();
        if (frames.empty()) {
            render::LabeledBoxStyle style;
            style.minimum_size = {FRAME_WIDTH, FRAME_HEIGHT};
            const auto empty = render::layout_labeled_box(
                {"Empty Recursion Stack"}, style);
            width_ = empty.size.width;
            height_ = empty.size.height;
            return;
        }
        width_ = 0.0;
        height_ = 0.0;
        for (const auto& frame : frames) {
            width_ = std::max(width_, frame.x + frame.size.width);
            height_ = std::max(height_, frame.y + frame.size.height);
        }
    }

    std::unique_ptr<render::Element> render() const override {
        auto group = std::make_unique<render::Group>();
        
        render::LabeledBoxStyle style;
        style.minimum_size = {FRAME_WIDTH, FRAME_HEIGHT};
        auto frames = build_layout();
        if (frames.empty()) {
            const auto layout = render::layout_labeled_box(
                {"Empty Recursion Stack"}, style);
            group->add(std::make_unique<render::Rectangle>(
                0, 0, layout.size.width, layout.size.height,
                render::Color::White(), render::Color::Black(), 1.0
            ));
            group->add(std::make_unique<render::Text>(
                layout.size.width / 2, layout.line_y.front(),
                "Empty Recursion Stack", style.text_style, render::Color::Gray()
            ));
            return group;
        }

        for (const auto& frame : frames) {
            if (frame.parent < 0) continue;
            const auto& parent = frames[frame.parent];
            group->add(std::make_unique<render::Line>(
                parent.x + parent.size.width / 2.0,
                parent.y + parent.size.height,
                frame.x + frame.size.width / 2.0, frame.y,
                render::Color::Black(), 2.0));
        }

        for (std::size_t i = 0; i < frames.size(); ++i) {
            const auto& frame = frames[i];
            render::Color bgColor = (i + 1 == frames.size()) ?
                render::Color::Highlight() : render::Color::White();
            group->add(std::make_unique<render::Rectangle>(
                frame.x, frame.y, frame.size.width, frame.size.height,
                bgColor, render::Color::Black(), 1.0
            ));
            const auto text_layout = render::layout_labeled_box({frame.text}, style);
            group->add(std::make_unique<render::Text>(
                frame.x + frame.size.width / 2,
                frame.y + text_layout.line_y.front(), frame.text,
                style.text_style, render::Color::Black()
            ));
        }

        return group;
    }
public:

    RecursionWidget(std::string id, RecursionStackMode mode) : Widget(std::move(id)) {
        if (mode == RecursionStackMode::FullTree) {
            stack_ = std::make_unique<PersistentStack<std::string>>();
        } else {
            stack_ = std::make_unique<BasicStack<std::string>>();
        }
    }
    void push(const std::string& info) {
        stack_->push(info);
        calculate_dimensions();
    }

    void pop() {
        stack_->pop();
        calculate_dimensions();
    }
    
    void clear() {
        stack_->clear();
        calculate_dimensions();
    }
};

}

RecursionIDType create_recursion_widget(const std::string& id, RecursionStackMode mode = RecursionStackMode::FullTree);

void recursion_push(const RecursionIDType& id, const std::string& info = "");
void recursion_pop(const RecursionIDType& id);
void recursion_clear(const RecursionIDType& id);

#define RECURSION_STACK_FRAME(label, ...) \
    edulcni::recursion_push(label, ##__VA_ARGS__); \
    edulcni::step(); \
    auto _recursion_stack_defer = [&](){ \
        edulcni::recursion_pop(label); \
        edulcni::step(); \
    }; \
    struct _RecursionStackDefer { \
        decltype(_recursion_stack_defer)& f; \
        ~_RecursionStackDefer() { f(); } \
    } _recursion_stack_defer_guard{_recursion_stack_defer};

}
