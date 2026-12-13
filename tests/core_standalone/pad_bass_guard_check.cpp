// MG-1544 backlog.cap_0182.ac02_pad_bass_degeneracy_guard: pad and bass lines never hold one pitch for more than 4 bars,
// or one pitch over an 8-bar window, unless a pedal is asked for (specs/1544-mg-1544-generation-engines-musician-guard).
// Checks:
//   1. planted: one bass pitch held as whole notes for 8 bars -> both findings;
//   2. the repair removes every finding, keeps the time covered, the velocities and the register;
//   3. a line changing pitch every bar has no finding and is returned unchanged;
//   4. a sustained 8-bar note (one start) is a long run; after repair no finding;
//   5. song: pop with bass_pedal on bass is left alone even with the guard on; with the guard on and the default bass,
//      no Pad or Bass section has a finding; with it off the song equals a second plain request (deterministic);
//   6. an empty line has no finding.
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: pad_bass_guard_check.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"
#include "midigenesis/generators/song.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {

bool has(const std::vector<PadBassFinding>& f, const std::string& code) {
    return std::any_of(f.begin(), f.end(), [&](const PadBassFinding& x) { return x.code == code; });
}

Tick covered(const std::vector<Note>& v) {
    Tick sum = 0;
    for (const auto& n : v) sum += n.duration;
    return sum;
}

}  // namespace

MG_TEST_MAIN(pad_bass_guard_check) {
    Context ctx = catalogFixtureContext();  // D minor, 4/4, 8 bars
    const Tick bar = ctx.barTick(1) - ctx.barTick(0);
    CHECK(bar > 0);
    const int low = 31, high = 55;

    // 1. stuck line.
    std::vector<Note> stuck;
    for (int b = 0; b < 8; ++b) stuck.push_back({0, ctx.barTick(b), bar, 38, 90});
    const auto f = padBassFindings(stuck, ctx.timeMap, 0, 8);
    CHECK(has(f, "pad_bass.long_run"));
    CHECK(has(f, "pad_bass.single_pitch_window"));

    // 2. repaired.
    const auto fixed = guardPadBassLine(stuck, ctx, 0, 8, low, high);
    if (!padBassFindings(fixed, ctx.timeMap, 0, 8).empty()) std::fprintf(stderr, "repair left a finding\n");
    CHECK(padBassFindings(fixed, ctx.timeMap, 0, 8).empty());
    CHECK(covered(fixed) == covered(stuck));
    for (const auto& n : fixed) CHECK(n.pitch >= low && n.pitch <= high && n.velocity == 90 && n.duration > 0);

    // 3. moving line untouched.
    std::vector<Note> moving;
    for (int b = 0; b < 8; ++b) moving.push_back({0, ctx.barTick(b), bar, b % 2 ? 41 : 38, 90});
    CHECK(padBassFindings(moving, ctx.timeMap, 0, 8).empty());
    const auto same = guardPadBassLine(moving, ctx, 0, 8, low, high);
    CHECK(same.size() == moving.size());
    for (std::size_t i = 0; i < same.size(); ++i) CHECK(same[i].pitch == moving[i].pitch && same[i].start == moving[i].start);

    // 4. one sustained note.
    const std::vector<Note> held{{0, ctx.barTick(0), 8 * bar, 38, 80}};
    CHECK(has(padBassFindings(held, ctx.timeMap, 0, 8), "pad_bass.long_run"));
    const auto split = guardPadBassLine(held, ctx, 0, 8, low, high);
    CHECK(split.size() >= 4);
    CHECK(covered(split) == 8 * bar);
    CHECK(padBassFindings(split, ctx.timeMap, 0, 8).empty());

    // 5. songs.
    auto request = [](bool guard, const std::string& bass) {
        ComposeRequest r;
        r.title = "Guard";
        r.preset = "pop";
        r.sections = {{"verse", "verse", 8, 0.5}, {"chorus", "chorus", 8, 0.8}};
        r.seed = 11;
        r.humanize = false;
        r.guardPadBass = guard;
        if (!bass.empty()) r.strategyOverride[TrackRole::Bass] = bass;
        return r;
    };
    ComposeReport rep;
    auto guarded = composeSong(request(true, ""), &rep);
    if (!guarded) std::fprintf(stderr, "%s: %s\n", guarded.error().code.c_str(), guarded.error().message.c_str());
    CHECK(guarded.ok());
    const Composition& g = guarded.value();
    for (const auto& t : g.tracks) {
        if (t.role != TrackRole::Pad && t.role != TrackRole::Bass) continue;
        for (const auto& s : g.sections) {
            std::vector<Note> in;
            const Tick a = g.timeMap.barToTick(s.startBar), b = g.timeMap.barToTick(s.startBar + s.bars);
            for (const auto& n : t.notes)
                if (n.start >= a && n.start < b) in.push_back(n);
            if (!padBassFindings(in, g.timeMap, s.startBar, s.bars).empty())
                std::fprintf(stderr, "%s in %s still degenerate\n", t.name.c_str(), s.label.c_str());
            CHECK(padBassFindings(in, g.timeMap, s.startBar, s.bars).empty());
        }
    }
    ComposeReport pedalRep;
    auto pedal = composeSong(request(true, "bass_pedal"), &pedalRep);
    CHECK(pedal.ok());
    CHECK(std::none_of(pedalRep.notes.begin(), pedalRep.notes.end(),
                       [](const std::string& n) { return n.find("Bass degenerate line repaired") != std::string::npos; }));
    auto plain = composeSong(request(false, ""));
    auto plain2 = composeSong(request(false, ""));
    CHECK(plain.ok() && plain2.ok());
    CHECK(plain.value().tracks.size() == plain2.value().tracks.size());
    for (std::size_t i = 0; i < plain.value().tracks.size(); ++i) {
        const auto& x = plain.value().tracks[i].notes;
        const auto& y = plain2.value().tracks[i].notes;
        CHECK(x.size() == y.size());
        for (std::size_t k = 0; k < x.size(); ++k) CHECK(x[k].start == y[k].start && x[k].pitch == y[k].pitch);
    }

    // 6. empty.
    CHECK(padBassFindings({}, ctx.timeMap, 0, 8).empty());

    std::printf("pad_bass_guard_check: OK\n");
    return 0;
}
