// MG-2996 Qt-free check: lead repetition with the written event of every note (marked repeats, loop-filled leads).
// Songs are built here (4/4, PPQ 480, one Lead track of 8 eighth-or-longer notes per bar). Mode planted: four wrong
// reports are rejected by the checkers (marked copies counted as looping; a developed lead flagged; a loop-filled lead
// not flagged; marked copies counted as different bars). Usage: lead_repetition_trace_check planted ; prints "lead_repetition_trace_check: OK planted (4 rejected)".
// Mode timing: SC-005 on a 200-bar chart song: the steps that `studio analyze --all` adds with --trace (hash of the MIDI file,
// sidecar, joining the notes to its rows, the traced lead report instead of the plain one) take under 50 ms. Measured in one
// process, because a whole `analyze --all` of 200 bars takes over a second and varies by more than the limit from run to run.
// The fastest of nine rounds counts; reading the files from disk is not included; a build without optimisation only prints the
// time. Prints "lead_repetition_trace_check: OK timing".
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
// different bars / bars written out again / the flag, with its finding
bool counts(const LeadRepetitionReport& r, int distinct, int unmarked, bool filled) {
    return r.leads.size() == 1 && r.leads[0].distinctBars == distinct && r.leads[0].unmarkedCopies == unmarked && r.leads[0].loopFilled == filled &&
           countCode(r, "melody.loop_filled") == (filled ? 1 : 0);
}
bool markedOk(const LeadRepetitionReport& r) { return counts(r, 1, 0, false) && countCode(r, "melody.looping") == 0 && r.leads[0].markedBarCopies == 7; }
bool developedOk(const LeadRepetitionReport& r) { return counts(r, 64, 0, false); }
bool loopFilledOk(const LeadRepetitionReport& r) { return counts(r, 8, 56, true) && r.leads[0].bars == 64; }
bool placedOk(const LeadRepetitionReport& r) { return counts(r, 8, 0, false) && r.leads[0].bars == 64; }  // an 8-bar block placed 8 times

// 200 bars of one 8-bar lead block, placed 25 times, over a bass note per bar.
std::string longChart() {
    const char* names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    const int shape[8] = {0, 2, 4, 7, 5, 4, 2, 0};
    std::string text = "SONG \"Trace\"\nTEMPO 100\nMETRE 4/4\nKEY C C# D D# E F F# G G# A A# B\nPAT bassW BASS len=0.9\nG x... .... .... .... : C1\n";
    for (int bar = 0; bar < 8; ++bar) {
        text += "PAT b" + std::to_string(bar) + " ARP len=0.9\nG x.x. x.xx x... x.x. :";
        for (int step : shape) {
            const int pitch = 48 + step + bar;
            text += " " + std::string(names[pitch % 12]) + std::to_string(pitch / 12 - 1);
        }
        text += "\n";
    }
    text += "SECTION \"A\" bars=200\n";
    for (int bar = 0; bar < 200; ++bar) text += std::to_string(bar + 1) + " b" + std::to_string(bar % 8) + "\n";
    return text + "1-200 bassW\nEND OF SONG\n";
}

double msSince(std::chrono::steady_clock::time_point t) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
}

int timing() {
    const std::string text = longChart();
    auto built = chart::compileChart(text, chart::Dialect::Industrial);
    if (!built.ok()) std::fprintf(stderr, "%s\n", built.error().message.c_str());
    CHECK(built.ok());
    auto side = chart::occurrenceSidecar(built.value(), text, chart::Dialect::Industrial);
    CHECK(side.ok());
    const std::string midi(built.value().smf.begin(), built.value().smf.end()), trace = side.value().dump(1);
    auto smf = midi::readSmf(built.value().smf);
    CHECK(smf.ok());
    midi::ImportReport report;
    auto song = midi::smfToComposition(smf.value(), report);
    CHECK(song.ok());
    double added = 1e9;
    for (int round = 0; round < 9; ++round) {
        const auto t0 = std::chrono::steady_clock::now();
        const std::string plain = leadRepetitionJson(leadRepetition(song.value())).dump();
        const double plainMs = msSince(t0);
        const auto t1 = std::chrono::steady_clock::now();
        auto roots = chart::writtenEventsByNote(song.value(), midi, trace);
        if (!roots.ok()) std::fprintf(stderr, "%s\n", roots.error().message.c_str());
        CHECK(roots.ok());
        const LeadRepetitionReport traced = leadRepetition(song.value(), roots.value());
        const std::string with = leadRepetitionJson(traced).dump();
        added = std::min(added, msSince(t1) - plainMs);
        CHECK(traced.leads.size() == 1 && traced.leads[0].traced && traced.leads[0].bars == 200 && with != plain);
    }
    std::printf("200 bars: --trace adds %.1f ms (limit 50)\n", added);
#if defined(NDEBUG)
    CHECK(added < 50.0);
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
    std::vector<std::pair<int, std::string>> marked(8, {0, "leadV"}), loop, developed, placed;
    for (int pass = 0; pass < 8; ++pass)
        for (int bar = 0; bar < 8; ++bar) {
            loop.push_back({bar, "p" + std::to_string(pass) + "b" + std::to_string(bar)});
            placed.push_back({bar, "b" + std::to_string(bar)});
            developed.push_back({bar + 8 * pass, "p" + std::to_string(pass) + "b" + std::to_string(bar)});
        }
    const Song m = song(marked), l = song(loop), d = song(developed), p = song(placed);
    const LeadRepetitionReport rm = leadRepetition(m.c, m.roots), rl = leadRepetition(l.c, l.roots), rd = leadRepetition(d.c, d.roots),
                               rp = leadRepetition(p.c, p.roots);
    CHECK(markedOk(rm) && loopFilledOk(rl) && developedOk(rd) && placedOk(rp));
    const std::string said = "56 of 64 sounding bars are written out again";
    CHECK(rl.findings.back().message == rl.leads[0].name + ": " + said && rl.findings.back().actual == said);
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
    LeadRepetitionReport p4 = rp;
    p4.leads[0].distinctBars = p4.leads[0].bars - p4.leads[0].unmarkedCopies;  // marked copies counted as different bars, as before
    rejected += placedOk(p4) ? 0 : 1;
    CHECK(rejected == 4);
    std::printf("lead_repetition_trace_check: OK planted (4 rejected)\n");
    return 0;
}
