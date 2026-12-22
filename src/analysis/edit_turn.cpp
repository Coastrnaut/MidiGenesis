// MG-3350: per-turn edit status judged on the requested property (see the header).
#include "midigenesis/analysis/edit_turn.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <optional>
#include <set>
#include <tuple>

namespace mg::analysis {
namespace {

using NoteKey = std::tuple<std::string, Tick, Tick, int, int>;

std::multiset<NoteKey> noteKeys(const Composition& c) {
    std::multiset<NoteKey> out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) out.insert({t.name, n.start, n.duration, n.pitch, n.velocity});
    return out;
}

std::string fixed(double v, int digits = 1) {
    char b[32];
    std::snprintf(b, sizeof b, "%.*f", digits, v);
    return b;
}

std::string bars(int from, int to) { return from == to ? "bar " + std::to_string(from) : "bars " + std::to_string(from) + "-" + std::to_string(to); }

// Mean pitch (or velocity) of the role's notes that start in bars from..to (1-based); nullopt when there are none.
std::optional<double> meanOf(const Composition& c, TrackRole role, int from, int to, bool velocity, bool* hasPart) {
    const Tick lo = c.timeMap.barToTick(from - 1), hi = c.timeMap.barToTick(to);
    double sum = 0;
    int count = 0;
    for (const auto& t : c.tracks) {
        if (t.role != role) continue;
        if (hasPart) *hasPart = true;
        for (const auto& n : t.notes)
            if (n.start >= lo && n.start < hi) {
                sum += velocity ? n.velocity : n.pitch;
                ++count;
            }
    }
    if (count == 0) return std::nullopt;
    return sum / count;
}

void judgeMean(const Composition& before, const Composition& after, const TurnRequest& r, bool velocity, TurnResult& out) {
    const std::string part = roleName(r.role);
    const std::string what = part + (velocity ? " mean velocity in " : " mean pitch in ") + bars(r.fromBar, r.toBar);
    bool partBefore = false, partAfter = false;
    const auto a = meanOf(before, r.role, r.fromBar, r.toBar, velocity, &partBefore);
    const auto b = meanOf(after, r.role, r.fromBar, r.toBar, velocity, &partAfter);
    if (!partBefore || !partAfter) {
        out.evidence = "no " + part + " part " + (partBefore ? "after" : "before") + " the turn";
        return;
    }
    if (!a || !b) {
        out.evidence = "no " + part + " notes in " + bars(r.fromBar, r.toBar) + (!a ? " before" : " after") + " the turn";
        return;
    }
    const double delta = *b - *a;
    const bool met = r.direction > 0 ? delta > 1e-9 : delta < -1e-9;
    out.status = met ? TurnStatus::Met : TurnStatus::NotMet;
    if (std::abs(delta) <= 1e-9) out.evidence = what + " stayed at " + fixed(*a);
    else out.evidence = what + (delta > 0 ? " rose from " : " fell from ") + fixed(*a) + " to " + fixed(*b);
}

}  // namespace

std::string turnStatusName(TurnStatus s) {
    switch (s) {
        case TurnStatus::Met: return "met";
        case TurnStatus::NotMet: return "not met";
        case TurnStatus::Unknown: break;
    }
    return "unknown";
}

std::string TurnResult::text() const {
    return turnStatusName(status) + ": " + evidence + "; notes changed: " + (notesChanged ? "yes" : "no") +
           "; changed region: " + (changedFromBar ? bars(changedFromBar, changedToBar) : std::string("none"));
}

TurnResult turnStatus(const Composition& before, const Composition& after, const TurnRequest& r) {
    TurnResult out;
    // Descriptive only: which notes differ, and where.
    const auto was = noteKeys(before), now = noteKeys(after);
    std::vector<NoteKey> differ;
    std::set_symmetric_difference(was.begin(), was.end(), now.begin(), now.end(), std::back_inserter(differ));
    out.notesChanged = !differ.empty();
    for (const auto& k : differ) {
        const int bar = after.timeMap.tickToBar(std::get<1>(k)).bar + 1;
        out.changedFromBar = out.changedFromBar ? std::min(out.changedFromBar, bar) : bar;
        out.changedToBar = std::max(out.changedToBar, bar);
    }
    // The status: only the requested property.
    switch (r.property) {
        case TurnProperty::Pitch: judgeMean(before, after, r, false, out); break;
        case TurnProperty::Dynamics: judgeMean(before, after, r, true, out); break;
        case TurnProperty::Tempo: {
            const Tick at = after.timeMap.barToTick(std::max(0, r.fromBar - 1));
            const double was0 = before.timeMap.bpmAt(before.timeMap.barToTick(std::max(0, r.fromBar - 1))), now0 = after.timeMap.bpmAt(at);
            out.status = std::abs(now0 - r.value) <= 0.01 ? TurnStatus::Met : TurnStatus::NotMet;
            out.evidence = "tempo " + fixed(now0, now0 == std::floor(now0) ? 0 : 2) + " BPM from bar " + std::to_string(r.fromBar) + " (was " +
                           fixed(was0, was0 == std::floor(was0) ? 0 : 2) + ")";
            break;
        }
        case TurnProperty::Structure: {
            const int count = after.totalBars();
            out.status = count == static_cast<int>(std::lround(r.value)) ? TurnStatus::Met : TurnStatus::NotMet;
            out.evidence = std::to_string(count) + " bars (was " + std::to_string(before.totalBars()) + "; asked " + std::to_string(std::lround(r.value)) + ")";
            break;
        }
        case TurnProperty::Timing: out.evidence = "timing is not measured"; break;
    }
    return out;
}

std::vector<TurnResult> editLoopStatus(const std::vector<Composition>& songs, const std::vector<TurnRequest>& requests) {
    std::vector<TurnResult> out;
    if (songs.size() != requests.size() + 1) return out;
    for (std::size_t i = 0; i < requests.size(); ++i) out.push_back(turnStatus(songs[i], songs[i + 1], requests[i]));
    return out;
}

}  // namespace mg::analysis
