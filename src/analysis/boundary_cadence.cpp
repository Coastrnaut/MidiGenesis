// MG-1420: boundary cadence labels and punch joins. See midigenesis/analysis/boundary_cadence.h.
#include "midigenesis/analysis/boundary_cadence.h"

#include <algorithm>
#include <map>

#include "midigenesis/analysis/seam_metrics.h"
#include "midigenesis/analysis/section_cadence.h"

namespace mg::analysis {

namespace {

std::string labelOf(const std::string& subtype) {
    if (subtype == "unknown" || subtype.empty()) return "unknown";
    return sectionCadenceCloses(subtype) ? "closing" : "open";
}

std::string pitchName(int p) {
    static const char* names[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    return std::string(names[((p % 12) + 12) % 12]) + std::to_string(p / 12 - 1) + " (" + std::to_string(p) + ")";
}

// Top pitch of the notes of `t` starting at the onset `at`.
int topAt(const Track& t, Tick at) {
    int best = -1;
    for (const auto& n : t.notes)
        if (n.duration > 0 && n.start == at) best = std::max(best, n.pitch);
    return best;
}

// Onset of the last note starting in [from, to), or nullopt.
std::optional<Tick> lastOnset(const Track& t, Tick from, Tick to) {
    std::optional<Tick> o;
    for (const auto& n : t.notes)
        if (n.duration > 0 && n.start >= from && n.start < to && (!o || n.start > *o)) o = n.start;
    return o;
}

// Onset of the first note starting in [from, to), or nullopt.
std::optional<Tick> firstOnset(const Track& t, Tick from, Tick to) {
    std::optional<Tick> o;
    for (const auto& n : t.notes)
        if (n.duration > 0 && n.start >= from && n.start < to && (!o || n.start < *o)) o = n.start;
    return o;
}

constexpr Tick kFar = static_cast<Tick>(1) << 60;

std::string joinLine(const PunchJoin& j) {
    const bool in = j.side == "in";
    std::string s = in ? "In join: " : "Out join: ";
    const std::string outside = "outside " + (j.outside ? pitchName(*j.outside) : std::string("none"));
    const std::string inside = "inside " + (j.inside ? pitchName(*j.inside) : std::string("none"));
    s += in ? outside + ", " + inside : inside + ", " + outside;
    if (j.leap) s += ", leap " + std::string(*j.leap > 0 ? "+" : "") + std::to_string(*j.leap);
    else s += ", leap undefined (" + std::string(j.reason == "empty_scope" ? "empty scope" : "no neighbour") + ")";
    return s;
}

}  // namespace

BoundaryCadenceReport boundaryCadenceLabels(const Composition& c) {
    BoundaryCadenceReport r;
    const SectionCadenceReport sc = sectionCadences(c);
    std::map<int, std::string> seamByBar;
    for (const auto& b : seamReport(c).boundaries) seamByBar[b.bar] = b.cadenceSubtype;
    for (std::size_t i = 0; i < sc.sections.size(); ++i) {
        const auto& s = sc.sections[i];
        BoundaryCadenceLabel l;
        l.index = s.index;
        l.section = s.label;
        l.bar = s.lastBar + 2;
        l.songEnd = i + 1 == sc.sections.size();
        l.subtype = s.subtype;
        l.key = s.keyKnown ? sectionCadenceKeyName(s.key) : std::string();
        l.label = labelOf(s.subtype);
        l.reason = s.reason;
        if (auto it = seamByBar.find(l.bar); it != seamByBar.end()) {
            l.compared = true;
            l.today = it->second;
            ++r.compared;
            if (l.today.empty()) ++r.todayUnknown;
            if (l.label == "unknown") ++r.newUnknown;
        }
        r.labels.push_back(std::move(l));
    }
    return r;
}

Json boundaryCadenceJson(const BoundaryCadenceReport& r) {
    JsonArray arr;
    for (const auto& l : r.labels)
        arr.push_back(Json(JsonObject{{"bar", Json(l.bar)},
                                      {"compared", Json(l.compared)},
                                      {"index", Json(l.index)},
                                      {"key", l.key.empty() ? Json() : Json(l.key)},
                                      {"label", Json(l.label)},
                                      {"reason", Json(l.reason)},
                                      {"section", Json(l.section)},
                                      {"song_end", Json(l.songEnd)},
                                      {"subtype", Json(l.subtype)},
                                      {"today", l.compared ? Json(l.today) : Json()}}));
    return Json(JsonObject{{"compared", Json(r.compared)},
                           {"labels", Json(std::move(arr))},
                           {"new_unknown", Json(r.newUnknown)},
                           {"schema", Json(kBoundaryCadenceSchema)},
                           {"today_unknown", Json(r.todayUnknown)}});
}

PunchJoinReport punchJoins(const Track& t, Tick begin, Tick end) {
    PunchJoinReport r;
    r.in.side = "in";
    r.out.side = "out";
    if (begin >= end) return r;
    r.valid = true;
    const auto before = lastOnset(t, -kFar, begin);
    const auto firstIn = firstOnset(t, begin, end);
    const auto lastIn = lastOnset(t, begin, end);
    const auto after = firstOnset(t, end, kFar);
    if (before) r.in.outside = topAt(t, *before);
    if (firstIn) r.in.inside = topAt(t, *firstIn);
    if (lastIn) r.out.inside = topAt(t, *lastIn);
    if (after) r.out.outside = topAt(t, *after);
    auto finish = [&](PunchJoin& j, bool in) {
        if (!j.inside) j.reason = "empty_scope";
        else if (!j.outside) j.reason = "no_neighbour";
        else j.leap = in ? *j.inside - *j.outside : *j.outside - *j.inside;
    };
    finish(r.in, true);
    finish(r.out, false);
    return r;
}

std::string punchJoinText(const PunchJoinReport& r) {
    if (!r.valid) return "No scope.";
    return joinLine(r.in) + "\n" + joinLine(r.out);
}

}  // namespace mg::analysis
