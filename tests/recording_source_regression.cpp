#include <cassert>
#include <filesystem>
#include <fstream>
#include <string>

#include "edulcni/live/protocol.hpp"
#include "recording_source.hpp"

namespace {

void append(
    std::ofstream& output,
    const std::vector<std::uint8_t>& payload) {
    const auto packet = edulcni::live::frame_packet(payload);
    output.write(
        reinterpret_cast<const char*>(packet.data()),
        static_cast<std::streamsize>(packet.size()));
}

} // namespace

int main() {
    const auto path =
        std::filesystem::temp_directory_path() /
        "edulcni-recording-source-regression.edulcni";
    edulcni::live::DisplayFrame frame;
    frame.label = "recorded";
    frame.max_x = 100.0;
    frame.max_y = 80.0;
    frame.source = {"example.cpp", 12, "step"};

    {
        std::ofstream output(path, std::ios::binary | std::ios::trunc);
        append(output, edulcni::live::encode_source(
            {"example.cpp", "int main() {}\n"}));
        append(output, edulcni::live::encode_frame(frame));
        append(output, edulcni::live::encode_complete());
    }

    edulcni::viewer::RecordingSource source;
    std::string error;
    assert(source.load(path.string(), error));
    std::vector<edulcni::live::DisplayFrame> frames;
    std::vector<edulcni::live::SourceDocument> sources;
    source.poll(frames, sources);
    assert(frames.size() == 1);
    assert(frames.front().label == "recorded");
    assert(sources.size() == 1);
    assert(sources.front().file == "example.cpp");
    frames.clear();
    sources.clear();
    source.poll(frames, sources);
    assert(frames.empty());
    assert(sources.empty());
    std::filesystem::remove(path);
}
