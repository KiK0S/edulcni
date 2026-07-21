#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "edulcni/live/display_frame.hpp"
#include "engine/app.h"
#include "engine/native_viewer_host.h"
#include "engine/ui_stream.h"

#include "engine_bridge.hpp"
#include "live_server.hpp"

namespace {

constexpr float kViewportWidth = 1280.0f;
constexpr float kViewportHeight = 800.0f;
constexpr int kKeyLeft = 1073741904;
constexpr int kKeyRight = 1073741903;
constexpr int kKeyHome = 1073741898;
constexpr int kKeyEnd = 1073741901;

class ViewerApp final : public engine::IApp {
public:
    explicit ViewerApp(edulcni::viewer::LiveServer& server) : server_(server) {}

    void update(const engine::AppContext& context,
                std::span<const engine::InputEvent> events,
                engine::Frame& frame) override {
        const bool was_at_latest = frames_.empty() || current_ + 1 >= frames_.size();
        std::vector<edulcni::live::DisplayFrame> received;
        server_.poll(received);
        for (auto& received_frame : received) {
            frames_.push_back(std::move(received_frame));
        }
        if (!received.empty() && (follow_latest_ || was_at_latest)) {
            current_ = frames_.size() - 1;
        }

        for (const auto& event : events) {
            if (event.kind != engine::InputKind::KeyDown) {
                continue;
            }
            if (event.key_code == kKeyLeft && current_ > 0) {
                --current_;
                playing_ = false;
                follow_latest_ = false;
            } else if (event.key_code == kKeyRight && current_ + 1 < frames_.size()) {
                ++current_;
                follow_latest_ = current_ + 1 == frames_.size();
            } else if (event.key_code == kKeyHome && !frames_.empty()) {
                current_ = 0;
                playing_ = false;
                follow_latest_ = false;
            } else if (event.key_code == kKeyEnd && !frames_.empty()) {
                current_ = frames_.size() - 1;
                follow_latest_ = true;
            } else if (event.key_code == ' ') {
                playing_ = !playing_;
                follow_latest_ = false;
                next_advance_ = context.time_seconds;
            }
        }

        if (playing_ && current_ + 1 < frames_.size() &&
            context.time_seconds >= next_advance_) {
            ++current_;
            next_advance_ = context.time_seconds + 0.45;
        }

        if (!frames_.empty()) {
            edulcni::viewer::append_display_frame(
                frames_[current_], kViewportWidth, kViewportHeight, frame);
        } else {
            engine::add_text(frame.ui, "Waiting for visualization frames...",
                             kViewportWidth / 2.0f, kViewportHeight / 2.0f, 22.0f,
                             {0.25f, 0.28f, 0.32f, 1.0f},
                             engine::UITextAlign::Center);
        }
        append_footer(frame);
    }

private:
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
        engine::add_line(frame.ui, 24.0f, 744.0f, 1256.0f, 744.0f,
                         {0.78f, 0.80f, 0.84f, 1.0f});
        engine::add_text(frame.ui,
                         "Left/Right: step   Space: play/pause   Home/End: first/latest",
                         32.0f, 772.0f, 15.0f, muted);
        engine::add_text(frame.ui, position, 1248.0f, 772.0f, 15.0f, accent,
                         engine::UITextAlign::Right);
        engine::add_text(frame.ui, server_.status(), 32.0f, 792.0f, 13.0f, muted);
        if (!label.empty()) {
            engine::add_text(frame.ui, label, kViewportWidth / 2.0f, 728.0f, 16.0f,
                             muted, engine::UITextAlign::Center);
        }
    }

    edulcni::viewer::LiveServer& server_;
    std::vector<edulcni::live::DisplayFrame> frames_;
    std::size_t current_ = 0;
    double next_advance_ = 0.0;
    bool playing_ = false;
    bool follow_latest_ = true;
};

struct Options {
    std::string listen_address = "127.0.0.1";
    std::uint16_t port = 0;
    std::string token;
};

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
        } else if (argument == "--help") {
            std::cout << "Usage: edulcni-viewer --listen 127.0.0.1 --port 0 --token TOKEN\n";
            std::exit(0);
        } else {
            return false;
        }
    }
    return !options.token.empty();
}

} // namespace

int main(int argc, char** argv) {
    Options options;
    if (!parse_options(argc, argv, options)) {
        std::cerr << "Invalid arguments. Run edulcni-viewer --help.\n";
        return 2;
    }

    edulcni::viewer::LiveServer server;
    std::string error;
    if (!server.listen(options.listen_address, options.port,
                       std::move(options.token), error)) {
        std::cerr << "edulcni-viewer: " << error << '\n';
        return 1;
    }

    std::cout << "EDULCNI_READY " << server.port() << std::endl;

    ViewerApp app(server);
    engine::PlatformConfig config;
    config.width = static_cast<int>(kViewportWidth);
    config.height = static_cast<int>(kViewportHeight);
    config.title = "Edulcni";
    config.renderer = engine::RendererKind::WebGL;
    engine::NativeViewerHost host(config);
    return host.run(app);
}
