// MG-2362 cadence rows of a harmony revision (see harmony_cadence_rows.h). Qt-free.
#include "midigenesis/analysis/harmony_cadence_rows.h"

#include <algorithm>
#include <tuple>

#include "midigenesis/analysis/section_cadence.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {

namespace {

const Section* sectionByLabel(const Composition& c, const std::string& label) {
    for (const auto& s : c.sections)
        if (s.label == label) return &s;
    return nullptr;
}

// Planned cadence: the roman numerals of the last two chord events starting in [start of section, end of `bars` bars).
std::string plannedCadence(const Composition& c, const Section& s, int bars) {
    const Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + bars);
    std::vector<const ChordEvent*> in;
    for (const auto& ch : c.chords)
        if (ch.start >= a && ch.start < b) in.push_back(&ch);
    std::stable_sort(in.begin(), in.end(), [](const ChordEvent* x, const ChordEvent* y) { return x->start < y->start; });
    if (in.size() < 2) return "none";
    const ChordEvent* pen = in[in.size() - 2];
    const ChordEvent* fin = in.back();
    if (pen->roman.empty() || fin->roman.empty()) return "none";
    return theory::cadenceName(theory::classifyCadence(pen->roman, fin->roman));
}

using NoteKey = std::tuple<std::string, Tick, int, Tick, int>;
std::vector<NoteKey> allNotes(const Composition& c) {
    std::vector<NoteKey> v;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) v.push_back({t.name, n.start, n.pitch, n.duration, n.velocity});
    std::sort(v.begin(), v.end());
    return v;
}

HarmonyCadenceSide sideOf(const Composition& c, const Section& s, const SectionCadenceReport& rep, const std::optional<mgl::CadenceGoal>& goal) {
    HarmonyCadenceSide side;
    const int bars = goal && goal->bar && *goal->bar >= 1 && *goal->bar <= s.bars ? *goal->bar : s.bars;
    side.planned = plannedCadence(c, s, bars);
    for (const auto& sc : rep.sections)
        if (sc.label == s.label) {
            side.ensemble = sc.subtype;
            side.reason = sc.reason;
            break;
        }
    side.agrees = ensembleAgrees(side.planned, side.ensemble);
    if (goal) side.goalMet = side.planned == goal->type;
    return side;
}

}  // namespace

bool ensembleAgrees(const std::string& planned, const std::string& ensemble) {
    if (ensemble == "PAC" || ensemble == "IAC") return planned == "authentic";
    if (ensemble == "HC") return planned == "half";
    if (ensemble == "PC") return planned == "plagal";
    if (ensemble == "DC") return planned == "deceptive";
    if (ensemble == "none") return planned == "none";
    return false;  // unknown
}

HarmonyCadenceRows harmonyCadenceRows(const mgl::Project& before, const mgl::Project& after, const std::string& harmony) {
    HarmonyCadenceRows out;
    std::optional<mgl::CadenceGoal> goal;
    for (const auto& h : after.plan.harmonies)
        if (h.name == harmony && !h.cadences.empty()) goal = h.cadences.back();
    const auto repBefore = sectionCadences(before.score);
    const auto repAfter = sectionCadences(after.score);
    const bool changed = allNotes(before.score) != allNotes(after.score);
    for (const auto& ps : after.plan.sections) {
        if (ps.harmony.value_or("main") != harmony) continue;
        if (out.rows.size() == kMaxHarmonyCadenceRows) {
            out.truncated = true;
            break;
        }
        const Section* sb = sectionByLabel(before.score, ps.name);
        const Section* sa = sectionByLabel(after.score, ps.name);
        if (!sb || !sa) continue;
        HarmonyCadenceRow row;
        row.section = ps.name;
        row.lastBar = sa->startBar + sa->bars;
        row.before = sideOf(before.score, *sb, repBefore, goal);
        row.after = sideOf(after.score, *sa, repAfter, goal);
        if (goal) row.goal = goal->type;
        row.notesChanged = changed;
        if (!changed) row.note = kNotesUnchangedNote;
        out.rows.push_back(std::move(row));
    }
    return out;
}

Json harmonyCadenceRowsJson(const HarmonyCadenceRows& r) {
    Json arr = Json::array();
    auto pair = [](const Json& b, const Json& a) {
        Json o = Json::object();
        o["before"] = b;
        o["after"] = a;
        return o;
    };
    auto optBool = [](const std::optional<bool>& v) { return v ? Json(*v) : Json(); };
    for (const auto& row : r.rows) {
        Json o = Json::object();
        o["section"] = row.section;
        o["last_bar"] = row.lastBar;
        o["planned"] = pair(Json(row.before.planned), Json(row.after.planned));
        Json ens = pair(Json(row.before.ensemble), Json(row.after.ensemble));
        ens["reason"] = pair(row.before.reason.empty() ? Json() : Json(row.before.reason), row.after.reason.empty() ? Json() : Json(row.after.reason));
        o["ensemble"] = ens;
        o["agrees"] = pair(Json(row.before.agrees), Json(row.after.agrees));
        o["goal"] = row.goal ? Json(*row.goal) : Json();
        o["goal_met"] = row.goal ? pair(optBool(row.before.goalMet), optBool(row.after.goalMet)) : Json();
        o["notes_changed"] = row.notesChanged;
        o["note"] = row.note ? Json(*row.note) : Json();
        arr.push(o);
    }
    return arr;
}

}  // namespace mg::analysis
