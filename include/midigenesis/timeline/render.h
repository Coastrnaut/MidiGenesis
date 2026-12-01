#pragma once
// Arrangement timeline: layout and backend-neutral draw list (MG-433, extended by MG-434..MG-436). Qt-free.
// The timeline produces an MG-407 roll::DrawList; the Qt view executes it with the same paintDrawList() as the
// layered piano roll and tests compare it with the RecordingBackend oracle. Geometry is shared with hit testing.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/palette.h"
#include "midigenesis/pianoroll/viewport.h"
#include "midigenesis/timeline/hierarchy.h"
#include "midigenesis/timeline/markers.h"

namespace mg::tl {

// Widget-space layout. The canvas (time area) starts at x = headerWidth; rows from the top: minimap, marker row,
// then one lane per track. All values are logical pixels.
struct TimelineLayout {
    int width = 800;
    int height = 200;
    int headerWidth = 120;
    int minimapHeight = 0;
    int markerRowHeight = 22;
    int laneHeight = 28;
    int canvasWidth() const { return width > headerWidth ? width - headerWidth : 1; }
    int markerRowY() const { return minimapHeight; }
    int lanesY() const { return minimapHeight + markerRowHeight; }
    // The viewport used for time mapping: `vp` with the canvas width and the layout height.
    roll::Viewport canvasViewport(const roll::Viewport& vp) const;
};

struct TimelineTheme {
    roll::Rgba background{255, 255, 255, 255};
    roll::Rgba header{247, 247, 248, 255};
    roll::Rgba text{27, 27, 31, 255};
    roll::Rgba grid{133, 133, 143, 255};
    roll::Rgba focus{11, 87, 208, 255};
    roll::Rgba markerFill{247, 247, 248, 255};
};
// Theme colours from the MG-312 tokens (canvas, canvasAlt, text, gridBar, focus).
TimelineTheme timelineTheme(const roll::TrackPalette& p, roll::Theme t);

inline constexpr int kApproxCharPx = 7;   // label truncation estimate
inline constexpr int kMinLabelPx = 24;    // markers narrower than this get no label (description stays available)

struct TimelineFrame {
    const Timeline* timeline = nullptr;
    const std::vector<SectionMarker>* markers = nullptr;
    std::optional<std::size_t> focusedMarker;
};

// Label fitted to `px` pixels (truncated with "..."), empty when px < kMinLabelPx.
std::string fitLabel(const std::string& text, int px);
std::string markerLabel(const SectionMarker& m);  // "<label> (<kind>, <bars> bars)"

roll::DrawList buildTimelineDrawList(const TimelineFrame& f, const TimelineLayout& l, const roll::Viewport& vp,
                                     const TimelineTheme& th);

}  // namespace mg::tl
