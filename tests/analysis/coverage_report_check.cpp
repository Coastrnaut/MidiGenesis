// MG-3043: a stray note is not counted as a part that plays. One case for each CTest entry; the parts are made up for this test.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/coverage_report.h"

using namespace mg;

#define CR_CHECK(x) do { if (!(x)) { std::printf("coverage_report_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr Tick kBar = 4 * 480;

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

std::vector<std::pair<Tick, Tick>> everyBar(int from, int to) {
    std::vector<std::pair<Tick, Tick>> v;
    for (int b = from; b < to; ++b) v.push_back({b * kBar, kBar / 2});
    return v;
}

// 16 bars: drums, bass and keys play every bar; the lead is given.
Composition song16(const Track& lead) {
    Composition c;
    c.sections.push_back({"A", "verse", 0, 16});
    c.tracks.push_back(part("Drums", TrackRole::Drums, everyBar(0, 16)));
    c.tracks.push_back(part("Bass", TrackRole::Bass, everyBar(0, 16)));
    c.tracks.push_back(part("Keys", TrackRole::Piano, everyBar(0, 16)));
    c.tracks.push_back(lead);
    return c;
}

const analysis::PartCoverage& of(const analysis::CoverageReport& r, const std::string& name) {
    for (const auto& p : r.parts)
        if (p.part == name) return p;
    return r.parts.front();
}

// The rule, worked out again here from the song (not from the report), and the JSON held against it.
bool reportFollowsTheSong(const Composition& c, const Json& j) {
    const int bars = c.totalBars();
    if (j["song_bars"].asInt(-1) != bars) return false;
    const auto& parts = j["parts"].asArray();
    if (parts.size() != c.tracks.size()) return false;
    int playing = 0;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        int sounded = 0;
        for (int b = 0; b < bars; ++b) {
            bool on = false;
            for (const auto& n : c.tracks[i].notes)
                if (n.duration > 0 && n.start < (b + 1) * kBar && n.start + n.duration > b * kBar) on = true;
            sounded += on ? 1 : 0;
        }
        const std::string state = c.tracks[i].notes.empty() ? "silent" : (sounded >= 2 || (bars == 1 && sounded == 1)) ? "playing" : "stray";
        playing += state == "playing" ? 1 : 0;
        if (parts[i]["bars_sounded"].asInt(-1) != sounded || parts[i]["state"].asString() != state) return false;
    }
    return j["playing_parts"].asInt(-1) == playing && j["parts_total"].asInt(-1) == static_cast<std::int64_t>(c.tracks.size()) &&
           j["full"].asBool(true) == (playing == static_cast<int>(c.tracks.size()));
}

int states() {
    // US1 scenario 1: one lead note in bar 9 is stray; 3 of 4 parts play; not full.
    const auto stray = analysis::coverageReport(song16(part("Lead", TrackRole::Lead, {{8 * kBar, 480}})));
    CR_CHECK(stray.songBars == 16);
    CR_CHECK(of(stray, "Drums").state == "playing" && of(stray, "Drums").barsSounded == 16);
    CR_CHECK(of(stray, "Keys").state == "playing" && of(stray, "Bass").barsSounded == 16);
    CR_CHECK(of(stray, "Lead").state == "stray" && of(stray, "Lead").barsSounded == 1);
    CR_CHECK(stray.playingParts == 3 && stray.partCount == 4 && !stray.full);
    // The role line takes the state of its best part.
    CR_CHECK(stray.roles.size() == 4 && stray.roles[3].role == "lead" && stray.roles[3].state == "stray");
    // US1 scenario 2: the lead plays bars 9-16.
    const auto playing = analysis::coverageReport(song16(part("Lead", TrackRole::Lead, everyBar(8, 16))));
    CR_CHECK(of(playing, "Lead").state == "playing" && of(playing, "Lead").barsSounded == 8 && playing.full && playing.playingParts == 4);
    // US1 scenario 3: a part with no notes is silent.
    const auto silent = analysis::coverageReport(song16(part("Lead", TrackRole::Lead, {})));
    CR_CHECK(of(silent, "Lead").state == "silent" && !silent.full);
    // US1 scenario 4: one pad note held from bar 1 to the end of bar 8 sounds in 8 bars.
    const auto pad = analysis::coverageReport(song16(part("Pad", TrackRole::Pad, {{0, 8 * kBar}})));
    CR_CHECK(of(pad, "Pad").state == "playing" && of(pad, "Pad").barsSounded == 8);
    // A note crossing one bar line: 2 bars, playing.
    const auto crossing = analysis::coverageReport(song16(part("Lead", TrackRole::Lead, {{3 * kBar + 960, 1920}})));
    CR_CHECK(of(crossing, "Lead").barsSounded == 2 && of(crossing, "Lead").state == "playing");
    // Notes of length zero sound nowhere: stray with 0 bars.
    const auto zero = analysis::coverageReport(song16(part("Lead", TrackRole::Lead, {{0, 0}, {kBar, 0}})));
    CR_CHECK(of(zero, "Lead").barsSounded == 0 && of(zero, "Lead").state == "stray");
    // Notes past the last section's end are not counted.
    const auto past = analysis::coverageReport(song16(part("Lead", TrackRole::Lead, {{17 * kBar, 480}, {18 * kBar, 480}})));
    CR_CHECK(of(past, "Lead").barsSounded == 0 && of(past, "Lead").state == "stray");
    // A one-bar song: a part with one note plays.
    Composition one;
    one.tracks.push_back(part("Lead", TrackRole::Lead, {{0, 480}}));
    const auto single = analysis::coverageReport(one);
    CR_CHECK(single.songBars == 1 && single.parts[0].state == "playing" && single.full);
    // A song without parts gives no report.
    CR_CHECK(analysis::coverageReport(Composition{}).empty());
    // The JSON carries the contract's fields.
    const auto j = analysis::coverageReportToJson(stray);
    CR_CHECK(j["schema"].asString() == "mg.coverage_report/1" && j["about"].asString().find("not the song-wide instrumentation coverage") != std::string::npos);
    CR_CHECK(j["roles"].asArray().size() == 4 && j["parts"].asArray().size() == 4);
    return 0;
}

int planted() {
    const auto c = song16(part("Lead", TrackRole::Lead, {{8 * kBar, 480}}));
    const Json real = analysis::coverageReportToJson(analysis::coverageReport(c));
    CR_CHECK(reportFollowsTheSong(c, real));
    // PF-1: one stray note counted as full coverage.
    Json wrong = real;
    wrong["parts"].mutArray()[3]["state"] = Json("playing");
    wrong["playing_parts"] = Json(4);
    wrong["full"] = Json(true);
    CR_CHECK(!reportFollowsTheSong(c, wrong));
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(coverage_report_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "states") failed = states();
    if (wanted == "planted") failed = planted();
    if (failed == 0) std::printf("coverage_report_check %s: OK\n", wanted.c_str());
    return failed;
}
