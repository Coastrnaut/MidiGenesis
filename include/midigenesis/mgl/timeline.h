#pragma once
// MGL musical time (MG-151). Contract: specs/151-mg-151-time-and-duration/contracts/timeline.md.
// Converts 1-based bar / rational beat positions and note values (dots, tuplets) to integer ticks with explicit
// PPQ, pickup, meter and tempo changes, exactly (integer/rational arithmetic only), and emits the canonical
// mg::TimeMap so MGL never keeps a second timeline. Part of mg_core: no Qt, no I/O.
#include <cstdint>
#include <optional>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/time.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

inline constexpr int kDefaultPpq = 480;
inline constexpr double kDefaultBpm = 120.0;
inline constexpr int kMaxBar = 1'000'000;

struct MeterSegment {
    int startBar = 1;  // MGL bar (>= 1)
    int numerator = 4;
    int denominator = 4;
    Tick startTick = 0;
    Tick ticksPerBar = 0;
    Tick ticksPerBeat = 0;
};

struct TempoPoint {
    Tick tick = 0;
    std::uint32_t microsPerQuarter = 500000;
};

// MG-2339: the tempo change that makes a plan with CUE end on its cue (computed, not stored in the plan).
struct CueFit {
    double seconds = 0;     // the cue
    double endSeconds = 0;  // end of the last section with the fit tempo (within 1 ms of the cue)
    double tempoBpm = 0;    // the added tempo, from its whole microseconds per quarter note
    int bar = 1;            // MGL bar of the added tempo: the last section's first bar
};

class MusicalTimeline {
public:
    int ppq() const { return ppq_; }
    Tick pickupTicks() const { return pickupTicks_; }
    int firstBar() const { return pickupTicks_ > 0 ? 0 : 1; }
    const std::vector<MeterSegment>& segments() const { return segments_; }
    const std::vector<TempoPoint>& tempos() const { return tempos_; }
    std::optional<int> endBar() const { return endBar_; }  // last bar of the plan (sum of section bars), if sections exist
    const std::optional<CueFit>& cueFit() const { return cueFit_; }  // MG-2339: set only for a plan with CUE

    Result<Tick> barStart(int bar) const;
    Result<Tick> ticksPerBar(int bar) const;   // bar 0 (pickup): the pickup length
    Result<Tick> ticksPerBeat(int bar) const;
    Result<Tick> positionToTick(const BeatPosition& p) const;
    Result<BeatPosition> tickToPosition(Tick tick) const;
    Result<Tick> durationToTicks(const Duration& d) const;
    Rational ticksToWholeNotes(Tick ticks) const { return Rational(ticks, static_cast<std::int64_t>(ppq_) * 4); }

    int scoreBar(int mglBar) const { return pickupTicks_ > 0 ? mglBar : mglBar - 1; }
    int mglBar(int scoreBar) const { return pickupTicks_ > 0 ? scoreBar : scoreBar + 1; }
    TimeMap timeMap() const;  // canonical score time map (pickup = first score bar)

private:
    friend struct TimelineBuilder;
    int ppq_ = kDefaultPpq;
    Tick pickupTicks_ = 0;
    int pickupNumerator_ = 0;    // score meter of the pickup bar
    int pickupDenominator_ = 0;
    std::vector<MeterSegment> segments_;
    std::vector<TempoPoint> tempos_;
    std::optional<int> endBar_;
    std::optional<CueFit> cueFit_;
    const MeterSegment& segmentFor(int bar) const;
};

struct TimelineResult {
    std::optional<MusicalTimeline> timeline;  // present iff no error diagnostics
    std::vector<Diagnostic> diagnostics;
    bool ok() const { return timeline.has_value(); }
};

// Builds the timeline and validates every time value in the plan (tempo/meter positions, pickup, theme rhythms).
TimelineResult buildTimeline(const Document& doc);

}  // namespace mg::mgl
