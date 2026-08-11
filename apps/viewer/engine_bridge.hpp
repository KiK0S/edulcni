#pragma once

#include "edulcni/live/display_frame.hpp"
#include "engine/frame.h"

namespace edulcni {
namespace viewer {

struct DisplayViewport {
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
};

struct ViewerLayout {
    float width = 0.0f;
    float height = 0.0f;
    DisplayViewport canvas;
    DisplayViewport source_panel;
    float footer_label_y = 0.0f;
    float footer_line_y = 0.0f;
    float footer_controls_y = 0.0f;
};

struct DisplayTransform {
    double scale = 1.0;
    double offset_x = 0.0;
    double offset_y = 0.0;
};

DisplayTransform display_transform(const live::DisplayFrame& source,
                                   const DisplayViewport& viewport,
                                   double zoom = 1.0,
                                   double pan_x = 0.0,
                                   double pan_y = 0.0);

void append_display_frame(const live::DisplayFrame& source,
                          const DisplayViewport& viewport,
                          const DisplayTransform& transform,
                          engine::Frame& destination,
                          bool include_text = true);

bool contains(const DisplayViewport& viewport, double x, double y);
bool contains(const live::DisplayFrame::Widget& widget,
              const DisplayTransform& transform,
              double x,
              double y);
const live::DisplayFrame::InteractionRegion* interaction_region_at(
    const live::DisplayFrame& frame,
    const DisplayViewport& viewport,
    const DisplayTransform& transform,
    double x,
    double y);

ViewerLayout calculate_viewer_layout(float width, float height);

} // namespace viewer
} // namespace edulcni
