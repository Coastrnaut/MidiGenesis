#pragma once
// Arrangement timeline: section markers with exact tempo/meter boundaries and click hit testing (MG-433). Qt-free.
// Contract: specs/433-mg-433-section-markers/contracts/markers-contract.md.
// Markers are derived from the MG-432 read model. Times are exact integer microseconds from the MIDI tempo map
// (floor of sum(ticks x microsPerQuarter) / ppq, checked 64-bit arithmetic). Drawing and hit testing share one
// rectangle function on the MG-408 integer viewport.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/time.h"
#include "midigenesis/pianoroll/viewport.h"
#include "midigenesis/timeline/hierarchy.h"

namespace mg::tl {

enum class SectionKind : std::uint8_t { Intro, Build, Theme, Break, Climax, Outro, Custom };

std::string_view sectionKindName(SectionKind k);  // "intro", "build", "theme", "break", "climax", "outro", "custom"
SectionKind sectionKindOf(std::string_view type); // case-insensitive word table (data-model); unknown -> Custom

// Errors: timeline.tick_range (t < 0), timeline.time_overflow (a product or sum would exceed 63 bits).
Result<std::int64_t> exactMicros(const TimeMap& tm, Tick t);
std::string formatMicros(std::int64_t us);  // "m:ss.mmm", milliseconds floored

struct SectionMarker {
    std::size_t section = 0;
    std::string key;
    SectionKind kind = SectionKind::Custom;
    std::string label;
    std::string type;
    int firstBar = 0;  // 0-based; displayed 1-based
    int bars = 0;
    Tick begin = 0;
    Tick end = 0;
    std::int64_t beginMicros = 0;
    std::int64_t endMicros = 0;
    int meterNum = 4;
    int meterDen = 4;
    std::uint32_t microsPerQuarter = 500000;   // tempo at begin
    std::vector<TempoChange> tempoChangesInside;  // begin < tick < end
    std::vector<MeterChange> meterChangesInside;  // begin < bar tick < end
    bool locked = false;
    std::string description;
};

struct MarkerHit {
    std::size_t section = 0;
    std::string key;
    Tick begin = 0;
    Tick end = 0;
    bool operator==(const MarkerHit&) const = default;
};

Result<std::vector<SectionMarker>> buildMarkers(const Timeline& tl);  // section order
// x0 = vp.xOfTick(begin), x1 = max(x0 + 1, vp.xOfTick(end)); y/h given by the layout.
roll::PixelRect markerRect(const SectionMarker& m, const roll::Viewport& vp, int y, int h);
std::vector<std::size_t> markerDrawOrder(const std::vector<SectionMarker>& ms);  // ascending (begin, index)
// The marker whose rectangle contains column x; overlaps resolve to the largest (begin, index) (drawn on top).
std::optional<MarkerHit> markerAt(const std::vector<SectionMarker>& ms, const roll::Viewport& vp, std::int64_t x);
// Next (direction > 0) or previous marker in time order; with no current marker, the first or last.
std::optional<std::size_t> adjacentMarker(const std::vector<SectionMarker>& ms, std::optional<std::size_t> current, int direction);
MarkerHit hitFor(const SectionMarker& m);

}  // namespace mg::tl
