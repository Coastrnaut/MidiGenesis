// MG-2996 Qt-free check: lead repetition with the written event of every note (marked repeats, loop-filled leads).
// Songs are built here (4/4, PPQ 480, one Lead track of 8 eighth-or-longer notes per bar). Mode planted: three wrong
// reports are rejected by the checkers (marked copies counted as looping; a developed lead flagged; a loop-filled lead
// not flagged). Mode timing (SC-005): the work that `studio analyze --all --trace FILE` adds for a 200-bar song takes under
// 50 ms. That work is timed here, in this process, because a whole run of the program takes over a second and varies by more
// than 50 ms from run to run. A build without optimisation only prints the time.
// Usage: lead_repetition_trace_check planted|timing ; prints "lead_repetition_trace_check: OK planted (3 rejected)" or "... OK timing".
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <map>
#include <string>
#include <tuple>
#include <vector>

#include "../support/metric_reference_fixtures.h"
#include "midigenesis/analysis/lead_repetition.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/occurrences.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;
using namespace mg::testfx;

namespace {
struct Song {
    Composition c;
    std::map<StableId, std::string> roots;
};
// bars[i] = {semitone shift of bar i, written event name of bar i}
Song song(const std::vector<std::pair<int, std::string>>& bars) {
    Song s;
    s.c.key = {0, "major"};
    s.c.timeMap.setTempo(0, 120);
    Track t = fxTrack(s.c, TrackRole::Lead, 0);
    const int shape[8] = {0, 2, 4, 7, 5, 4, 2, 0};
    for (std::size_t b = 0; b < bars.size(); ++b)
        for (int k = 0; k < 8; ++k) {
            fxNote(s.c, t, static_cast<Tick>(b) * 1920 + k * 240, 200, 48 + shape[k] + bars[b].first);
            s.roots[t.notes.back().id] = bars[b].second + "#" + std::to_string(k);
        }
    s.c.tracks.push_back(t);
    return s;
}
int countCode(const LeadRepetitionReport& r, const std::string& code) {
    int n = 0;
    for (const auto& f : r.findings) n += f.code == code ? 1 : 0;
    return n;
}
// Checkers: what each song must show.
bool markedOk(const LeadRepetitionReport& r) { return countCode(r, "melody.looping") == 0 && r.leads.size() == 1 && r.leads[0].markedBarCopies == 7; }
bool developedOk(const LeadRepetitionReport& r) { return countCode(r, "melody.loop_filled") == 0 && !r.leads[0].loopFilled && r.leads[0].distinctBars == 64; }
bool loopFilledOk(const LeadRepetitionReport& r) {
    return countCode(r, "melody.loop_filled") == 1 && r.leads[0].loopFilled && r.leads[0].distinctBars == 8 && r.leads[0].bars == 64;
}

// Eight one-bar lead patterns placed 25 times over a bass, as a chart.
std::string longChart() {
    static const char* const kNames[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    const int shape[8] = {0, 2, 4, 7, 5, 4, 2, 0};
    std::string text = "SONG \"Trace\"\nTEMPO 100\nMETRE 4/4\nKEY C C# D D# E F F# G G# A A# B\nPAT bassW BASS len=0.9\nG x... .... .... .... : C1\n";
    std::string place;
    for (int p = 0; p < 8; ++p) {
        text += "PAT b" + std::to_string(p) + " ARP len=0.9\nG x.x. x.xx x... x.x. :";
        for (const int step : shape) text += std::string(" ") + kNames[(step + p) % 12] + std::to_string(3 + (step + p) / 12);
        text += "\n";
    }
    for (int bar = 0; bar < 200; ++bar) place += std::to_string(bar + 1) + " b" + std::to_string(bar % 8) + "\n";
    return text + "SECTION \"A\" bars=200\n" + place + "1-200 bassW\nEND OF SONG\n";
}

// The steps of the option: hash the MIDI file, read the sidecar, find every note's row, and the report with the trace
// instead of the one without.
int timing() {
    const std::string text = longChart();
    const auto built = chart::compileChart(text, chart::Dialect::Industrial);
    CHECK(built.ok());
    const auto side = chart::occurrenceSidecar(built.value(), text, chart::Dialect::Industrial);
    CHECK(side.ok());
    const std::string sidecarText = side->dump(1);
    const auto smf = midi::readSmf(built->smf);
    CHECK(smf.ok());
    midi::ImportReport imported;
    const auto song200 = midi::smfToComposition(smf.value(), imported);
    CHECK(song200.ok());
    const Composition& score = song200.value();
    const auto now = [] { return std::chrono::steady_clock::now(); };
    const auto ms = [](auto from, auto to) { return std::chrono::duration<double, std::milli>(to - from).count(); };
    double best = 0;
    for (int run = 0; run < 9; ++run) {
        const auto t0 = now();
        const LeadRepetitionReport plain = leadRepetition(score);
        const auto t1 = now();
        const auto sidecar = Json::parse(sidecarText);
        CHECK(sidecar.ok());
        const auto events = chart::rootEventsByMidiId(sidecar.value());
        const auto notes = chart::positionNotes(built->smf);
        CHECK(events.ok() && notes.ok() && sidecar.value()["midi_sha256"].asString() == sha256Hex(built->smf));
        std::map<std::tuple<std::string, Tick, int>, std::vector<std::string>> idAt;
        for (const auto& n : notes->first) idAt[{n.lane, static_cast<Tick>(n.onset * score.timeMap.ppq() / std::max(1, notes->second)), n.pitch}].push_back(n.midiId);
        std::map<StableId, std::string> roots;
        for (const auto& t : score.tracks)
            for (const auto& n : t.notes) {
                auto& ids = idAt[{t.name, n.start, n.pitch}];
                CHECK(!ids.empty());
                roots[n.id] = events->at(ids.back());
                ids.pop_back();
            }
        const LeadRepetitionReport traced = leadRepetition(score, roots);
        const auto t2 = now();
        CHECK(plain.leads.size() == 1 && traced.leads.size() == 1 && traced.leads[0].traced && traced.leads[0].bars == 200);
        const double added = ms(t1, t2) - ms(t0, t1);
        best = run == 0 ? added : std::min(best, added);
    }
    std::printf("the trace adds %.2f ms to a song of 200 bars (fastest of 9)\n", best);
#if defined(NDEBUG)
    CHECK(best < 50.0);
#endif
    std::printf("lead_repetition_trace_check: OK timing\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(lead_repetition_trace_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "timing") return timing();
    if (mode != "planted") {
        std::fprintf(stderr, "usage: lead_repetition_trace_check planted|timing\n");
        return 2;
    }
    std::vector<std::pair<int, std::string>> marked(8, {0, "leadV"}), loop, developed;
    for (int pass = 0; pass < 8; ++pass)
        for (int bar = 0; bar < 8; ++bar) {
            loop.push_back({bar, "p" + std::to_string(pass) + "b" + std::to_string(bar)});
            developed.push_back({bar + 8 * pass, "p" + std::to_string(pass) + "b" + std::to_string(bar)});
        }
    const Song m = song(marked), l = song(loop), d = song(developed);
    const LeadRepetitionReport rm = leadRepetition(m.c, m.roots), rl = leadRepetition(l.c, l.roots), rd = leadRepetition(d.c, d.roots);
    CHECK(markedOk(rm) && loopFilledOk(rl) && developedOk(rd));
    // Without the trace the marked song keeps its MG-1264 finding and output.
    const LeadRepetitionReport plain = leadRepetition(m.c);
    CHECK(countCode(plain, "melody.looping") == 1 && !plain.leads[0].traced);
    CHECK(leadRepetitionJson(plain).dump().find("traced") == std::string::npos);
    // Planted reports.
    int rejected = 0;
    LeadRepetitionReport p1 = rm;
    p1.findings = plain.findings;  // marked copies counted as looping
    rejected += markedOk(p1) ? 0 : 1;
    LeadRepetitionReport p2 = rd;
    p2.leads[0].loopFilled = true;  // a developed lead flagged
    rejected += developedOk(p2) ? 0 : 1;
    LeadRepetitionReport p3 = rl;
    p3.leads[0].loopFilled = false;  // a loop-filled lead not flagged
    p3.findings.clear();
    rejected += loopFilledOk(p3) ? 0 : 1;
    CHECK(rejected == 3);
    std::printf("lead_repetition_trace_check: OK planted (3 rejected)\n");
    return 0;
}
