#include <cstdint>
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <span>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "edulcni/live/display_frame.hpp"
#include "edulcni/core/render.hpp"
#include "engine/app.h"
#include "engine/ui_stream.h"

#include "engine_bridge.hpp"
#include "frame_source.hpp"
#include "live_server.hpp"
#include "recording_source.hpp"

#ifdef __EMSCRIPTEN__
#include "engine/drivers.h"
#include "engine/input.h"
#include "engine/platform_emscripten.h"
#else
#include "engine/native_frame_export.h"
#include "engine/native_viewer_host.h"
#endif

namespace {

constexpr float kViewportWidth = 1280.0f;
constexpr float kViewportHeight = 800.0f;
#ifdef __EMSCRIPTEN__
// Engine forwards DOM key codes in the browser and SDL key codes natively.
constexpr int kKeyLeft = 37;
constexpr int kKeyRight = 39;
constexpr int kKeyHome = 36;
constexpr int kKeyEnd = 35;
#else
constexpr int kKeyLeft = 1073741904;
constexpr int kKeyRight = 1073741903;
constexpr int kKeyHome = 1073741898;
constexpr int kKeyEnd = 1073741901;
#endif

class ViewerApp final : public engine::IApp {
public:
    struct ExportBounds {
        double min_x = 0.0;
        double min_y = 0.0;
        double max_x = 0.0;
        double max_y = 0.0;
    };

    explicit ViewerApp(edulcni::viewer::FrameSource& source,
                       bool canvas_only = false,
                       bool no_labels = false)
        : source_(source), canvas_only_(canvas_only), no_labels_(no_labels) {}

    void select_export_frame(std::size_t index) {
        export_frame_ = index;
        selected_widget_.clear();
    }

    void set_export_bounds(ExportBounds bounds) {
        export_bounds_ = bounds;
    }

    void update(const engine::AppContext& context,
                std::span<const engine::InputEvent> events,
                engine::Frame& frame) override {
        const float viewport_width = context.viewport_width > 0
            ? static_cast<float>(context.viewport_width)
            : kViewportWidth;
        const float viewport_height = context.viewport_height > 0
            ? static_cast<float>(context.viewport_height)
            : kViewportHeight;
        layout_ = edulcni::viewer::calculate_viewer_layout(
            viewport_width, viewport_height);
        if (canvas_only_) {
            layout_.canvas = {0.0f, 0.0f, viewport_width, viewport_height};
        }

        const bool was_at_latest = frames_.empty() || current_ + 1 >= frames_.size();
        std::vector<edulcni::live::DisplayFrame> received;
        std::vector<edulcni::live::SourceDocument> sources;
        source_.poll(received, sources);
        for (auto& source : sources) {
            sources_[source.file] = split_lines(source.contents);
        }
        for (auto& received_frame : received) {
            frames_.push_back(std::move(received_frame));
        }
        if (!received.empty() && (follow_latest_ || was_at_latest)) {
            current_ = frames_.size() - 1;
            selected_widget_.clear();
        }
        if (export_frame_ && !frames_.empty()) {
            current_ = std::min(*export_frame_, frames_.size() - 1);
            follow_latest_ = false;
        }

        for (const auto& event : events) {
            if (event.kind == engine::InputKind::KeyDown) {
                handle_key(event.key_code, context.time_seconds);
            } else {
                handle_pointer(event);
            }
        }

        if (playing_ && current_ + 1 < frames_.size() &&
            context.time_seconds >= next_advance_) {
            ++current_;
            next_advance_ = context.time_seconds + 0.45;
            selected_widget_.clear();
        }

        engine::add_rect(frame.ui, layout_.canvas.x, layout_.canvas.y,
                         layout_.canvas.width, layout_.canvas.height,
                         {0.98f, 0.985f, 0.995f, 1.0f});
        if (!frames_.empty()) {
            const auto transform = current_transform();
            edulcni::viewer::append_display_frame(
                frames_[current_], layout_.canvas, transform, frame,
                !no_labels_);
            append_selection(frame, transform);
        } else {
            engine::add_text(frame.ui, "Waiting for visualization frames...",
                             layout_.canvas.x + layout_.canvas.width / 2.0f,
                             layout_.canvas.y + layout_.canvas.height / 2.0f,
                             22.0f,
                             {0.25f, 0.28f, 0.32f, 1.0f},
                             engine::UITextAlign::Center);
        }
        if (canvas_only_) {
            return;
        }
        append_canvas_mask(frame);
        append_source_panel(frame);
        append_footer(frame);
        append_tooltip(frame);
    }

private:
    struct PanelTarget {
        float x;
        float y;
        float width;
        float height;
        std::string widget_id;
    };

    static std::vector<std::string> split_lines(const std::string& source) {
        std::vector<std::string> lines;
        std::istringstream input(source);
        std::string line;
        while (std::getline(input, line)) {
            lines.push_back(std::move(line));
        }
        return lines;
    }

    static std::string shortened(std::string text, std::size_t width) {
        for (char& character : text) {
            if (character == '\t') {
                character = ' ';
            }
        }
        if (text.size() <= width) {
            return text;
        }
        return text.substr(0, width > 3 ? width - 3 : 0) + "...";
    }

    static std::string basename(const std::string& path) {
        const auto separator = path.find_last_of("/\\");
        return separator == std::string::npos
            ? path
            : path.substr(separator + 1);
    }

    void handle_key(int key_code, double now) {
        bool changed_frame = false;
        if (key_code == kKeyLeft && current_ > 0) {
            --current_;
            playing_ = false;
            follow_latest_ = false;
            changed_frame = true;
        } else if (key_code == kKeyRight && current_ + 1 < frames_.size()) {
            ++current_;
            follow_latest_ = current_ + 1 == frames_.size();
            changed_frame = true;
        } else if (key_code == kKeyHome && !frames_.empty()) {
            current_ = 0;
            playing_ = false;
            follow_latest_ = false;
            changed_frame = true;
        } else if (key_code == kKeyEnd && !frames_.empty()) {
            current_ = frames_.size() - 1;
            follow_latest_ = true;
            changed_frame = true;
        } else if (key_code == ' ') {
            playing_ = !playing_;
            follow_latest_ = false;
            next_advance_ = now;
        } else if (key_code == '0') {
            zoom_ = 1.0;
            pan_x_ = 0.0;
            pan_y_ = 0.0;
        }
        if (changed_frame) {
            selected_widget_.clear();
        }
    }

    void handle_pointer(const engine::InputEvent& event) {
        if (event.kind == engine::InputKind::PointerMove ||
            event.kind == engine::InputKind::PointerDown ||
            event.kind == engine::InputKind::PointerUp ||
            event.kind == engine::InputKind::Scroll) {
            pointer_x_ = event.x;
            pointer_y_ = event.y;
            pointer_known_ = true;
        }
        if (event.kind == engine::InputKind::PointerDown) {
            for (const auto& target : panel_targets_) {
                if (event.x >= target.x && event.x <= target.x + target.width &&
                    event.y >= target.y && event.y <= target.y + target.height) {
                    selected_widget_ = target.widget_id;
                    return;
                }
            }
            if (!frames_.empty() &&
                edulcni::viewer::contains(layout_.canvas, event.x, event.y)) {
                const auto transform = current_transform();
                selected_widget_.clear();
                for (auto iterator = frames_[current_].widgets.rbegin();
                     iterator != frames_[current_].widgets.rend(); ++iterator) {
                    if (edulcni::viewer::contains(
                            *iterator, transform, event.x, event.y)) {
                        selected_widget_ = iterator->id;
                        break;
                    }
                }
                dragging_ = true;
                active_pointer_ = event.pointer_id;
                last_pointer_x_ = event.x;
                last_pointer_y_ = event.y;
            }
        } else if (event.kind == engine::InputKind::PointerMove &&
                   dragging_ && event.pointer_id == active_pointer_) {
            pan_x_ += event.x - last_pointer_x_;
            pan_y_ += event.y - last_pointer_y_;
            last_pointer_x_ = event.x;
            last_pointer_y_ = event.y;
        } else if (event.kind == engine::InputKind::PointerUp &&
                   dragging_ && event.pointer_id == active_pointer_) {
            dragging_ = false;
        } else if (event.kind == engine::InputKind::Scroll &&
                   edulcni::viewer::contains(
                       source_code_viewport_, event.x, event.y)) {
            const long delta = std::lround(event.scroll_y * 3.0);
            const long first_line =
                static_cast<long>(source_first_line_) + delta;
            source_first_line_ = static_cast<std::size_t>(
                std::max(1L, first_line));
        } else if (event.kind == engine::InputKind::Scroll &&
                   !frames_.empty() &&
                   edulcni::viewer::contains(
                       layout_.canvas, event.x, event.y)) {
            const auto previous = current_transform();
            const double next_zoom = std::clamp(
                zoom_ * std::exp(event.scroll_y * 0.12), 0.25, 8.0);
            const double world_x = (event.x - previous.offset_x) / previous.scale;
            const double world_y = (event.y - previous.offset_y) / previous.scale;
            const auto next = edulcni::viewer::display_transform(
                frames_[current_], layout_.canvas,
                next_zoom, pan_x_, pan_y_);
            pan_x_ += event.x - (next.offset_x + world_x * next.scale);
            pan_y_ += event.y - (next.offset_y + world_y * next.scale);
            zoom_ = next_zoom;
        }
    }

    edulcni::viewer::DisplayTransform current_transform() const {
        if (export_bounds_) {
            auto framing_frame = frames_[current_];
            framing_frame.min_x = export_bounds_->min_x;
            framing_frame.min_y = export_bounds_->min_y;
            framing_frame.max_x = export_bounds_->max_x;
            framing_frame.max_y = export_bounds_->max_y;
            return edulcni::viewer::display_transform(
                framing_frame, layout_.canvas, zoom_, pan_x_, pan_y_);
        }
        return edulcni::viewer::display_transform(
            frames_[current_], layout_.canvas, zoom_, pan_x_, pan_y_);
    }

    void append_selection(
        engine::Frame& frame,
        const edulcni::viewer::DisplayTransform& transform) const {
        if (selected_widget_.empty()) {
            return;
        }
        for (const auto& widget : frames_[current_].widgets) {
            if (widget.id != selected_widget_) {
                continue;
            }
            const float left = static_cast<float>(
                transform.offset_x + widget.min_x * transform.scale);
            const float top = static_cast<float>(
                transform.offset_y + widget.min_y * transform.scale);
            const float width = static_cast<float>(
                (widget.max_x - widget.min_x) * transform.scale);
            const float height = static_cast<float>(
                (widget.max_y - widget.min_y) * transform.scale);
            engine::add_rect(frame.ui, left - 4.0f, top - 4.0f,
                             width + 8.0f, height + 8.0f,
                             {0.10f, 0.38f, 0.70f, 1.0f}, false, 2.0f);
            return;
        }
    }

    void append_canvas_mask(engine::Frame& frame) const {
        const engine::UIColor background{1.0f, 1.0f, 1.0f, 1.0f};
        engine::add_rect(frame.ui, 0.0f, 0.0f,
                         layout_.width, layout_.canvas.y, background);
        engine::add_rect(frame.ui, 0.0f, layout_.canvas.y,
                         layout_.canvas.x, layout_.canvas.height, background);
        engine::add_rect(
            frame.ui,
            layout_.canvas.x + layout_.canvas.width,
            layout_.canvas.y,
            layout_.source_panel.x -
                layout_.canvas.x - layout_.canvas.width,
            layout_.canvas.height,
            background);
        engine::add_rect(frame.ui, 0.0f,
                         layout_.canvas.y + layout_.canvas.height,
                         layout_.width,
                         layout_.height -
                             layout_.canvas.y - layout_.canvas.height,
                         background);
        engine::add_rect(frame.ui, layout_.canvas.x, layout_.canvas.y,
                         layout_.canvas.width, layout_.canvas.height,
                         {0.82f, 0.84f, 0.88f, 1.0f}, false, 1.0f);
    }

    void append_source_panel(engine::Frame& frame) {
        const engine::UIColor panel_background{0.955f, 0.965f, 0.98f, 1.0f};
        const engine::UIColor text{0.16f, 0.18f, 0.22f, 1.0f};
        const engine::UIColor muted{0.40f, 0.44f, 0.50f, 1.0f};
        const engine::UIColor accent{0.10f, 0.38f, 0.70f, 1.0f};
        const auto& panel = layout_.source_panel;
        source_code_viewport_ = {};
        engine::add_rect(frame.ui, panel.x, panel.y,
                         panel.width, panel.height, panel_background);
        engine::add_text(frame.ui, "Source", panel.x + 16.0f,
                         panel.y + 14.0f, 18.0f, text);

        panel_targets_.clear();
        if (frames_.empty()) {
            engine::add_text(frame.ui, "Waiting for source metadata...",
                             panel.x + 16.0f, panel.y + 48.0f,
                             14.0f, muted);
            return;
        }

        const auto& current = frames_[current_];
        std::vector<std::pair<std::string, std::string>> choices;
        choices.push_back({"", "Step"});
        for (const auto& widget : current.widgets) {
            choices.push_back({widget.id, widget.title});
        }
        constexpr float item_height = 22.0f;
        constexpr float item_gap = 8.0f;
        const std::size_t columns = panel.width >= 360.0f ? 2 : 1;
        const float item_width =
            (panel.width - 32.0f -
             static_cast<float>(columns - 1) * item_gap) /
            static_cast<float>(columns);
        const float choices_y = panel.y + 46.0f;
        const std::size_t maximum_rows = static_cast<std::size_t>(
            std::max(1.0f, std::floor((panel.height - 220.0f) / 27.0f)));
        const std::size_t visible_choices = std::min(
            choices.size(), maximum_rows * columns);
        const std::size_t item_characters = static_cast<std::size_t>(
            std::max(8.0f, std::floor((item_width - 16.0f) / 7.0f)));
        for (std::size_t index = 0; index < visible_choices; ++index) {
            const float x = panel.x + 16.0f +
                static_cast<float>(index % columns) * (item_width + item_gap);
            const float y = choices_y +
                static_cast<float>(index / columns) * (item_height + 5.0f);
            const bool selected = choices[index].first == selected_widget_;
            engine::add_rect(frame.ui, x, y, item_width, item_height,
                             selected
                                 ? engine::UIColor{0.82f, 0.89f, 0.97f, 1.0f}
                                 : engine::UIColor{1.0f, 1.0f, 1.0f, 1.0f});
            engine::add_text(
                             frame.ui,
                             shortened(choices[index].second, item_characters),
                             x + 8.0f, y + 4.0f, 12.0f,
                             selected ? accent : text);
            panel_targets_.push_back(
                {x, y, item_width, item_height, choices[index].first});
        }

        const auto row_count =
            (visible_choices + columns - 1) / columns;
        float excerpt_y = choices_y +
            static_cast<float>(row_count) * (item_height + 5.0f) + 12.0f;
        const edulcni::live::SourceLocation* location = &current.source;
        std::string selection_title = "Step";
        if (!selected_widget_.empty()) {
            for (const auto& widget : current.widgets) {
                if (widget.id == selected_widget_) {
                    location = &widget.source;
                    selection_title = widget.title;
                    break;
                }
            }
        }

        engine::add_text(frame.ui, selection_title,
                         panel.x + 16.0f, excerpt_y, 15.0f, text);
        excerpt_y += 22.0f;
        if (location->empty()) {
            engine::add_text(frame.ui, "No source location captured",
                             panel.x + 16.0f, excerpt_y, 13.0f, muted);
            return;
        }

        const std::size_t source_characters = static_cast<std::size_t>(
            std::max(8.0f, std::floor((panel.width - 68.0f) / 7.0f)));
        const std::string file_line = basename(location->file) + ":" +
            std::to_string(location->line);
        engine::add_text(frame.ui, shortened(file_line, source_characters),
                         panel.x + 16.0f, excerpt_y, 12.0f, accent);
        excerpt_y += 20.0f;
        if (!location->expression.empty()) {
            engine::add_text(
                             frame.ui,
                             shortened(location->expression, source_characters),
                             panel.x + 16.0f, excerpt_y, 11.0f, muted);
            excerpt_y += 20.0f;
        }

        const auto source_iterator = sources_.find(location->file);
        if (source_iterator == sources_.end() || source_iterator->second.empty()) {
            engine::add_text(frame.ui, "Source text unavailable",
                             panel.x + 16.0f, excerpt_y + 8.0f,
                             13.0f, muted);
            return;
        }

        const auto& lines = source_iterator->second;
        const std::size_t active_line = std::max<std::size_t>(
            1, std::min<std::size_t>(location->line, lines.size()));
        const float code_height =
            panel.y + panel.height - excerpt_y;
        if (code_height < 19.0f) {
            return;
        }
        const std::size_t visible_line_count = static_cast<std::size_t>(
            std::floor(code_height / 19.0f));
        const std::size_t maximum_first_line =
            lines.size() > visible_line_count
                ? lines.size() - visible_line_count + 1
                : 1;
        const std::string source_context =
            std::to_string(current_) + "\n" + selected_widget_ + "\n" +
            location->file + "\n" + std::to_string(location->line);
        if (source_context != source_context_) {
            source_context_ = source_context;
            const std::size_t lines_before = visible_line_count / 2;
            source_first_line_ =
                active_line > lines_before ? active_line - lines_before : 1;
        }
        source_first_line_ = std::clamp(
            source_first_line_, std::size_t{1}, maximum_first_line);
        const std::size_t last_line = std::min(
            lines.size(), source_first_line_ + visible_line_count - 1);
        source_code_viewport_ = {
            panel.x + 10.0f,
            excerpt_y - 2.0f,
            panel.width - 20.0f,
            static_cast<float>(last_line - source_first_line_ + 1) * 19.0f};
        for (std::size_t line = source_first_line_;
             line <= last_line; ++line) {
            const bool active = line == active_line;
            if (active) {
                engine::add_rect(
                    frame.ui, panel.x + 10.0f, excerpt_y - 2.0f,
                    panel.width - 20.0f, 19.0f,
                    {0.82f, 0.89f, 0.97f, 1.0f});
            }
            engine::add_text(
                frame.ui,
                std::to_string(line),
                panel.x + 42.0f,
                excerpt_y,
                11.0f,
                active ? accent : muted,
                engine::UITextAlign::Right);
            engine::add_text(
                frame.ui,
                shortened(lines[line - 1], source_characters),
                panel.x + 52.0f,
                excerpt_y,
                11.0f,
                text);
            excerpt_y += 19.0f;
        }
    }

    void append_footer(engine::Frame& frame) const {
        const engine::UIColor muted{0.28f, 0.31f, 0.36f, 1.0f};
        const engine::UIColor accent{0.10f, 0.38f, 0.70f, 1.0f};
        std::string position = frames_.empty()
            ? "0 / 0"
            : std::to_string(current_ + 1) + " / " + std::to_string(frames_.size());
        std::string label;
        if (!frames_.empty()) {
            label = frames_[current_].label;
        }
        engine::add_line(frame.ui, 24.0f, layout_.footer_line_y,
                         layout_.width - 24.0f, layout_.footer_line_y,
                         {0.78f, 0.80f, 0.84f, 1.0f});
        engine::add_text(frame.ui,
                         "Left/Right: step   Space: play   Drag: pan   Wheel: zoom/code scroll   0: fit",
                         32.0f, layout_.footer_controls_y, 14.0f, muted);
        engine::add_text(frame.ui, position, layout_.width - 32.0f,
                         layout_.footer_controls_y, 15.0f, accent,
                         engine::UITextAlign::Right);
        if (!label.empty()) {
            engine::add_text(
                             frame.ui, label,
                             layout_.canvas.x + layout_.canvas.width / 2.0f,
                             layout_.footer_label_y, 16.0f,
                             muted, engine::UITextAlign::Center);
        }
    }

    void append_tooltip(engine::Frame& frame) const {
        if (!pointer_known_ || frames_.empty() || dragging_) {
            return;
        }
        const auto* region = edulcni::viewer::interaction_region_at(
            frames_[current_], layout_.canvas, current_transform(),
            pointer_x_, pointer_y_);
        if (region == nullptr) {
            return;
        }

        constexpr float font_size = 13.0f;
        constexpr float horizontal_padding = 10.0f;
        constexpr float vertical_padding = 7.0f;
        constexpr float screen_margin = 8.0f;
        constexpr float pointer_gap = 12.0f;
        constexpr float estimated_character_width = 7.2f;
        const float maximum_width = std::max(
            1.0f, std::min(420.0f, layout_.width - 2.0f * screen_margin));
        const std::size_t maximum_characters = static_cast<std::size_t>(
            std::max(1.0f, std::floor(
                (maximum_width - 2.0f * horizontal_padding) /
                estimated_character_width)));
        const std::string text = shortened(
            region->tooltip, maximum_characters);
        const float width = std::min(
            maximum_width,
            static_cast<float>(text.size()) * estimated_character_width +
                2.0f * horizontal_padding);
        const float height = font_size + 2.0f * vertical_padding;
        float x = static_cast<float>(pointer_x_) + pointer_gap;
        float y = static_cast<float>(pointer_y_) - height - pointer_gap;
        if (y < screen_margin) {
            y = static_cast<float>(pointer_y_) + pointer_gap;
        }
        x = std::clamp(
            x, screen_margin,
            std::max(screen_margin, layout_.width - screen_margin - width));
        y = std::clamp(
            y, screen_margin,
            std::max(screen_margin, layout_.height - screen_margin - height));

        engine::add_rect(frame.ui, x, y, width, height,
                         {0.10f, 0.12f, 0.16f, 0.96f});
        engine::add_rect(frame.ui, x, y, width, height,
                         {0.40f, 0.45f, 0.54f, 1.0f}, false, 1.0f);
        engine::add_text(frame.ui, text, x + horizontal_padding,
                         y + vertical_padding, font_size,
                         {0.98f, 0.985f, 0.995f, 1.0f});
    }

    edulcni::viewer::FrameSource& source_;
    edulcni::viewer::ViewerLayout layout_ =
        edulcni::viewer::calculate_viewer_layout(
            kViewportWidth, kViewportHeight);
    edulcni::viewer::DisplayViewport source_code_viewport_;
    std::vector<edulcni::live::DisplayFrame> frames_;
    std::unordered_map<std::string, std::vector<std::string>> sources_;
    std::vector<PanelTarget> panel_targets_;
    std::string selected_widget_;
    std::size_t current_ = 0;
    double next_advance_ = 0.0;
    double zoom_ = 1.0;
    double pan_x_ = 0.0;
    double pan_y_ = 0.0;
    double last_pointer_x_ = 0.0;
    double last_pointer_y_ = 0.0;
    double pointer_x_ = 0.0;
    double pointer_y_ = 0.0;
    std::size_t source_first_line_ = 1;
    std::string source_context_;
    int active_pointer_ = 0;
    bool playing_ = false;
    bool follow_latest_ = true;
    bool dragging_ = false;
    bool pointer_known_ = false;
    bool canvas_only_ = false;
    bool no_labels_ = false;
    std::optional<std::size_t> export_frame_;
    std::optional<ExportBounds> export_bounds_;
};

struct Options {
    std::string listen_address = "127.0.0.1";
    std::uint16_t port = 0;
    std::string token;
    std::string recording;
    std::string export_path;
    std::string frames_dir;
    std::optional<std::pair<std::size_t, std::size_t>> range;
    int frame_duration = 450;
    int hold_last = 0;
    int width = static_cast<int>(kViewportWidth);
    int height = static_cast<int>(kViewportHeight);
    std::optional<int> padding;
    bool canvas_only = false;
    bool no_labels = false;
};

bool parse_positive_int(const char* text, int& result, bool allow_zero = false) {
    char* end = nullptr;
    const long value = std::strtol(text, &end, 10);
    const long minimum = allow_zero ? 0 : 1;
    if (end == text || *end != '\0' || value < minimum ||
        value > 1000000) {
        return false;
    }
    result = static_cast<int>(value);
    return true;
}

bool parse_range(const char* text,
                 std::pair<std::size_t, std::size_t>& range) {
    const std::string value = text;
    const auto separator = value.find(':');
    if (separator == std::string::npos ||
        value.find(':', separator + 1) != std::string::npos) {
        return false;
    }
    int first = 0;
    int last = 0;
    if (!parse_positive_int(value.substr(0, separator).c_str(), first) ||
        !parse_positive_int(value.substr(separator + 1).c_str(), last) ||
        first > last) {
        return false;
    }
    range = {static_cast<std::size_t>(first - 1),
             static_cast<std::size_t>(last - 1)};
    return true;
}

bool parse_port(const char* text, std::uint16_t& port) {
    char* end = nullptr;
    const long value = std::strtol(text, &end, 10);
    if (end == text || *end != '\0' || value < 0 || value > 65535) {
        return false;
    }
    port = static_cast<std::uint16_t>(value);
    return true;
}

bool parse_options(int argc, char** argv, Options& options) {
    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        if (argument == "--listen" && index + 1 < argc) {
            options.listen_address = argv[++index];
        } else if (argument == "--port" && index + 1 < argc) {
            if (!parse_port(argv[++index], options.port)) {
                return false;
            }
        } else if (argument == "--token" && index + 1 < argc) {
            options.token = argv[++index];
        } else if (argument == "--recording" && index + 1 < argc) {
            options.recording = argv[++index];
        } else if (argument == "--export" && index + 1 < argc) {
            options.export_path = argv[++index];
        } else if (argument == "--frames-dir" && index + 1 < argc) {
            options.frames_dir = argv[++index];
        } else if (argument == "--canvas-only") {
            options.canvas_only = true;
        } else if (argument == "--no-labels") {
            options.no_labels = true;
        } else if (argument == "--frame-duration" && index + 1 < argc) {
            if (!parse_positive_int(argv[++index], options.frame_duration)) {
                return false;
            }
        } else if (argument == "--hold-last" && index + 1 < argc) {
            if (!parse_positive_int(argv[++index], options.hold_last, true)) {
                return false;
            }
        } else if (argument == "--width" && index + 1 < argc) {
            if (!parse_positive_int(argv[++index], options.width)) {
                return false;
            }
        } else if (argument == "--height" && index + 1 < argc) {
            if (!parse_positive_int(argv[++index], options.height)) {
                return false;
            }
        } else if (argument == "--padding" && index + 1 < argc) {
            int padding = 0;
            if (!parse_positive_int(argv[++index], padding, true)) {
                return false;
            }
            options.padding = padding;
        } else if (argument == "--range" && index + 1 < argc) {
            std::pair<std::size_t, std::size_t> range;
            if (!parse_range(argv[++index], range)) {
                return false;
            }
            options.range = range;
        } else if (argument == "--help") {
            std::cout
                << "Usage: edulcni-viewer "
                << "[--recording FILE | --listen ADDRESS --port PORT --token TOKEN]\n"
                << "       edulcni-viewer --recording FILE "
                << "[--frames-dir DIR | --export FILE.gif|FILE.mp4]\n"
                << "         [--canvas-only] [--no-labels] "
                << "[--frame-duration MS] "
                << "[--hold-last MS]\n"
                << "         [--width PX] [--height PX] [--padding PX] "
                << "[--range FIRST:LAST]\n";
            std::exit(0);
        } else {
            return false;
        }
    }
    const bool exporting = !options.export_path.empty() ||
        !options.frames_dir.empty();
    if (!options.export_path.empty() && !options.frames_dir.empty()) {
        return false;
    }
    if (exporting && options.recording.empty()) {
        return false;
    }
    if (options.padding && !options.canvas_only) {
        return false;
    }
    return !options.recording.empty() || !options.token.empty();
}

#ifndef __EMSCRIPTEN__
std::string shell_quote(const std::string& value) {
    std::string quoted = "'";
    for (const char character : value) {
        if (character == '\'') {
            quoted += "'\\''";
        } else {
            quoted += character;
        }
    }
    quoted += '\'';
    return quoted;
}

std::string lowercase_extension(const std::filesystem::path& path) {
    std::string extension = path.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char character) {
                       return static_cast<char>(std::tolower(character));
                   });
    return extension;
}

bool encode_animation(const Options& options,
                      const std::filesystem::path& frames_directory,
                      std::string& error) {
    const std::filesystem::path output = options.export_path;
    const std::string extension = lowercase_extension(output);
    if (extension != ".gif" && extension != ".mp4") {
        error = "--export requires a .gif or .mp4 output path";
        return false;
    }
    if (std::filesystem::exists(output)) {
        error = "refusing to overwrite existing file " + output.string();
        return false;
    }
    if (output.has_parent_path()) {
        std::error_code filesystem_error;
        std::filesystem::create_directories(output.parent_path(),
                                             filesystem_error);
        if (filesystem_error) {
            error = "could not create export directory " +
                output.parent_path().string();
            return false;
        }
    }

    const std::string input =
        (frames_directory / "frame-%06d.png").string();
    const std::string duration = std::to_string(options.frame_duration);
    const std::string hold =
        std::to_string(static_cast<double>(options.hold_last) / 1000.0);
    std::string command = "ffmpeg -hide_banner -loglevel error -framerate 1000/" +
        duration + " -i " + shell_quote(input) + " ";
    if (extension == ".gif") {
        command += "-filter_complex " + shell_quote(
            "tpad=stop_mode=clone:stop_duration=" + hold +
            ",split[original][palette_input];[palette_input]palettegen[palette];"
            "[original][palette]paletteuse") + " ";
    } else {
        command += "-vf " + shell_quote(
            "tpad=stop_mode=clone:stop_duration=" + hold +
            ",format=yuv420p") + " -c:v libx264 ";
    }
    command += shell_quote(output.string());
    if (std::system(command.c_str()) != 0) {
        error = "FFmpeg failed; ensure ffmpeg is installed and the output "
            "format is supported";
        return false;
    }
    return true;
}

bool export_recording(edulcni::viewer::RecordingSource& recording,
                      const Options& options, std::string& error) {
    const std::size_t frame_count = recording.frame_count();
    const std::size_t first = options.range ? options.range->first : 0;
    const std::size_t last = options.range
        ? options.range->second
        : frame_count - 1;
    if (first >= frame_count || last >= frame_count) {
        error = "--range exceeds recording frame count (" +
            std::to_string(frame_count) + ")";
        return false;
    }

    int export_width = options.width;
    int export_height = options.height;
    std::optional<ViewerApp::ExportBounds> export_bounds;
    if (options.padding) {
        const auto& frames = recording.frames();
        ViewerApp::ExportBounds bounds;
        bool has_bounds = false;
        for (std::size_t index = first; index <= last; ++index) {
            if (!options.no_labels) {
                const auto& frame = frames[index];
                if (!has_bounds) {
                    bounds = {frame.min_x, frame.min_y,
                              frame.max_x, frame.max_y};
                    has_bounds = true;
                } else {
                    bounds.min_x = std::min(bounds.min_x, frame.min_x);
                    bounds.min_y = std::min(bounds.min_y, frame.min_y);
                    bounds.max_x = std::max(bounds.max_x, frame.max_x);
                    bounds.max_y = std::max(bounds.max_y, frame.max_y);
                }
                continue;
            }
            for (const auto& primitive : frames[index].primitives) {
                if (primitive.kind == edulcni::live::PrimitiveKind::Text) {
                    continue;
                }
                const auto primitive_bounds =
                    edulcni::render::primitive_bounds(primitive);
                if (!has_bounds) {
                    bounds = {
                        primitive_bounds.min_x,
                        primitive_bounds.min_y,
                        primitive_bounds.max_x,
                        primitive_bounds.max_y};
                    has_bounds = true;
                } else {
                    bounds.min_x = std::min(
                        bounds.min_x, primitive_bounds.min_x);
                    bounds.min_y = std::min(
                        bounds.min_y, primitive_bounds.min_y);
                    bounds.max_x = std::max(
                        bounds.max_x, primitive_bounds.max_x);
                    bounds.max_y = std::max(
                        bounds.max_y, primitive_bounds.max_y);
                }
            }
        }
        if (!has_bounds) {
            error = "selected frames contain no visible primitives";
            return false;
        }
        const double content_width = std::max(1.0, bounds.max_x - bounds.min_x);
        const double content_height = std::max(1.0, bounds.max_y - bounds.min_y);
        const double padded_width = content_width + 2.0 * *options.padding;
        const double padded_height = content_height + 2.0 * *options.padding;
        if (padded_width > 1000000.0 || padded_height > 1000000.0) {
            error = "cropped export dimensions exceed the supported limit";
            return false;
        }
        export_width = static_cast<int>(std::ceil(padded_width));
        export_height = static_cast<int>(std::ceil(padded_height));
        export_bounds = bounds;
    }

    const bool temporary = options.frames_dir.empty();
    std::filesystem::path frames_directory;
    if (temporary) {
        const auto stamp = std::chrono::steady_clock::now()
            .time_since_epoch().count();
        frames_directory = std::filesystem::temp_directory_path() /
            ("edulcni-export-" + std::to_string(stamp));
    } else {
        frames_directory = options.frames_dir;
    }
    std::error_code filesystem_error;
    std::filesystem::create_directories(frames_directory, filesystem_error);
    if (filesystem_error) {
        error = "could not create frames directory " +
            frames_directory.string();
        return false;
    }

    ViewerApp app(recording, options.canvas_only, options.no_labels);
    if (export_bounds) {
        app.set_export_bounds(*export_bounds);
    }
    engine::AppContext context;
    context.viewport_width = export_width;
    context.viewport_height = export_height;
    engine::PlatformConfig platform_config;
    platform_config.width = export_width;
    platform_config.height = export_height;
    platform_config.title = "Edulcni export";
    bool success = true;
    for (std::size_t source_index = first, output_index = 1;
         source_index <= last; ++source_index, ++output_index) {
        std::ostringstream filename;
        filename << "frame-" << std::setw(6) << std::setfill('0')
                 << output_index << ".png";
        const auto output = frames_directory / filename.str();
        if (!temporary && std::filesystem::exists(output)) {
            error = "refusing to overwrite existing frame " + output.string();
            success = false;
            break;
        }
        app.select_export_frame(source_index);
        engine::Frame frame;
        app.update(context, {}, frame);
        if (!engine::write_frame_png(frame, platform_config,
                                     output.string(), error)) {
            success = false;
            break;
        }
        std::cout << "Exported " << output.string() << '\n';
    }
    if (success && !options.export_path.empty()) {
        success = encode_animation(options, frames_directory, error);
        if (success) {
            std::cout << "Exported " << options.export_path << '\n';
        }
    }
    if (temporary) {
        std::filesystem::remove_all(frames_directory, filesystem_error);
    }
    return success;
}
#endif

} // namespace

int main(int argc, char** argv) {
    Options options;
    if (!parse_options(argc, argv, options)) {
        std::cerr << "Invalid arguments. Run edulcni-viewer --help.\n";
        return 2;
    }

    std::unique_ptr<edulcni::viewer::FrameSource> source;
    std::string error;
    if (!options.recording.empty()) {
        auto recording = std::make_unique<edulcni::viewer::RecordingSource>();
        if (!recording->load(options.recording, error)) {
            std::cerr << "edulcni-viewer: " << error << '\n';
            return 1;
        }
#ifndef __EMSCRIPTEN__
        if (!options.export_path.empty() || !options.frames_dir.empty()) {
            if (!export_recording(*recording, options, error)) {
                std::cerr << "edulcni-viewer: " << error << '\n';
                return 1;
            }
            return 0;
        }
#endif
        source = std::move(recording);
    } else {
#ifdef __EMSCRIPTEN__
        std::cerr << "edulcni-viewer: web builds require --recording\n";
        return 2;
#else
        auto server = std::make_unique<edulcni::viewer::LiveServer>();
        if (!server->listen(options.listen_address, options.port,
                            std::move(options.token), error)) {
            std::cerr << "edulcni-viewer: " << error << '\n';
            return 1;
        }
        std::cout << "EDULCNI_READY " << server->port() << std::endl;
        source = std::move(server);
#endif
    }

    ViewerApp app(*source);
    engine::PlatformConfig config;
    config.width = static_cast<int>(kViewportWidth);
    config.height = static_cast<int>(kViewportHeight);
    config.title = "Edulcni";
    config.resizable = true;
    config.maximized = true;
#ifdef __EMSCRIPTEN__
    config.renderer = engine::RendererKind::Canvas2D;
    engine::EmscriptenPlatform platform;
    engine::InputQueue input;
    platform.init(config, input);
    auto renderer = platform.create_renderer(config);
    renderer->set_view_size(config.width, config.height);
    renderer->set_clear_color({0.95f, 0.96f, 0.98f, 1.0f});
    engine::RealtimeDriver driver(app, *renderer);
    driver.run_main_loop(platform, input);
    return 0;
#else
    config.renderer = engine::RendererKind::WebGL;
    engine::NativeViewerHost host(config);
    return host.run(app);
#endif
}
