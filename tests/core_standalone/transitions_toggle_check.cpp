// MG-1418 core.arrangement.transitions_toggle: the transitions switch of the song-from-source build
// (specs/1418-mg-1418-album-musician-interact). The MG-1066 hand source (locked Lead hook, Chords track, 4 two-bar
// chords, 4/4 at 480 PPQ: bar = 1920 ticks) built to 64 bars with a fill into "chorus" (bar 16) and a pickup into
// "final" (bar 40). Checks:
//   1. switch off: the MIDI file bytes equal the same plan with every join "none";
//   2. on against off: same chords; outside the two 4-beat windows the same notes on every track; only the on-song has
//      fill notes in Drums and a Transitions track;
//   3. planted failure (the off-song built with another seed): notes outside the windows differ, so the comparison of
//      check 2 rejects it;
//   4. the off-report names both joins as left out; diagnosing the off-song against its plan gives no finding;
//   5. a request whose switch is left at its default builds the same bytes as one set on explicitly.
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: transitions_toggle_check.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/arrange/song_from_source.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::arrange;
using T = TrackRole;

constexpr Tick kBar = 1920;  // independent tick table: 4/4 at 480 PPQ

std::string smfSha(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c))); }

Composition source() {
    Composition c;
    c.timeMap.setTempo(0, 100.0);
    Section s;
    s.label = "loop";
    s.startBar = 0;
    s.bars = 8;
    c.sections = {s};
    const int roots[] = {9, 5, 0, 7};  // Am F C G, two bars each
    const char* names[] = {"Am", "F", "C", "G"};
    for (int i = 0; i < 4; ++i) {
        ChordEvent e;
        e.start = i * 2 * kBar;
        e.duration = 2 * kBar;
        e.symbol = names[i];
        e.root = roots[i];
        e.pitchClasses = i == 0 ? std::vector<int>{9, 0, 4} : i == 1 ? std::vector<int>{5, 9, 0} : i == 2 ? std::vector<int>{0, 4, 7} : std::vector<int>{7, 11, 2};
        c.chords.push_back(e);
    }
    Track hook;
    hook.name = "Hook";
    hook.role = T::Lead;
    hook.channel = 0;
    hook.program = 81;
    hook.locked = true;
    const int line[] = {69, 72, 76, 74, 72, 69, 67, 69};
    for (int b = 0; b < 8; ++b)
        for (int q = 0; q < 2; ++q) {
            Note n{0, b * kBar + q * 960, 720, line[(b + q) % 8], 96};
            n.locked = true;
            hook.notes.push_back(n);
        }
    Track keys;
    keys.name = "Keys";
    keys.role = T::Chords;
    keys.channel = 1;
    keys.program = 4;
    for (int b = 0; b < 8; ++b)
        for (int pc : c.chords[static_cast<std::size_t>(b / 2)].pitchClasses) keys.notes.push_back(Note{0, b * kBar, kBar - 60, 60 + pc, 70});
    c.tracks = {hook, keys};
    return c;
}

SongFromSourceRequest brief(bool transitions) {
    SongFromSourceRequest r;
    r.source = source();
    r.preset = "synthwave";
    r.seed = 1;
    r.requestedBars = 64;
    r.sections = {
        {"intro", "intro", 8, 0.3, {T::Lead, T::Chords, T::Pad}, true, "none"},
        {"build", "build", 8, 0.55, {T::Lead, T::Chords, T::Pad, T::Drums, T::Bass}, true, "none"},
        {"chorus", "chorus", 16, 0.9, {T::Lead, T::Chords, T::Pad, T::Drums, T::Bass, T::Arpeggio}, true, transitions ? "fill" : "none"},
        {"break", "breakdown", 8, 0.4, {T::Chords, T::Pad, T::Bass}, true, "none"},
        {"final", "chorus", 24, 0.95, {T::Lead, T::Chords, T::Pad, T::Drums, T::Bass, T::Arpeggio}, true, transitions ? "pickup" : "none"},
    };
    return r;
}

int trackIndex(const Composition& c, const std::string& name) {
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (c.tracks[i].name == name) return static_cast<int>(i);
    return -1;
}
int roleIndex(const Composition& c, TrackRole r) {
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (c.tracks[i].role == r) return static_cast<int>(i);
    return -1;
}
void dump(const std::vector<analysis::Finding>& v) {
    for (const auto& f : v) std::fprintf(stderr, "finding %s: %s (%s)\n", f.code.c_str(), f.message.c_str(), analysis::locationText(f.location).c_str());
}

using Key = std::tuple<Tick, Tick, int, int>;

// Notes of every track outside the transition windows, by track name.
std::map<std::string, std::multiset<Key>> outsideWindows(const Composition& c) {
    const Tick fill0 = 16 * kBar - 4 * 480, fill1 = 16 * kBar, pick0 = 40 * kBar - 4 * 480, pick1 = 40 * kBar;
    std::map<std::string, std::multiset<Key>> out;
    for (const auto& t : c.tracks) {
        auto& keys = out[t.name];
        for (const auto& n : t.notes)
            if (!((n.start >= fill0 && n.start < fill1) || (n.start >= pick0 && n.start < pick1))) keys.insert({n.start, n.duration, n.pitch, n.velocity});
    }
    out.erase(kTransitionsTrack);  // its notes are all inside the pickup window (checked separately)
    return out;
}

}  // namespace

MG_TEST_MAIN(transitions_toggle_check) {
    const SongFromSourceRequest on = brief(true);
    SongFromSourceRequest off = brief(true);
    off.transitions = false;
    const SongFromSourceRequest none = brief(false);

    SongFromSourceReport offRep;
    auto a = songFromSource(on);
    auto b = songFromSource(off, &offRep);
    auto c = songFromSource(none);
    if (!a) std::fprintf(stderr, "%s\n", a.error().message.c_str());
    if (!b) std::fprintf(stderr, "%s\n", b.error().message.c_str());
    CHECK(a && b && c);

    // 1. off == the all-"none" plan, byte for byte.
    CHECK(smfSha(b.value()) == smfSha(c.value()));

    // 2. on against off: only the transition notes differ.
    CHECK(a.value().chords == b.value().chords);
    CHECK(outsideWindows(a.value()) == outsideWindows(b.value()));
    CHECK(trackIndex(b.value(), kTransitionsTrack) < 0);
    const int ti = trackIndex(a.value(), kTransitionsTrack);
    CHECK(ti >= 0 && !a.value().tracks[static_cast<std::size_t>(ti)].notes.empty());
    for (const auto& n : a.value().tracks[static_cast<std::size_t>(ti)].notes) CHECK(n.start >= 40 * kBar - 4 * 480 && n.end() <= 40 * kBar);
    const int da = roleIndex(a.value(), T::Drums), db = roleIndex(b.value(), T::Drums);
    CHECK(da >= 0 && db >= 0);
    std::multiset<Key> fillOn, fillOff;
    for (const auto& n : a.value().tracks[static_cast<std::size_t>(da)].notes)
        if (n.start >= 16 * kBar - 4 * 480 && n.start < 16 * kBar) fillOn.insert({n.start, n.duration, n.pitch, n.velocity});
    for (const auto& n : b.value().tracks[static_cast<std::size_t>(db)].notes)
        if (n.start >= 16 * kBar - 4 * 480 && n.start < 16 * kBar) fillOff.insert({n.start, n.duration, n.pitch, n.velocity});
    CHECK(fillOn != fillOff);  // the fill replaced the plain drums of its window only when on

    // 3. planted failure: a "switch" that rebuilds with another seed changes notes outside the windows.
    SongFromSourceRequest planted = off;
    planted.seed = 2;
    auto p = songFromSource(planted);
    CHECK(p);
    CHECK(outsideWindows(a.value()) != outsideWindows(p.value()));

    // 4. the report names both joins; the off-song has no finding against its plan.
    const auto has = [&](const std::string& line) { return std::find(offRep.notes.begin(), offRep.notes.end(), line) != offRep.notes.end(); };
    CHECK(has("section chorus: fill left out (transitions off)"));
    CHECK(has("section final: pickup left out (transitions off)"));
    auto findings = diagnoseArrangement(b.value(), off);
    dump(findings);
    CHECK(findings.empty());

    // 5. the default is on.
    SongFromSourceRequest explicitOn = brief(true);
    explicitOn.transitions = true;
    auto e = songFromSource(explicitOn);
    CHECK(e && smfSha(e.value()) == smfSha(a.value()));

    std::printf("transitions_toggle_check: OK\n");
    return 0;
}
