#pragma once
// Layered piano roll: expression lanes (MG-424). Qt-free, part of mg_core.
// Lanes over a track's existing controller events: sustain (CC 64, 0/127), any controller 0..119 that the production
// export does not reserve (exporter::isReservedController is the single policy), pitch bend (-8192..8191) and channel
// pressure (0..127); the articulation lane edits notes (EditKind::ArticulationSet). An ExpressionEdit replaces one
// lane's events of one track inside a half-open tick span with new points (empty = erase) and is submitted through
// EditSink::submitExpression (one undo step; one workspace version in workspace mode). After every edit the track's
// controls are in canonical order (tick, then ProgramChange < ControlChange < PitchBend < ChannelPressure <
// PolyPressure, stable), which the SMF writer keeps, writing controllers before note-ons at equal ticks. Notes,
// program changes and other lanes are never touched.
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/pianoroll/edit.h"

namespace mg::roll {

enum class LaneKind : std::uint8_t { Sustain, Controller, PitchBend, ChannelPressure, Articulation };

struct ExpressionLane {
    LaneKind kind = LaneKind::Controller;
    int controller = 1;  // Sustain: 64; Controller: 0..119 and not reserved
    std::string name() const;  // "Sustain (CC 64)", "CC 11", "Pitch bend", "Channel pressure", "Articulation"
    int minValue() const;      // Sustain/Controller/Pressure 0, PitchBend -8192
    int maxValue() const;      // 127, PitchBend 8191
    bool operator==(const ExpressionLane&) const = default;
};

ExpressionLane sustainLane();
ExpressionLane controllerLane(int controller);
ExpressionLane pitchBendLane();
ExpressionLane pressureLane();
ExpressionLane articulationLane();

// pianoroll.controller_out_of_range (controller lanes outside 0..119), pianoroll.controller_reserved (the export policy).
Status checkLane(const ExpressionLane& lane);

struct LaneValue {
    Tick tick = 0;
    int value = 0;
    bool operator==(const LaneValue&) const = default;
};

bool laneMatches(const ExpressionLane& lane, const ControlEvent& e);
std::vector<LaneValue> laneValues(const Track& track, const ExpressionLane& lane);  // in event order

// Points of a straight line from (t0, v0) to (t1, v1), ordered by tick: min(t0,t1), next(...), ... while below
// max(t0,t1), then max(t0,t1). Values interpolated and rounded half away from zero, clamped to the lane range;
// sustain thresholded (>= 64 -> 127, else 0); a point equal in value to the previous one is dropped.
std::vector<LaneValue> drawLine(const ExpressionLane& lane, Tick t0, int v0, Tick t1, int v1, const std::function<Tick(Tick)>& next);

// MG-1533 (CAP-0178 AC-1): a ramp: the same ticks and values as drawLine, but no point is dropped for repeating the
// previous value, so a controller ramp has one event at every grid step from start to end (monotonic). The sustain lane
// keeps drawLine's on/off line.
std::vector<LaneValue> rampLine(const ExpressionLane& lane, Tick t0, int v0, Tick t1, int v1, const std::function<Tick(Tick)>& next);

struct ExpressionEdit {
    StableId trackId = 0;
    ExpressionLane lane;
    Tick from = 0, to = 0;          // replaced span [from, to)
    std::vector<LaneValue> points;  // strictly increasing ticks inside the span; empty = erase
    std::string scopeToken;
    std::string label() const;      // "Draw CC 11 (5 points) on track 3" / "Erase Pitch bend on track 3"
    bool operator==(const ExpressionEdit&) const = default;
};

// Span = [first point, last point + 1). eraseEdit: [from, to) with no points.
ExpressionEdit drawEdit(StableId track, const ExpressionLane& lane, std::vector<LaneValue> points, std::string scopeToken);
ExpressionEdit eraseEdit(StableId track, const ExpressionLane& lane, Tick from, Tick to, std::string scopeToken);

// Errors (song unchanged): pianoroll.controller_out_of_range, pianoroll.controller_reserved,
// pianoroll.expression_points_invalid (articulation lane, bad span, unordered/outside points),
// pianoroll.expression_value_out_of_range (sustain other than 0/127 too), pianoroll.scope_changed,
// pianoroll.track_missing, pianoroll.out_of_scope, pianoroll.track_locked, pianoroll.edit_noop.
Status validateExpressionEdit(const Composition& song, const ExpressionEdit& edit, const EditScope& scope);
Status applyExpressionEdit(Composition& song, const ExpressionEdit& edit, const EditScope& scope);

bool controlsCanonical(const Track& track);

// Lane drawing area mapping (height >= 2): maxValue at y = 0, minValue at y = height - 1.
int expressionY(const ExpressionLane& lane, int value, int height);
int expressionValueAt(const ExpressionLane& lane, std::int64_t y, int height);

}  // namespace mg::roll
