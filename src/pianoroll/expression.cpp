// Layered piano roll expression lanes (MG-424). Qt-free.
#include "midigenesis/pianoroll/expression.h"

#include <algorithm>

#include "midigenesis/export/production_midi.h"
#include "midigenesis/pianoroll/scene.h"

namespace mg::roll {

namespace {
Status fail(const char* code, std::string msg) { return Status::fail(code, std::move(msg)); }
std::string id(StableId v) { return std::to_string(v); }

bool canonicalLess(const ControlEvent& a, const ControlEvent& b) {
    if (a.tick != b.tick) return a.tick < b.tick;
    return static_cast<int>(a.type) < static_cast<int>(b.type);  // as Track::sortEvents
}

// round(num / den) half away from zero, den > 0.
std::int64_t roundDiv(std::int64_t num, std::int64_t den) {
    return num >= 0 ? (2 * num + den) / (2 * den) : -((-2 * num + den) / (2 * den));
}

int normalise(const ExpressionLane& lane, std::int64_t v) {
    if (lane.kind == LaneKind::Sustain) return v >= 64 ? 127 : 0;
    return int(std::clamp<std::int64_t>(v, lane.minValue(), lane.maxValue()));
}
}  // namespace

std::string ExpressionLane::name() const {
    switch (kind) {
        case LaneKind::Sustain: return "Sustain (CC 64)";
        case LaneKind::Controller: return "CC " + std::to_string(controller);
        case LaneKind::PitchBend: return "Pitch bend";
        case LaneKind::ChannelPressure: return "Channel pressure";
        case LaneKind::Articulation: return "Articulation";
    }
    return {};
}

int ExpressionLane::minValue() const { return kind == LaneKind::PitchBend ? -8192 : 0; }
int ExpressionLane::maxValue() const { return kind == LaneKind::PitchBend ? 8191 : 127; }

ExpressionLane sustainLane() { return {LaneKind::Sustain, 64}; }
ExpressionLane controllerLane(int controller) { return {LaneKind::Controller, controller}; }
ExpressionLane pitchBendLane() { return {LaneKind::PitchBend, 0}; }
ExpressionLane pressureLane() { return {LaneKind::ChannelPressure, 0}; }
ExpressionLane articulationLane() { return {LaneKind::Articulation, 0}; }

Status checkLane(const ExpressionLane& lane) {
    if (lane.kind != LaneKind::Controller) return okStatus();
    if (lane.controller < 0 || lane.controller > 119)
        return fail("pianoroll.controller_out_of_range", "Controller " + std::to_string(lane.controller) + " is outside 0-119.");
    if (exporter::isReservedController(lane.controller))
        return fail("pianoroll.controller_reserved", "Controller " + std::to_string(lane.controller) +
                                                         " is reserved (bank select, data entry, NRPN/RPN or channel mode) and cannot be drawn.");
    return okStatus();
}

bool laneMatches(const ExpressionLane& lane, const ControlEvent& e) {
    switch (lane.kind) {
        case LaneKind::Sustain:
        case LaneKind::Controller: return e.type == ControlType::ControlChange && e.a == lane.controller;
        case LaneKind::PitchBend: return e.type == ControlType::PitchBend;
        case LaneKind::ChannelPressure: return e.type == ControlType::ChannelPressure;
        case LaneKind::Articulation: return false;
    }
    return false;
}

std::vector<LaneValue> laneValues(const Track& track, const ExpressionLane& lane) {
    std::vector<LaneValue> out;
    for (const auto& e : track.controls)
        if (laneMatches(lane, e)) out.push_back({e.tick, e.b});
    return out;
}

std::vector<LaneValue> drawLine(const ExpressionLane& lane, Tick t0, int v0, Tick t1, int v1, const std::function<Tick(Tick)>& next) {
    if (t1 < t0) {
        std::swap(t0, t1);
        std::swap(v0, v1);
    }
    t0 = std::max<Tick>(0, t0);
    t1 = std::clamp<Tick>(t1, t0, kMaxTick - 1);
    std::vector<Tick> ticks{t0};
    for (Tick t = next ? next(t0) : t1; t > ticks.back() && t < t1 && ticks.size() < 100'000; t = next(t)) ticks.push_back(t);
    if (ticks.back() != t1) ticks.push_back(t1);
    std::vector<LaneValue> out;
    for (Tick t : ticks) {
        std::int64_t v = v1;
        if (t1 != t0) v = roundDiv(std::int64_t(v0) * (t1 - t0) + std::int64_t(v1 - v0) * (t - t0), t1 - t0);
        const int value = normalise(lane, v);
        if (!out.empty() && out.back().value == value) continue;
        out.push_back({t, value});
    }
    return out;
}

// MG-1533: as drawLine, but every grid point is kept (a ramp at the chosen spacing); sustain keeps drawLine's on/off line.
std::vector<LaneValue> rampLine(const ExpressionLane& lane, Tick t0, int v0, Tick t1, int v1, const std::function<Tick(Tick)>& next) {
    if (lane.kind == LaneKind::Sustain) return drawLine(lane, t0, v0, t1, v1, next);
    if (t1 < t0) {
        std::swap(t0, t1);
        std::swap(v0, v1);
    }
    t0 = std::max<Tick>(0, t0);
    t1 = std::clamp<Tick>(t1, t0, kMaxTick - 1);
    std::vector<Tick> ticks{t0};
    for (Tick t = next ? next(t0) : t1; t > ticks.back() && t < t1 && ticks.size() < 100'000; t = next(t)) ticks.push_back(t);
    if (ticks.back() != t1) ticks.push_back(t1);
    std::vector<LaneValue> out;
    for (Tick t : ticks) {
        std::int64_t v = v1;
        if (t1 != t0) v = roundDiv(std::int64_t(v0) * (t1 - t0) + std::int64_t(v1 - v0) * (t - t0), t1 - t0);
        out.push_back({t, normalise(lane, v)});
    }
    return out;
}

std::string ExpressionEdit::label() const {
    if (points.empty()) return "Erase " + lane.name() + " on track " + id(trackId);
    return "Draw " + lane.name() + " (" + std::to_string(points.size()) + (points.size() == 1 ? " point" : " points") +
           ") on track " + id(trackId);
}

ExpressionEdit drawEdit(StableId track, const ExpressionLane& lane, std::vector<LaneValue> points, std::string scopeToken) {
    ExpressionEdit e;
    e.trackId = track;
    e.lane = lane;
    e.scopeToken = std::move(scopeToken);
    if (!points.empty()) {
        e.from = points.front().tick;
        e.to = points.back().tick + 1;
    }
    e.points = std::move(points);
    return e;
}

ExpressionEdit eraseEdit(StableId track, const ExpressionLane& lane, Tick from, Tick to, std::string scopeToken) {
    ExpressionEdit e;
    e.trackId = track;
    e.lane = lane;
    e.from = std::min(from, to);
    e.to = std::max(from, to);
    e.scopeToken = std::move(scopeToken);
    return e;
}

namespace {
std::vector<ControlEvent> edited(const Track& t, const ExpressionEdit& e) {
    std::vector<ControlEvent> out;
    for (const auto& c : t.controls)
        if (!(laneMatches(e.lane, c) && c.tick >= e.from && c.tick < e.to)) out.push_back(c);
    for (const auto& p : e.points) {
        ControlEvent c;
        c.tick = p.tick;
        c.b = p.value;
        if (e.lane.kind == LaneKind::PitchBend) c.type = ControlType::PitchBend;
        else if (e.lane.kind == LaneKind::ChannelPressure) c.type = ControlType::ChannelPressure;
        else {
            c.type = ControlType::ControlChange;
            c.a = e.lane.controller;
        }
        out.push_back(c);
    }
    std::stable_sort(out.begin(), out.end(), canonicalLess);
    return out;
}
}  // namespace

Status validateExpressionEdit(const Composition& song, const ExpressionEdit& e, const EditScope& scope) {
    if (e.lane.kind == LaneKind::Articulation)
        return fail("pianoroll.expression_points_invalid", "Articulation is edited on notes, not as controller points.");
    if (e.lane.kind == LaneKind::Sustain && e.lane.controller != 64)
        return fail("pianoroll.expression_points_invalid", "The sustain lane is controller 64.");
    if (Status s = checkLane(e.lane); !s.ok()) return s;
    if (e.from < 0 || e.to <= e.from || e.to > kMaxTick) return fail("pianoroll.expression_points_invalid", "The edited span is empty or outside the song range.");
    for (std::size_t i = 0; i < e.points.size(); ++i) {
        const LaneValue& p = e.points[i];
        if (p.tick < e.from || p.tick >= e.to || (i > 0 && p.tick <= e.points[i - 1].tick))
            return fail("pianoroll.expression_points_invalid", "Points must be in increasing time order inside the edited span.");
        const bool sustainBad = e.lane.kind == LaneKind::Sustain && p.value != 0 && p.value != 127;
        if (p.value < e.lane.minValue() || p.value > e.lane.maxValue() || sustainBad)
            return fail("pianoroll.expression_value_out_of_range", e.lane.name() + " value " + std::to_string(p.value) + " is outside its range.");
    }
    if (e.scopeToken != scope.token())
        return fail("pianoroll.scope_changed", "the edit was made in scope '" + e.scopeToken + "' but the scope is now '" + scope.token() + "'");
    const Track* t = nullptr;
    for (const auto& tr : song.tracks)
        if (tr.id == e.trackId) t = &tr;
    if (!t) return fail("pianoroll.track_missing", "track " + id(e.trackId) + " does not exist");
    if (t->locked) return fail("pianoroll.track_locked", "track " + id(e.trackId) + " is locked");  // MG-5334: before the scope
    if (!scope.contains(e.trackId)) return fail("pianoroll.out_of_scope", "track " + id(e.trackId) + " is not in the edit scope");
    if (edited(*t, e) == t->controls) return fail("pianoroll.edit_noop", "the edit changes nothing");
    return okStatus();
}

Status applyExpressionEdit(Composition& song, const ExpressionEdit& e, const EditScope& scope) {
    if (Status v = validateExpressionEdit(song, e, scope); !v.ok()) return v;
    for (auto& t : song.tracks)
        if (t.id == e.trackId) t.controls = edited(t, e);  // notes and other events untouched
    return okStatus();
}

bool controlsCanonical(const Track& track) {
    return std::is_sorted(track.controls.begin(), track.controls.end(), canonicalLess);
}

int expressionY(const ExpressionLane& lane, int value, int height) {
    const std::int64_t h = std::max(2, height), lo = lane.minValue(), hi = lane.maxValue();
    const std::int64_t v = std::clamp<std::int64_t>(value, lo, hi);
    return int((h - 1) - roundDiv((v - lo) * (h - 1), hi - lo));
}

int expressionValueAt(const ExpressionLane& lane, std::int64_t y, int height) {
    const std::int64_t h = std::max(2, height), lo = lane.minValue(), hi = lane.maxValue();
    const std::int64_t yy = std::clamp<std::int64_t>(y, 0, h - 1);
    return int(lo + roundDiv((h - 1 - yy) * (hi - lo), h - 1));
}

}  // namespace mg::roll
