#pragma once

#include <vector>

#include "edulcni/live/display_frame.hpp"

namespace edulcni {
namespace viewer {

class FrameSource {
public:
    virtual ~FrameSource() = default;

    virtual void poll(
        std::vector<live::DisplayFrame>& received_frames,
        std::vector<live::SourceDocument>& received_sources) = 0;
};

} // namespace viewer
} // namespace edulcni
