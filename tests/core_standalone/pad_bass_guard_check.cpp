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
// Lead second read 2026-12-12 21:23:
//   7. a held 8-bar chord is not a stuck pad (wholeChord): no finding, returned byte for byte; judged as a line it is;
//   8. ambient_texture on Pad and drone_fifths on Bass are declared sustained: with the guard on those tracks are byte
//      for byte the guard-off tracks, and no repair names them;
//   9. an intended one-note bass (oneNoteRiff = {Bass}) is left alone: the Bass track equals the guard-off one;
//  10. every repair is named: a Pad or Bass section changes between guard on and off exactly when padBassRepairs has
//      an entry for it, and each entry names the engine, the bars inside the song and at least one reason.
// Lead 2026-12-12 21:36:
//  11. only the bars of the findings are repaired: a good held note before a stuck stretch comes back exactly.
// Lead 2026-12-13 00:53:
//  12. the repair leaves no stuck line beside the repaired bars: 38 for 8 bars then 41 for 4 good bars; afterwards no
//      finding over the 12 bars, the four 41s come back exactly, and the last repaired note before them is not 41.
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
    auto request = [](bool guard, const std::string& bass, const std::string& pad = std::string()) {
        ComposeRequest r;
        r.title = "Guard";
        r.preset = "pop";
        r.sections = {{"verse", "verse", 8, 0.5}, {"chorus", "chorus", 8, 0.8}};
        r.seed = 11;
        r.humanize = false;
        r.guardPadBass = guard;
        if (!bass.empty()) r.strategyOverride[TrackRole::Bass] = bass;
        if (!pad.empty()) r.strategyOverride[TrackRole::Pad] = pad;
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
            const bool wholeChord = t.role == TrackRole::Pad;
            if (!padBassFindings(in, g.timeMap, s.startBar, s.bars, wholeChord).empty())
                std::fprintf(stderr, "%s in %s still degenerate\n", t.name.c_str(), s.label.c_str());
            CHECK(padBassFindings(in, g.timeMap, s.startBar, s.bars, wholeChord).empty());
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

    // 7. a held chord is not a stuck pad.
    const std::vector<Note> chord{{0, ctx.barTick(0), 8 * bar, 50, 70}, {0, ctx.barTick(0), 8 * bar, 53, 70}, {0, ctx.barTick(0), 8 * bar, 57, 70}};
    CHECK(padBassFindings(chord, ctx.timeMap, 0, 8, true).empty());
    CHECK(!padBassFindings(chord, ctx.timeMap, 0, 8, false).empty());  // as single lines each note is held too long
    const auto keptChord = guardPadBassLine(chord, ctx, 0, 8, 36, 96, true);
    CHECK(keptChord.size() == chord.size());
    for (std::size_t i = 0; i < chord.size(); ++i)
        CHECK(keptChord[i].start == chord[i].start && keptChord[i].duration == chord[i].duration && keptChord[i].pitch == chord[i].pitch);

    // Per-track, per-section notes of a song, for the comparisons below.
    auto sectionNotes = [](const Composition& c, const Track& t, const Section& s) {
        std::vector<Note> in;
        const Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
        for (const auto& n : t.notes)
            if (n.start >= a && n.start < b) in.push_back(n);
        return in;
    };
    auto sameNotes = [](const std::vector<Note>& x, const std::vector<Note>& y) {
        if (x.size() != y.size()) return false;
        for (std::size_t k = 0; k < x.size(); ++k)
            if (x[k].start != y[k].start || x[k].duration != y[k].duration || x[k].pitch != y[k].pitch || x[k].velocity != y[k].velocity) return false;
        return true;
    };
    auto trackOf = [](const Composition& c, TrackRole role) -> const Track* {
        for (const auto& t : c.tracks)
            if (t.role == role) return &t;
        return nullptr;
    };

    // 8. sustained engines.
    CHECK(GeneratorRegistry::builtin().info("ambient_texture").value().sustained);
    CHECK(GeneratorRegistry::builtin().info("drone_fifths").value().sustained);
    CHECK(!GeneratorRegistry::builtin().info("contour_arch").value().sustained);
    ComposeReport droneRep;
    auto droneOn = composeSong(request(true, "drone_fifths", "ambient_texture"), &droneRep);
    auto droneOff = composeSong(request(false, "drone_fifths", "ambient_texture"));
    CHECK(droneOn.ok() && droneOff.ok());
    for (TrackRole role : {TrackRole::Pad, TrackRole::Bass}) {
        const Track* on = trackOf(droneOn.value(), role);
        const Track* off = trackOf(droneOff.value(), role);
        CHECK((on == nullptr) == (off == nullptr));
        if (on) {
            CHECK(sameNotes(on->notes, off->notes));
            CHECK(std::none_of(droneRep.padBassRepairs.begin(), droneRep.padBassRepairs.end(),
                               [&](const ComposeReport::PadBassRepair& r) { return r.track == on->name; }));
        }
    }

    // 9. an intended one-note bass.
    ComposeRequest riff = request(true, "");
    riff.oneNoteRiff = {TrackRole::Bass};
    auto riffOn = composeSong(riff);
    CHECK(riffOn.ok() && plain.ok());
    {
        const Track* on = trackOf(riffOn.value(), TrackRole::Bass);
        const Track* off = trackOf(plain.value(), TrackRole::Bass);
        CHECK(on && off && sameNotes(on->notes, off->notes));
    }

    // 10. every repair is named.
    for (const auto& t : g.tracks) {
        if (t.role != TrackRole::Pad && t.role != TrackRole::Bass) continue;
        const Track* off = nullptr;
        for (const auto& u : plain.value().tracks)
            if (u.name == t.name) off = &u;
        CHECK(off != nullptr);
        for (const auto& s : g.sections) {
            const bool changed = !sameNotes(sectionNotes(g, t, s), sectionNotes(plain.value(), *off, s));
            const auto it = std::find_if(rep.padBassRepairs.begin(), rep.padBassRepairs.end(),
                                         [&](const ComposeReport::PadBassRepair& r) { return r.track == t.name && r.section == s.label; });
            CHECK(changed == (it != rep.padBassRepairs.end()));
            if (it != rep.padBassRepairs.end()) {
                CHECK(!it->engine.empty() && !it->reasons.empty());
                CHECK(it->startBar == s.startBar && it->bars == s.bars);
                for (const auto& why : it->reasons) CHECK(why.rfind("pad_bass.", 0) == 0 && why.find(" bar ") != std::string::npos);
            }
        }
    }

    // 11. lead 2026-12-12 21:36: only the found bars are repaired. A 3-bar held note in bars 1-3 (which a whole-line
    //     repair would split at 2 bars) is followed by one pitch for 8 bars; the held note comes back exactly, and the
    //     line has no finding afterwards.
    {
        std::vector<Note> line{{0, ctx.barTick(0), 3 * bar, 43, 85}};
        for (int b = 3; b < 11; ++b) line.push_back({0, ctx.barTick(b), bar, 38, 90});
        const auto before = padBassFindings(line, ctx.timeMap, 0, 11);
        CHECK(has(before, "pad_bass.long_run"));
        for (const auto& x : before) CHECK(x.bar >= 1 && x.endBar > x.bar);
        const auto onlyFound = guardPadBassLine(line, ctx, 0, 11, low, high);
        CHECK(padBassFindings(onlyFound, ctx.timeMap, 0, 11).empty());
        CHECK(std::count_if(onlyFound.begin(), onlyFound.end(), [&](const Note& n) {
                  return n.start == ctx.barTick(0) && n.duration == 3 * bar && n.pitch == 43 && n.velocity == 85;
              }) == 1);
        CHECK(std::none_of(onlyFound.begin(), onlyFound.end(), [&](const Note& n) { return n.start > ctx.barTick(0) && n.start < ctx.barTick(3); }));
    }
    // 12. lead 2026-12-13 00:53: no stuck line next to the repaired bars.
    {
        std::vector<Note> line;
        for (int b = 0; b < 8; ++b) line.push_back({0, ctx.barTick(b), bar, 38, 90});
        for (int b = 8; b < 12; ++b) line.push_back({0, ctx.barTick(b), bar, 41, 80});
        CHECK(!padBassFindings(line, ctx.timeMap, 0, 12).empty());
        const auto repaired = guardPadBassLine(line, ctx, 0, 12, low, high);
        CHECK(padBassFindings(repaired, ctx.timeMap, 0, 12).empty());
        for (int b = 8; b < 12; ++b)
            CHECK(std::count_if(repaired.begin(), repaired.end(), [&](const Note& n) {
                      return n.start == ctx.barTick(b) && n.duration == bar && n.pitch == 41 && n.velocity == 80;
                  }) == 1);
        const Note* lastBefore = nullptr;
        for (const auto& n : repaired)
            if (n.start < ctx.barTick(8) && (!lastBefore || n.start > lastBefore->start)) lastBefore = &n;
        CHECK(lastBefore && lastBefore->pitch != 41);
        CHECK(covered(repaired) == covered(line));
    }
    std::printf("pad_bass_guard_check: OK\n");
    return 0;
}
