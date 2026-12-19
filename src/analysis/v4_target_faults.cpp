// MG-3715: the located fault families of the v4 pass check (range, parse, hook return, clash, wrong chord, clutter, stab).
// They enter only the gate (range and parse must be 0; clash, wrong chord, clutter and stab may not rise above the v1
// parent). Every parameter comes from the rules file's fault_families; a family that is not configured is not counted.
// See include/midigenesis/analysis/v4_target.h and specs/3715-mg-3715-v4-fault-target.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <optional>
#include <cstdlib>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/v4_target.h"
#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis::target {

namespace {

std::vector<std::string> strings(const Json& p, const char* key, std::vector<std::string> def) {
    if (!p.contains(key)) return def;
    std::vector<std::string> v;
    for (const auto& e : p[key].asArray())
        if (e.isString()) v.push_back(e.asString());
    return v;
}

std::vector<double> numbers(const Json& p, const char* key, std::vector<double> def) {
    if (!p.contains(key)) return def;
    std::vector<double> v;
    for (const auto& e : p[key].asArray())
        if (e.isNumber()) v.push_back(e.asDouble());
    return v;
}

double numberOf(const Json& p, const char* key, double def) { return p.contains(key) && p[key].isNumber() ? p[key].asDouble() : def; }

bool flag(const Json& p, const char* key, bool def) { return p.contains(key) && p[key].isBool() ? p[key].asBool() : def; }

bool isDrum(const Track& t) { return t.channel == kPercussionChannel || t.role == TrackRole::Drums || t.role == TrackRole::Percussion; }

int barOf(const Composition& c, Tick t) { return c.timeMap.tickToBar(std::max<Tick>(0, t)).bar; }

const ChordEvent* chordAt(const SongInput& s, Tick t) {
    const ChordEvent* best = nullptr;
    for (const auto& c : s.chords)
        if (c.start <= t && t < c.start + std::max<Tick>(1, c.duration)) best = &c;
    return best;
}

bool hasPc(const ChordEvent& c, int pc) {
    return std::find(c.pitchClasses.begin(), c.pitchClasses.end(), ((pc % 12) + 12) % 12) != c.pitchClasses.end();
}

int rel(const ChordEvent& c, int pitch) { return ((pitch - c.root) % 12 + 12) % 12; }

bool dominant7(const ChordEvent& c) { return hasPc(c, c.root + 4) && hasPc(c, c.root + 10); }

int sectionOf(const SongInput& s, int bar) {
    for (std::size_t k = 0; k < s.sections.size(); ++k)
        if (bar >= s.sections[k].firstBar && bar < s.sections[k].firstBar + s.sections[k].bars) return static_cast<int>(k);
    return -1;
}

bool modal(const SongInput& s, const Plan& plan, int bar) {
    const int k = sectionOf(s, bar);
    if (k < 0) return false;
    for (const auto& m : plan.modalSections)
        if ((m.isInt() && m.asInt() == k + 1) || (m.isString() && m.asString() == s.sections[static_cast<std::size_t>(k)].name)) return true;
    return false;
}

template <typename Pred>
std::vector<const Track*> tracksOf(const SongInput& s, const Rules& r, Pred keep) {
    std::vector<const Track*> v;
    for (const auto& t : s.song.tracks)
        if (keep(t, laneClass(r, t))) v.push_back(&t);
    return v;
}

bool in(const std::vector<std::string>& v, const std::string& x) { return std::find(v.begin(), v.end(), x) != v.end(); }

// MG-3722 (owner decision 302, research §18.4 and P3): the range check's bounds come from the lane's General MIDI program
// (after a rules-lane program override), never from its role word; the table and its cited sources are in
// specs/3722-mg-3722-instrument-range-bounds/spec.md. The instrument catalogue of src/theory stays the writing range.
struct Bounds {
    RangeFamily range;
    int program = 0;
    std::string role;  // the lane's role word (rules lane role, else the track's)
    bool agrees = true;
};

bool containsLead(std::string name) {
    for (auto& ch : name) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return name.find("lead") != std::string::npos;
}

// FR-004: the role word agrees when it names the program's family.
bool roleAgrees(TrackRole role, const std::string& family) {
    switch (role) {
        case TrackRole::Bass: return family == "bass" || family == "synth";
        case TrackRole::Guitar: return family == "guitar";
        case TrackRole::Piano:
        case TrackRole::Chords: return family == "keyboard";
        case TrackRole::Strings: return family == "strings";
        case TrackRole::Winds: return family == "winds";
        case TrackRole::Brass: return family == "brass";
        case TrackRole::Pad:
        case TrackRole::Lead:
        case TrackRole::Arpeggio: return family == "synth" || family == "keyboard";
        default: return false;
    }
}

// The bounds of one track (nullopt: drums, never checked). Shared by the fault list, MG-3721's per-lane summary and the
// lane report, so both songs of an edit and every reader use the same bounds.
std::optional<Bounds> rangeBounds(const SongInput& s, const Rules& r, const Track& t) {
    if (isDrum(t)) return std::nullopt;
    TrackRole role = t.role;
    int program = t.program;
    for (const auto& l : r.lanes)
        if (l.name == t.name) {
            if (!l.role.empty()) role = roleFromName(l.role).value();
            if (l.program >= 0) program = l.program;
        }
    const auto dialect = s.song.metadata.find("mgchart.dialect");
    const bool industrial = (dialect != s.song.metadata.end() && dialect->second == "industrial") || (s.kind == "chart" && s.dialect == chart::Dialect::Industrial);
    const bool lead = (industrial && containsLead(t.name)) || t.name == "15 Guitar lead and squeals";
    Bounds b;
    b.range = rangeFamilyFor(program, lead);
    b.program = program;
    b.role = roleName(role);
    b.agrees = roleAgrees(role, b.range.family);
    return b;
}

// Semitones past the bound the note breaks; 0 inside (always 0 for an open family).
int marginOf(const RangeFamily& f, int pitch) {
    if (f.open) return 0;
    return pitch < f.low ? f.low - pitch : pitch > f.high ? pitch - f.high : 0;
}

void rangeFaults(const SongInput& s, const Rules& r, Faults& f) {
    std::set<std::pair<std::string, int>> cells;
    for (const auto& t : s.song.tracks) {
        const auto b = rangeBounds(s, r, t);
        if (!b || b->range.open) continue;
        const RangeFamily& p = b->range;
        for (const auto& n : t.notes) {
            const int m = marginOf(p, n.pitch);
            if (m == 0) continue;
            const int bar = barOf(s.song, n.start);
            if (!cells.insert({t.name, bar}).second) continue;
            std::string detail = "note " + std::to_string(n.pitch) + " outside " + std::to_string(p.low) + ".." + std::to_string(p.high);
            if (m > 12)  // MG-3722 FR-004: a large margin names the program's family and the lane's role word
                detail += "; role check: program " + std::to_string(b->program) + " is " + p.family + ", lane role " + b->role +
                          (b->agrees ? " (agrees)" : " (disagrees)");
            f.list.push_back({"range", bar, {t.name}, detail});
        }
    }
    f.counts["range"] = static_cast<int>(cells.size());
}

void clashFaults(const SongInput& s, const Rules& r, const Json& p, Faults& f) {
    const auto classes = strings(p, "classes", {"comping", "horn"});
    const auto dist = numbers(p, "pc_distances", {1, 11});
    const double maxSemis = numberOf(p, "max_semitones", 12);
    const Tick minLen = static_cast<Tick>(std::llround(numberOf(p, "min_sixteenths", 1) * s.song.timeMap.ppq() / 4.0));
    const auto exempt = numbers(p, "dominant_exempt", {1, 3, 9});
    const auto lanes = tracksOf(s, r, [&](const Track& t, const std::string& c) { return !isDrum(t) && in(classes, c); });
    std::set<std::pair<std::string, int>> cells;
    for (std::size_t i = 0; i < lanes.size(); ++i)
        for (std::size_t j = i + 1; j < lanes.size(); ++j)
            for (const auto& a : lanes[i]->notes) {
                if (a.duration < minLen) continue;
                for (const auto& b : lanes[j]->notes) {
                    if (b.duration < minLen || b.start >= a.start + a.duration || a.start >= b.start + b.duration) continue;
                    if (std::abs(a.pitch - b.pitch) > maxSemis) continue;
                    const int pc = ((a.pitch - b.pitch) % 12 + 12) % 12;
                    if (std::find(dist.begin(), dist.end(), static_cast<double>(pc)) == dist.end()) continue;
                    const Tick at = std::max(a.start, b.start);
                    if (const ChordEvent* c = chordAt(s, at); c && dominant7(*c)) {
                        const auto ex = [&](int pitch) { return std::find(exempt.begin(), exempt.end(), static_cast<double>(rel(*c, pitch))) != exempt.end(); };
                        if (ex(a.pitch) || ex(b.pitch)) continue;
                    }
                    const int bar = barOf(s.song, at);
                    const std::string key = lanes[i]->name + "|" + lanes[j]->name;
                    if (cells.insert({key, bar}).second)
                        f.list.push_back({"clash", bar, {std::min(lanes[i]->name, lanes[j]->name), std::max(lanes[i]->name, lanes[j]->name)},
                                          std::to_string(a.pitch) + "/" + std::to_string(b.pitch)});
                }
            }
    f.counts["clash"] = static_cast<int>(cells.size());
}

void wrongChordFaults(const SongInput& s, const Rules& r, const Plan& plan, const Json& p, Faults& f) {
    const auto classes = strings(p, "classes", {"bass", "sustained"});
    const auto beats = numbers(p, "beats", {0, 2});
    const double ppq = s.song.timeMap.ppq();
    const Tick minLen = static_cast<Tick>(std::llround(numberOf(p, "min_sixteenths", 4) * ppq / 4.0));
    const Tick tol = static_cast<Tick>(std::llround(numberOf(p, "onset_tolerance_sixteenths", 0.5) * ppq / 4.0));
    const Tick approach = static_cast<Tick>(std::llround(numberOf(p, "approach_eighths", 1) * ppq / 2.0));
    const bool modalB3 = flag(p, "modal_b3_exempt", true);
    int count = 0;
    for (const Track* t : tracksOf(s, r, [&](const Track& tr, const std::string& c) { return !isDrum(tr) && in(classes, c); })) {
        for (std::size_t i = 0; i < t->notes.size(); ++i) {
            const Note& n = t->notes[i];
            if (n.duration < minLen) continue;
            const int bar = barOf(s.song, n.start);
            const Tick barStart = s.song.timeMap.barToTick(bar);
            bool onBeat = false;
            for (double b : beats) onBeat = onBeat || std::llabs(n.start - (barStart + static_cast<Tick>(std::llround(b * ppq)))) <= tol;
            if (!onBeat) continue;
            const ChordEvent* c = chordAt(s, n.start);
            if (!c || c->pitchClasses.empty() || hasPc(*c, n.pitch)) continue;
            if (modalB3 && hasPc(*c, c->root + 4) && rel(*c, n.pitch) == 3 && modal(s, plan, bar)) continue;
            bool approached = false;  // a chromatic approach: the next note, a semitone away, is a chord tone
            for (std::size_t k = i + 1; k < t->notes.size() && !approached; ++k) {
                const Note& m = t->notes[k];
                if (m.start < n.start + n.duration - tol) continue;
                if (m.start > n.start + n.duration + approach) break;
                const ChordEvent* cm = chordAt(s, m.start);
                approached = std::abs(m.pitch - n.pitch) == 1 && cm && hasPc(*cm, m.pitch);
            }
            if (approached) continue;
            ++count;
            f.list.push_back({"wrong_chord", bar, {t->name}, std::to_string(n.pitch) + " over " + c->symbol});
        }
    }
    f.counts["wrong_chord"] = count;
}

void clutterFaults(const SongInput& s, const Rules& r, const Json& p, Faults& f) {
    const auto classes = strings(p, "classes", {"comping"});
    const int minLanes = static_cast<int>(numberOf(p, "min_lanes", 3));
    const int minBeats = static_cast<int>(numberOf(p, "min_beats", 2));
    const double sixteenth = s.song.timeMap.ppq() / 4.0;
    std::map<long long, std::set<std::string>> slots;  // sixteenth slot -> lanes with an onset there
    for (const Track* t : tracksOf(s, r, [&](const Track& tr, const std::string& c) { return !isDrum(tr) && in(classes, c); }))
        for (const auto& n : t->notes) slots[std::llround(static_cast<double>(n.start) / sixteenth)].insert(t->name);
    std::map<long long, std::set<std::string>> beats;  // beat -> lanes of its busy slots
    for (const auto& [slot, lanes] : slots)
        if (static_cast<int>(lanes.size()) >= minLanes) beats[slot / 4].insert(lanes.begin(), lanes.end());
    int count = 0;
    for (auto it = beats.begin(); it != beats.end();) {
        auto end = std::next(it);
        long long last = it->first;
        std::set<std::string> lanes = it->second;
        while (end != beats.end() && end->first == last + 1) lanes.insert(end->second.begin(), end->second.end()), last = end->first, ++end;
        if (last - it->first + 1 >= minBeats) {
            ++count;
            const Tick at = static_cast<Tick>(std::llround(static_cast<double>(it->first) * 4 * sixteenth));
            f.list.push_back({"clutter", barOf(s.song, at), std::vector<std::string>(lanes.begin(), lanes.end()),
                              std::to_string(last - it->first + 1) + " beats"});
        }
        it = end;
    }
    f.counts["clutter"] = count;
}

void stabFaults(const SongInput& s, const Plan& plan, const Json& p, Faults& f) {
    const Tick maxLen = static_cast<Tick>(std::llround(numberOf(p, "max_sixteenths", 2) * s.song.timeMap.ppq() / 4.0));
    int count = 0;
    for (const auto& t : s.song.tracks) {
        if (!plan.stabLanes.count(t.name)) continue;
        for (const auto& n : t.notes)
            if (n.duration > maxLen) {
                ++count;
                f.list.push_back({"stab", barOf(s.song, n.start), {t.name}, "line note " + std::to_string(n.pitch)});
            }
    }
    f.counts["stab"] = count;
}

void hookFaults(const SongInput& s, const Json& record, Faults& f) {
    int count = 0;
    for (const auto& c : record["changed"].asArray()) {
        int bar = -1;
        const Json& sec = c["section"];
        for (std::size_t k = 0; k < s.sections.size(); ++k)
            if ((sec.isInt() && sec.asInt() == static_cast<std::int64_t>(k + 1)) || (sec.isString() && sec.asString() == s.sections[k].name))
                bar = s.sections[k].firstBar;
        ++count;
        f.list.push_back({"hook_return", bar, {c["lane"].asString()}, c["logical_id"].asString()});
    }
    f.counts["hook_return"] = count;
}

}  // namespace

std::optional<std::map<std::string, LaneRange>> rangeByLane(const SongInput& s, const Rules& r) {
    if (!r.has("range")) return std::nullopt;
    std::map<std::string, LaneRange> out;
    for (const auto& t : s.song.tracks) {
        const auto b = rangeBounds(s, r, t);
        if (!b) continue;
        LaneRange& lane = out[t.name];  // tracks sharing a name are one lane
        for (const auto& n : t.notes)
            if (const int m = marginOf(b->range, n.pitch); m > 0) {
                ++lane.notes;
                lane.margin = std::max(lane.margin, m);
            }
    }
    return out;
}

RangeFamily rangeFamilyFor(int program, bool industrialLead) {
    auto bounded = [](const char* family, int low, int high) { return RangeFamily{family, false, low, high}; };
    auto open = [](const char* family) { return RangeFamily{family, true, 0, 127}; };
    const int p = std::clamp(program, 0, 127);
    if (p <= 7) return p == 4 || p == 5 ? bounded("keyboard", 28, 103) : bounded("keyboard", 21, 108);  // piano unchanged
    if (p <= 23) return bounded("keyboard", 21, 108);  // chromatic percussion, organ: 88-key compass
    if (p <= 31) return bounded("guitar", 35, industrialLead ? 91 : 88);
    if (p <= 37) return bounded("bass", 23, 67);
    if (p <= 39) return open("synth");  // synth basses (decision 302)
    switch (p) {
        case 40: return bounded("strings", 55, 103);
        case 41: return bounded("strings", 48, 91);
        case 42: return bounded("strings", 36, 76);
        case 43: return bounded("strings", 28, 67);
        case 44: case 45: case 48: case 49: return bounded("strings", 28, 103);
        case 46: return bounded("strings", 23, 104);
        case 47: return bounded("strings", 38, 57);
        case 50: case 51: case 54: case 55: return open("synth");
        case 52: case 53: return bounded("voice", 40, 84);
        case 56: case 59: return bounded("brass", 54, 82);
        case 57: return bounded("brass", 40, 77);
        case 58: return bounded("brass", 26, 65);
        case 60: return bounded("brass", 34, 77);
        case 61: return bounded("brass", 34, 84);
        case 62: case 63: return open("synth");
        case 64: return bounded("winds", 56, 87);
        case 65: return bounded("winds", 49, 81);
        case 66: return bounded("winds", 44, 76);
        case 67: return bounded("winds", 33, 69);
        case 68: return bounded("winds", 58, 91);
        case 69: return bounded("winds", 52, 81);
        case 70: return bounded("winds", 34, 75);
        case 71: return bounded("winds", 50, 91);
        case 72: return bounded("winds", 74, 108);
        case 73: case 75: case 76: case 79: return bounded("winds", 60, 96);
        case 74: return bounded("winds", 72, 98);
        case 77: return bounded("winds", 62, 93);
        case 78: return bounded("winds", 74, 98);
        default: break;
    }
    return p <= 103 ? open("synth") : open("other");  // synth leads, pads, effects; ethnic, percussive, sound effects
}

std::vector<LaneReport> laneReports(const SongInput& s, const Rules& r) {
    std::vector<LaneReport> out;
    for (const auto& t : s.song.tracks) {
        const auto b = rangeBounds(s, r, t);
        if (!b) continue;
        LaneReport x;
        x.name = t.name;
        x.program = b->program;
        x.role = b->role;
        x.range = b->range;
        x.notes = static_cast<int>(t.notes.size());
        for (const auto& n : t.notes)
            if (const int m = marginOf(b->range, n.pitch); m > 0) ++x.outOfRange, x.margin = std::max(x.margin, m);
        x.roleAgrees = b->agrees;
        x.diagnostic = x.margin > 12;
        out.push_back(std::move(x));
    }
    return out;
}

std::string laneClass(const Rules& r, const Track& t) {
    for (const auto& l : r.lanes)
        if (l.name == t.name) return l.cls;
    if (t.channel != kPercussionChannel)
        for (const auto& p : r.programs)
            if (t.program >= p.from && t.program <= p.to) return p.cls;
    return t.channel == kPercussionChannel ? "drums" : "other";
}

Faults locateFaults(const SongInput& s, const Rules& r, const Plan& plan, const Json* hook) {
    Faults f;
    for (const auto& name : familyNames()) f.counts[name] = std::nullopt;
    if (r.has("range")) rangeFaults(s, r, f);
    if (r.has("parse")) {
        f.counts["parse"] = static_cast<int>(s.parseErrors.size());
        for (const auto& e : s.parseErrors) f.list.push_back({"parse", -1, {}, e});
    }
    if (hook) hookFaults(s, *hook, f);
    if (r.has("clash")) clashFaults(s, r, r.faultFamilies.at("clash"), f);
    if (r.has("wrong_chord")) wrongChordFaults(s, r, plan, r.faultFamilies.at("wrong_chord"), f);
    if (r.has("clutter")) clutterFaults(s, r, r.faultFamilies.at("clutter"), f);
    if (r.has("stab")) stabFaults(s, plan, r.faultFamilies.at("stab"), f);
    std::stable_sort(f.list.begin(), f.list.end(), [](const Fault& a, const Fault& b) {
        return a.bar != b.bar ? a.bar < b.bar : a.family != b.family ? a.family < b.family : a.lanes < b.lanes;
    });
    return f;
}

}  // namespace mg::analysis::target
