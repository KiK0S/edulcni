#pragma once

#include "edulcni/live/display_frame.hpp"
#include "engine/frame.h"

namespace edulcni {
namespace viewer {

void append_display_frame(const live::DisplayFrame& source,
                          float viewport_width,
                          float viewport_height,
                          engine::Frame& destination);

} // namespace viewer
} // namespace edulcni
