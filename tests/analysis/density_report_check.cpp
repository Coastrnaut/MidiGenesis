// MG-3045: a few long notes and many short ones are told apart. One case for each CTest entry; the parts are made up for this test.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/density_report.h"

using namespace mg;

#define DR_CHECK(x) do { if (!(x)) { std::printf("density_report_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr Tick kBeat = 480, kBar = 4 * kBeat;

Track part(const std::string& name, TrackRole role, const std::vector<std::pair<Tick, Tick>>& notes) {
    Track t;
    t.name = name;
    t.role = role;
    for (const auto& [start, length] : notes) {
        Note n;
        n.start = start;
        n.duration = length;
        t.notes.push_back(n);
    }
    return t;
}

// 8 bars: a pad of two notes held four bars each, hats of 64 notes a quarter of a beat long.
Composition padAndHats(bool sections) {
    Composition c;
    if (sections) {
        c.sections.push_back({"A", "verse", 0, 4});
        c.sections.push_back({"B", "chorus", 4, 4});
    } else {
        c.sections.push_back({"A", "verse", 0, 8});
    }
    c.tracks.push_back(part("Pad", TrackRole::Pad, {{0, 4 * kBar}, {4 * kBar, 4 * kBar}}));
    std::vector<std::pair<Tick, Tick>> hats;
    for (int i = 0; i < 64; ++i) hats.push_back({i * kBeat / 2, kBeat / 4});
    c.tracks.push_back(part("Hats", TrackRole::Drums, hats));
    return c;
}

bool near(double a, double b) { return std::fabs(a - b) < 1e-4; }

int parts() {
    const auto r = analysis::densityReport(padAndHats(false));
    DR_CHECK(r.songBars == 8 && near(r.songBeats, 32));
    DR_CHECK(r.parts[0].notes == 2 && near(r.parts[0].notesPerBar, 0.25) && near(r.parts[0].soundingBeats, 32) && near(r.parts[0].soundingShare, 1));
    DR_CHECK(r.parts[1].notes == 64 && near(r.parts[1].notesPerBar, 8) && near(r.parts[1].soundingBeats, 16) && near(r.parts[1].soundingShare, 0.5));
    // A three-note chord held one bar: 3 notes, 4 beats (overlaps counted once).
    Composition chord;
    chord.sections.push_back({"A", "verse", 0, 2});
    chord.tracks.push_back(part("Keys", TrackRole::Piano, {{0, kBar}, {0, kBar}, {0, kBar}}));
    chord.tracks.push_back(part("Empty", TrackRole::Lead, {}));
    const auto c = analysis::densityReport(chord);
    DR_CHECK(c.parts[0].notes == 3 && near(c.parts[0].soundingBeats, 4) && near(c.parts[0].soundingShare, 0.5));
    // A part with no notes: 0, 0, 0, 0.
    DR_CHECK(c.parts[1].notes == 0 && near(c.parts[1].notesPerBar, 0) && near(c.parts[1].soundingBeats, 0) && near(c.parts[1].soundingShare, 0));
    // A zero-length note counts and adds no time; a note past the end is cut; a note starting at the end is not counted.
    Composition edge;
    edge.sections.push_back({"A", "verse", 0, 2});
    edge.tracks.push_back(part("Lead", TrackRole::Lead, {{0, 0}, {kBar + 2 * kBeat, 4 * kBeat}, {2 * kBar, kBeat}}));
    const auto e = analysis::densityReport(edge);
    DR_CHECK(e.parts[0].notes == 2 && near(e.parts[0].soundingBeats, 2) && near(e.parts[0].notesPerBar, 1));
    // No parts, no report.
    DR_CHECK(analysis::densityReport(Composition{}).empty());
    return 0;
}

int sections() {
    const auto r = analysis::densityReport(padAndHats(true));
    DR_CHECK(r.sections.size() == 2);
    for (const auto& s : r.sections)
        DR_CHECK(s.bars == 4 && s.notes == 33 && near(s.notesPerBar, 8.25) && near(s.soundingBeats, 16) && near(s.soundingShare, 1));
    DR_CHECK(r.sections[0].section == "A" && r.sections[1].startBar == 4);
    // A note crossing the boundary counts where it starts and sounds in both.
    Composition cross;
    cross.sections.push_back({"A", "verse", 0, 1});
    cross.sections.push_back({"B", "verse", 1, 1});
    cross.tracks.push_back(part("Pad", TrackRole::Pad, {{2 * kBeat, kBar}}));
    const auto x = analysis::densityReport(cross);
    DR_CHECK(x.sections[0].notes == 1 && x.sections[1].notes == 0 && near(x.sections[0].soundingBeats, 2) && near(x.sections[1].soundingBeats, 2));
    // Without sections the list is empty and the parts are still given.
    Composition none;
    none.tracks.push_back(part("Pad", TrackRole::Pad, {{0, kBar}}));
    const auto n = analysis::densityReport(none);
    DR_CHECK(n.sections.empty() && n.parts.size() == 1 && n.songBars == 1);
    // A 6/8 bar holds 3 quarter-note beats.
    Composition six;
    six.timeMap.setMeter(0, 6, 8);
    six.sections.push_back({"A", "verse", 0, 2});
    six.tracks.push_back(part("Pad", TrackRole::Pad, {{0, 6 * kBeat}}));
    const auto s = analysis::densityReport(six);
    DR_CHECK(near(s.songBeats, 6) && near(s.sections[0].soundingBeats, 6) && near(s.sections[0].soundingShare, 1));
    return 0;
}

// Every value worked out again from the song (not from the report); every entry must carry all four values.
bool entryFollows(const Json& e, int notes, double perBar, double beats, double share) {
    for (const char* k : {"notes", "notes_per_bar", "sounding_beats", "sounding_share"})
        if (!e.contains(k)) return false;
    return e["notes"].asInt(-1) == notes && near(e["notes_per_bar"].asDouble(-1), perBar) && near(e["sounding_beats"].asDouble(-1), beats) &&
           near(e["sounding_share"].asDouble(-1), share);
}

bool reportFollowsTheSong(const Composition& c, const Json& j) {
    const Tick end = c.timeMap.barToTick(c.totalBars());
    const auto& ps = j["parts"].asArray();
    if (ps.size() != c.tracks.size()) return false;
    auto timeIn = [&](Tick from, Tick to, int only) {
        std::vector<bool> on(static_cast<std::size_t>((to - from) / 10), false);  // 10-tick cells
        for (int i = 0; i < static_cast<int>(c.tracks.size()); ++i) {
            if (only >= 0 && i != only) continue;
            for (const auto& n : c.tracks[static_cast<std::size_t>(i)].notes)
                for (Tick t = std::max(n.start, from); t < std::min(n.end(), to); t += 10) on[static_cast<std::size_t>((t - from) / 10)] = true;
        }
        return static_cast<double>(std::count(on.begin(), on.end(), true)) * 10 / 480;
    };
    for (std::size_t i = 0; i < ps.size(); ++i) {
        const auto& t = c.tracks[i];
        const int notes = static_cast<int>(std::count_if(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start < end; }));
        const double beats = timeIn(0, end, static_cast<int>(i));
        if (!entryFollows(ps[i], notes, static_cast<double>(notes) / c.totalBars(), beats, beats / (static_cast<double>(end) / 480))) return false;
    }
    const auto& ss = j["sections"].asArray();
    if (ss.size() != c.sections.size()) return false;
    for (std::size_t i = 0; i < ss.size(); ++i) {
        const auto& s = c.sections[i];
        const Tick from = c.timeMap.barToTick(s.startBar), to = c.timeMap.barToTick(s.startBar + s.bars);
        int notes = 0;
        for (const auto& t : c.tracks)
            notes += static_cast<int>(std::count_if(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start >= from && n.start < to; }));
        const double beats = timeIn(from, to, -1);
        if (!entryFollows(ss[i], notes, static_cast<double>(notes) / s.bars, beats, beats / (static_cast<double>(to - from) / 480))) return false;
    }
    return true;
}

int planted() {
    const auto c = padAndHats(true);
    const Json real = analysis::densityReportToJson(analysis::densityReport(c));
    DR_CHECK(real["schema"].asString() == "mg.density_report/1");
    DR_CHECK(reportFollowsTheSong(c, real));
    int rejected = 0;
    // PF-1: only the count for the hats (time and share removed).
    Json pf1 = real;
    pf1["parts"].mutArray()[1].mutObject().erase("sounding_beats");
    pf1["parts"].mutArray()[1].mutObject().erase("sounding_share");
    rejected += reportFollowsTheSong(c, pf1) ? 0 : 1;
    // PF-2: only the time for the first section (count and per bar removed).
    Json pf2 = real;
    pf2["sections"].mutArray()[0].mutObject().erase("notes");
    pf2["sections"].mutArray()[0].mutObject().erase("notes_per_bar");
    rejected += reportFollowsTheSong(c, pf2) ? 0 : 1;
    DR_CHECK(rejected == 2);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(density_report_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "parts") failed = parts();
    if (wanted == "sections") failed = sections();
    if (wanted == "planted") failed = planted();
    if (failed == 0) std::printf("density_report_check %s: OK\n", wanted.c_str());
    return failed;
}
