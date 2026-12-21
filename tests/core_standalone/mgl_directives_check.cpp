// MG-637 Qt-free plan directive check: ENERGY a TO b, VARIATION and DEVELOPMENT change the compiled score (exact oracles
// for the realization functions, with/without compiles), VOICING, unplayed CADENCE and every no-effect case warn
// (mgl.compile.no_effect) in compile and preview and as lint.directive.no_effect, locked base notes stay exact, and a
// plan without the realized directives keeps its pinned MIDI hash. Links only mg_core; every preset incl. core-only.
// Usage: mgl_directives_check <tests/fixtures> ; prints "mgl_directives_check: OK" on success.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/preview.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::mgl;

namespace {

// MG-616/MG-620 pin: tests/fixtures/round5/pre-repair/pop_bright_window.mgl, seed 1 (no ENERGY TO, VARIATION, DEVELOPMENT
// or TENSION). Its CADENCE HALF is realized since research mismatch item 14, but the engines' notes on that cadence
// chord already meet it, so its MIDI is unchanged.
const char* kPopMidiSha = "3f25f949a6883c7cdf56741a9eec287867c77c84bb2363db0ed905c995774e4e";
// Version 2 (MG-894): the plan's sections carry ENERGY other than 0.5, so the section ENERGY velocity factor
// (0.6 + 0.4 e) / 0.8 now scales their velocities; pitches, onsets and lengths are unchanged. Version 1 above is kept.
const char* kPopMidiShaMg894 = "84bda9f423d57abe944cd58cdb4f1a5e768630a2f09f68d17d025002a989d63c";

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    std::string s = ss.str();
    std::erase(s, '\r');
    return s;
}

std::optional<Document> parse(const std::string& text) {
    auto r = parseAny(text);
    if (!r.ok()) {
        for (const auto& d : r.diagnostics) std::fprintf(stderr, "%s\n", formatDiagnostic(d).c_str());
        return std::nullopt;
    }
    return *r.document;
}

CompileResult run(const std::string& text, std::uint64_t seed = 1, const Composition* base = nullptr, int soundRules = 2) {
    auto d = parse(text);
    if (!d) return {};
    CompileOptions o;
    o.seed = seed;
    o.base = base;
    o.soundRules = soundRules;
    auto r = compile(*d, o);
    if (!r.ok())
        for (const auto& x : r.diagnostics) std::fprintf(stderr, "%s\n", formatDiagnostic(x).c_str());
    return r;
}

std::string scoreSha(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c))); }

std::size_t count(const std::vector<Diagnostic>& ds, const std::string& code, const std::string& path) {
    return static_cast<std::size_t>(std::count_if(ds.begin(), ds.end(), [&](const Diagnostic& d) {
        return d.code == code && d.path == path && (code != kNoEffectCode || d.severity == Severity::Warning);
    }));
}

std::size_t countAll(const std::vector<Diagnostic>& ds, const std::string& code) {
    return static_cast<std::size_t>(std::count_if(ds.begin(), ds.end(), [&](const Diagnostic& d) { return d.code == code; }));
}

Note mk(Tick start, int pitch, int vel = 90) {
    Note n;
    n.start = start;
    n.duration = 240;
    n.pitch = pitch;
    n.velocity = vel;
    return n;
}

std::vector<int> pitches(const std::vector<ThemeItem>& v) {
    std::vector<int> out;
    for (const auto& [p, len] : v) out.push_back(p.value_or(-1));
    return out;
}

const std::string kHead = "MGL 1\nKEY C_MAJOR\nTEMPO 100\n";

}  // namespace

MG_TEST_MAIN_ARGS(mgl_directives_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: mgl_directives_check <tests/fixtures>\n");
        return 2;
    }
    const fs::path fixtures = argv[1];
    const KeySignature cMajor{0, "major"};

    // ---- FR-001 energy ramp: exact oracle ----
    {
        std::vector<Note> v = {mk(0, 60), mk(500, 60), mk(999, 60)};
        applyEnergyRamp(v, 0, 1000, 0.2, 0.8);
        CHECK(v[0].velocity == 90);                                                         // start unchanged
        CHECK(v[1].velocity == static_cast<int>(std::lround(90.0 * 0.8 / 0.68)));         // e = 0.5
        CHECK(v[2].velocity > v[1].velocity && v[2].velocity <= 127);
        std::vector<Note> same = {mk(0, 60), mk(500, 60)};
        applyEnergyRamp(same, 0, 1000, 0.5, 0.5);
        CHECK(same[1].velocity == 90);
        std::vector<Note> loud = {mk(990, 60, 127)};
        applyEnergyRamp(loud, 0, 1000, 0.0, 1.0);
        CHECK(loud[0].velocity == 127);  // clamped
        std::vector<Note> fall = {mk(990, 60, 2)};
        applyEnergyRamp(fall, 0, 1000, 1.0, 0.0);
        CHECK(fall[0].velocity >= 1);
    }

    // ---- FR-002 variation: exact oracle ----
    {
        ChordEvent cmaj;
        cmaj.start = 0;
        cmaj.duration = 100000;
        cmaj.root = 0;
        cmaj.pitchClasses = {0, 4, 7};
        std::vector<Note> v;
        for (int i = 0; i < 8; ++i) v.push_back(mk(i * 480, 60));
        applyVariation(v, 1.0, false, {cmaj}, cMajor, 36, 84, RandomStream(7).substream("t"));
        int moved = 0;
        for (const auto& n : v) {
            if (n.pitch == 60) continue;
            ++moved;
            CHECK(n.pitch == 64);  // nearest other chord tone within 7 semitones
        }
        CHECK(moved == 4);  // round(0.5 * 1.0 * 8)
        std::vector<Note> again;
        for (int i = 0; i < 8; ++i) again.push_back(mk(i * 480, 60));
        applyVariation(again, 1.0, false, {cmaj}, cMajor, 36, 84, RandomStream(7).substream("t"));
        CHECK(again == v);  // deterministic
        // register respected: E4 above the register, G3 (55) is the only chord tone left
        std::vector<Note> low;
        for (int i = 0; i < 4; ++i) low.push_back(mk(i * 480, 60));
        applyVariation(low, 1.0, false, {cmaj}, cMajor, 50, 62, RandomStream(3));
        for (const auto& n : low) CHECK(n.pitch == 60 || n.pitch == 55);
        // no chord: scale tones (C major); never a same-start duplicate
        std::vector<Note> chord = {mk(0, 60), mk(0, 62)};
        applyVariation(chord, 1.0, false, {}, cMajor, 36, 84, RandomStream(1));
        CHECK(chord[0].pitch != chord[1].pitch);
        // drums: velocity spread at most round(20 * v), pitches unchanged
        std::vector<Note> drums;
        for (int i = 0; i < 16; ++i) drums.push_back(mk(i * 120, 36, 100));
        applyVariation(drums, 0.5, true, {}, cMajor, 0, 127, RandomStream(5));
        bool anyVel = false;
        for (const auto& n : drums) {
            CHECK(n.pitch == 36 && n.velocity >= 90 && n.velocity <= 110);
            anyVel = anyVel || n.velocity != 100;
        }
        CHECK(anyVel);
        std::vector<Note> none = {mk(0, 60)};
        applyVariation(none, 0.0, false, {cmaj}, cMajor, 0, 127, RandomStream(5));
        CHECK(none[0].pitch == 60);
    }

    // ---- FR-003 development: exact oracle per value ----
    {
        const std::vector<ThemeItem> t = {{72, 480}, {76, 480}, {79, 480}};
        for (const char* d : {"none", "inversion", "retrograde", "retrograde_inversion", "augmentation", "diminution", "fragmentation"})
            CHECK_MSG(developStatement(t, d, 0, cMajor) == t, d);  // first statement as written
        CHECK(developStatement(t, "none", 1, cMajor) == t);
        CHECK((pitches(developStatement(t, "inversion", 1, cMajor)) == std::vector<int>{72, 69, 65}));
        CHECK((pitches(developStatement(t, "retrograde", 1, cMajor)) == std::vector<int>{79, 76, 72}));
        CHECK((pitches(developStatement(t, "retrograde_inversion", 1, cMajor)) == std::vector<int>{65, 69, 72}));
        const auto aug = developStatement(t, "augmentation", 1, cMajor);
        CHECK(aug.size() == 3 && aug[0].second == 960 && aug[2].second == 960 && pitches(aug) == pitches(t));
        const auto dim = developStatement(t, "diminution", 3, cMajor);
        CHECK(dim.size() == 3 && dim[0].second == 240);
        CHECK((pitches(developStatement(t, "fragmentation", 1, cMajor)) == std::vector<int>{72, 76}));
        CHECK(developStatement(t, "sequential", 0, cMajor) == t);
        CHECK((pitches(developStatement(t, "sequential", 1, cMajor)) == std::vector<int>{74, 77, 81}));
        CHECK((pitches(developStatement(t, "sequential", 2, cMajor)) == std::vector<int>{76, 79, 83}));
        CHECK(developStatement(t, "sequential", 3, cMajor) == t);
        const std::vector<ThemeItem> rest = {{std::nullopt, 480}, {72, 1}};
        CHECK(developStatement(rest, "diminution", 1, cMajor)[1].second == 1);  // at least one tick
        const std::vector<ThemeItem> high = {{60, 480}, {127, 480}};
        for (const auto& p : pitches(developStatement(high, "sequential", 2, cMajor))) CHECK(p >= 0 && p <= 127);
    }

    // ---- compile: each realized directive changes the score; plans without them do not ----
    const std::string engineTrack = "TRACK B { ENGINE bass_octave; ROLE BASS; REGISTER E1..E3 }\n";
    {
        auto with = run(kHead + "SECTION S 4 BARS { ENERGY 0.2 TO 0.8 }\nHARMONY { C | F | G | C }\n" + engineTrack);
        auto alt = run(kHead + "SECTION S 4 BARS { ENERGY 0.2 }\nHARMONY { C | F | G | C }\n" + engineTrack);
        CHECK(with.ok() && alt.ok());
        const auto& a = with.composition->tracks.at(0).notes;
        const auto& b = alt.composition->tracks.at(0).notes;
        CHECK(a.size() == b.size() && !a.empty());
        bool louder = false;
        for (std::size_t i = 0; i < a.size(); ++i) {
            CHECK(a[i].pitch == b[i].pitch && a[i].start == b[i].start && a[i].velocity >= b[i].velocity);
            louder = louder || a[i].velocity > b[i].velocity;
        }
        CHECK(louder);
        CHECK(countAll(with.diagnostics, "mgl.compile.unrealized") == 0);
    }
    {
        const std::string varPlan = kHead + "SECTION S 4 BARS\nHARMONY { C | F | G | C }\nTRACK B { ENGINE bass_octave; ROLE BASS; REGISTER E1..E3; VARIATION 0.8 }\n";
        auto with = run(varPlan);
        auto again = run(varPlan);
        auto alt = run(kHead + "SECTION S 4 BARS\nHARMONY { C | F | G | C }\n" + engineTrack);
        CHECK(with.ok() && alt.ok() && again.ok());
        CHECK(scoreSha(*with.composition) != scoreSha(*alt.composition));
        CHECK(scoreSha(*with.composition) == scoreSha(*again.composition));  // SC-004
        for (const auto& n : with.composition->tracks.at(0).notes) CHECK(n.pitch >= 28 && n.pitch <= 52);  // E1..E3
        // IN override value wins; IN MUTE: no notes, warning
        auto ov = run(kHead + "SECTION S 4 BARS\nHARMONY { C | F | G | C }\nTRACK B { ENGINE bass_octave; ROLE BASS; REGISTER E1..E3; IN S { VARIATION 0.8 } }\n");
        CHECK(ov.ok() && scoreSha(*ov.composition) == scoreSha(*with.composition));
    }
    {
        const std::string theme = "THEME M { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4";
        for (const char* d : {"SEQUENTIAL", "INVERSION", "RETROGRADE", "RETROGRADE_INVERSION", "AUGMENTATION", "DIMINUTION", "FRAGMENTATION"}) {
            auto with = run(kHead + "SECTION S 2 BARS\n" + theme + "; DEVELOPMENT " + d + " }\nTRACK L { ROLE LEAD; THEME M }\n");
            auto alt = run(kHead + "SECTION S 2 BARS\n" + theme + " }\nTRACK L { ROLE LEAD; THEME M }\n");
            CHECK_MSG(with.ok() && alt.ok(), d);
            CHECK_MSG(scoreSha(*with.composition) != scoreSha(*alt.composition), d);
            CHECK_MSG(count(with.diagnostics, kNoEffectCode, "/themes/0/development") == 0, d);
            // first statement (bar 1) as written
            for (std::size_t i = 0; i < 3; ++i) CHECK_MSG(with.composition->tracks[0].notes[i] == alt.composition->tracks[0].notes[i], d);
        }
    }

    // ---- FR-004/FR-005/FR-006: no-effect warnings in compile, preview and lint ----
    {
        const std::string plan = kHead +
                                 "SECTION A 1 BARS { ENERGY 0.5 TO 0.5 }\n"
                                 "SECTION B 1 BARS\n"
                                 "HARMONY { I | V; VOICING DROP2; CADENCE HALF }\n"
                                 "THEME W { MOTIF C5; RHYTHM 1/1; DEVELOPMENT INVERSION }\n"
                                 "THEME N { MOTIF C5; DEVELOPMENT NONE }\n"
                                 "THEME U { MOTIF D5; DEVELOPMENT RETROGRADE }\n"
                                 "TRACK E { ENGINE bass_octave; ROLE BASS; REGISTER E1..E3; VARIATION 0; IN B { MUTE; VARIATION 0.5 } }\n"
                                 "TRACK T { ROLE LEAD; THEME W; VARIATION 0.4 }\n"
                                 "TRACK X { ROLE LEAD; THEME N; SECTIONS A }\n";
        const std::vector<std::string> paths = {"/sections/0/energy_to", "/harmonies/0/voicing",      "/harmonies/0/cadences", "/themes/0/development",
                                                "/themes/1/development", "/themes/2/development",     "/tracks/0/variation",   "/tracks/0/overrides/0/variation",
                                                "/tracks/1/variation"};
        auto r = run(plan);
        CHECK(r.ok());
        for (const auto& p : paths) CHECK_MSG(count(r.diagnostics, kNoEffectCode, p) == 1, "compile " + p);
        CHECK(countAll(r.diagnostics, kNoEffectCode) == paths.size());
        auto doc = parse(plan);
        CHECK(doc.has_value());
        auto pv = previewCompile(*doc);
        CHECK(pv.ok);
        for (const auto& p : paths) CHECK_MSG(count(pv.diagnostics, kNoEffectCode, p) == 1, "preview " + p);
        const auto lint = lintPlan(*doc);
        CHECK(std::find(lintRules().begin(), lintRules().end(), "lint.directive.no_effect") != lintRules().end());
        for (const auto& p : paths) {
            const auto n = std::count_if(lint.findings.begin(), lint.findings.end(),
                                         [&](const LintFinding& f) { return f.rule == "lint.directive.no_effect" && f.path == p && f.severity == Severity::Warning; });
            CHECK_MSG(n == 1, "lint " + p);
        }
        // realized directives used where they act: no warning
        auto ok = run(kHead + "SECTION S 2 BARS { ENERGY 0.2 TO 0.9 }\nTHEME M { MOTIF C5 E5; DEVELOPMENT RETROGRADE }\nTRACK L { ROLE LEAD; THEME M }\n" + engineTrack);
        CHECK(ok.ok() && countAll(ok.diagnostics, kNoEffectCode) == 0);
        // validation errors: no directive warnings
        auto bad = parse(kHead + "SECTION S 1 BARS { ENERGY 0.5 TO 0.5 }\nHARMONY { C; VOICING OPEN }\nTRACK B { ENGINE no_such_engine }\n");
        CHECK(bad.has_value());
        auto bpv = previewCompile(*bad);
        CHECK(!bpv.ok && countAll(bpv.diagnostics, kNoEffectCode) == 0);
    }

    // ---- FR-011: locked base notes stay exact ----
    {
        const std::string plain = kHead + "SECTION S 4 BARS { ENERGY 0.2 }\nHARMONY { C | F | G | C }\n" + engineTrack;
        auto first = run(plain);
        CHECK(first.ok());
        Composition base = *first.composition;
        std::vector<Note> locked;
        for (std::size_t i = 0; i < base.tracks[0].notes.size(); i += 2) {
            base.tracks[0].notes[i].locked = true;
            locked.push_back(base.tracks[0].notes[i]);
        }
        auto second = run(kHead + "SECTION S 4 BARS { ENERGY 0.2 TO 1 }\nHARMONY { C | F | G | C }\nTRACK B { ENGINE bass_octave; ROLE BASS; REGISTER E1..E3; VARIATION 1 }\n", 1, &base);
        CHECK(second.ok());
        for (const auto& l : locked) CHECK(std::find(second.composition->tracks[0].notes.begin(), second.composition->tracks[0].notes.end(), l) != second.composition->tracks[0].notes.end());
    }

    // ---- FR-010: a pinned plan without the realized directives keeps its MIDI ----
    {
        const std::string pop = readFile(fixtures / "round5" / "pre-repair" / "pop_bright_window.mgl");
        CHECK(!pop.empty());
        auto r = run(pop, 1, nullptr, 1);  // sound rules 1: the pin is from before MG-2796
        CHECK(r.ok());
        const std::string sha = scoreSha(*r.composition);
        CHECK_MSG(sha == kPopMidiShaMg894, "pop MIDI sha " + sha);
        CHECK(sha != kPopMidiSha);  // MG-894: the section ENERGY factor changed this plan's velocities (version 1 kept)
        CHECK(countAll(r.diagnostics, kNoEffectCode) == 0);  // its CADENCE HALF is played by ENGINE tracks
    }

    std::puts("mgl_directives_check: OK");
    return 0;
}
