#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "frame_source.hpp"

namespace edulcni {
namespace viewer {

class RecordingSource final : public FrameSource {
public:
    bool load(const std::string& path, std::string& error);
    std::size_t frame_count() const { return frames_.size(); }
    const std::vector<live::DisplayFrame>& frames() const { return frames_; }
    void poll(std::vector<live::DisplayFrame>& received_frames,
              std::vector<live::SourceDocument>& received_sources) override;

private:
    std::vector<live::DisplayFrame> frames_;
    std::vector<live::SourceDocument> sources_;
    bool delivered_ = false;
};

} // namespace viewer
} // namespace edulcni
