// MG-637 follow-up (research paper/code mismatch item 14): section TENSION and harmony CADENCE are realized in the
// notes of ENGINE cells. TENSION: exact oracle for applyTension (dynamics and the tension-tone / stable-tone share),
// and a measured effect on the MG-262 tonal tension proxy (tonalTensionCurve, tension.curve_correlation) over fixed
// seeds; TENSION 0.5 and a plan without TENSION compile to the same MIDI. CADENCE: authentic, half, plagal and
// deceptive goals shape the cadence chord's melody arrival, its approach and the bass root over several seeds, and
// the no-effect warning only remains where no engine plays the cadence bar. Qt-free; every preset incl. core-only.
// Usage: mgl_tension_cadence_check ; prints "mgl_tension_cadence_check: OK" on success.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::mgl;

namespace {

CompileResult run(const std::string& text, std::uint64_t seed = 1) {
    auto r = parseAny(text);
    if (!r.ok()) {
        for (const auto& d : r.diagnostics) std::fprintf(stderr, "%s\n", formatDiagnostic(d).c_str());
        return {};
    }
    CompileOptions o;
    o.seed = seed;
    auto c = compile(*r.document, o);
    if (!c.ok())
        for (const auto& x : c.diagnostics) std::fprintf(stderr, "%s\n", formatDiagnostic(x).c_str());
    return c;
}

std::string scoreSha(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c))); }

std::size_t count(const std::vector<mgl::Diagnostic>& ds, const std::string& code, const std::string& path) {
    return static_cast<std::size_t>(std::count_if(ds.begin(), ds.end(), [&](const mgl::Diagnostic& d) { return d.code == code && d.path == path; }));
}

Note mk(Tick start, int pitch, int vel = 90, Tick dur = 240) {
    Note n;
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = vel;
    return n;
}

int pc(int p) { return ((p % 12) + 12) % 12; }

double meanTension(const Composition& c) {
    const auto w = analysis::tonalTensionCurve(c);
    double s = 0;
    for (const auto& x : w) s += x.tension;
    return w.empty() ? 0.0 : s / double(w.size());
}

double meanVelocity(const Composition& c) {
    double s = 0;
    std::size_t n = 0;
    for (const auto& t : c.tracks)
        for (const auto& x : t.notes) { s += x.velocity; ++n; }
    return n ? s / double(n) : 0.0;
}

std::optional<double> curveCorrelation(const Composition& c) {
    for (const auto& v : analysis::computeExtendedMetrics(c))
        if (v.id == "tension.curve_correlation" && !v.unknown) return v.raw;
    return std::nullopt;
}

const Track* track(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

const std::string kHead = "MGL 1\nKEY C_MAJOR\nTEMPO 100\n";
const std::string kTracks =
    "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER G1..G3 }\n"
    "TRACK KEYS { ENGINE comp_broken; ROLE PIANO }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE LEAD }\n"
    "TRACK PAD { ENGINE pad_voice_led; ROLE PAD }\n";

std::string tensionPlan(const std::string& a, const std::string& b, const std::string& c) {
    const auto item = [](const std::string& t) { return t.empty() ? std::string() : " { TENSION " + t + " }"; };
    return kHead + "SECTION A 4 BARS" + item(a) + "\nSECTION B 4 BARS" + item(b) + "\nSECTION C 4 BARS" + item(c) +
           "\nHARMONY { I | IV | V | I }\n" + kTracks;
}

}  // namespace

MG_TEST_MAIN(mgl_tension_cadence_check) {
    const KeySignature cMajor{0, "major"};
    ChordEvent cmaj;
    cmaj.start = 0;
    cmaj.duration = 100000;
    cmaj.root = 0;
    cmaj.pitchClasses = {0, 4, 7};

    // ---- TENSION: exact oracle ----
    {
        // 0.5 is neutral: nothing changes
        std::vector<Note> v;
        for (int i = 0; i < 8; ++i) v.push_back(mk(i * 480, 60 + (i % 2) * 2));
        const auto orig = v;
        applyTension(v, 0.5, TrackRole::Lead, {cmaj}, cMajor, 36, 96, RandomStream(1));
        CHECK(v == orig);
        // high tension: velocity x (1 + 0.3 (t - 0.5)); round(0.5 * a * n) notes move to a tension tone (scale tone
        // outside the sounding chord and the tonic triad) within 2 semitones
        std::vector<Note> hi;
        for (int i = 0; i < 8; ++i) hi.push_back(mk(i * 480, 60));
        applyTension(hi, 1.0, TrackRole::Lead, {cmaj}, cMajor, 36, 96, RandomStream(7).substream("t"));
        int moved = 0;
        for (const auto& n : hi) {
            CHECK(n.velocity == static_cast<int>(std::lround(90.0 * (1.0 + 0.3 * 0.5))));
            if (n.pitch == 60) continue;
            ++moved;
            CHECK(n.pitch == 62 || n.pitch == 59);  // D or B: nearest scale tones outside C-E-G
        }
        CHECK(moved == 4);  // round(0.5 * 1.0 * 8)
        std::vector<Note> again;
        for (int i = 0; i < 8; ++i) again.push_back(mk(i * 480, 60));
        applyTension(again, 1.0, TrackRole::Lead, {cmaj}, cMajor, 36, 96, RandomStream(7).substream("t"));
        CHECK(again == hi);  // deterministic
        // low tension: softer, unstable notes move to the nearest stable tone (chord tone in the tonic triad)
        std::vector<Note> lo;
        for (int i = 0; i < 8; ++i) lo.push_back(mk(i * 480, 62));
        applyTension(lo, 0.0, TrackRole::Lead, {cmaj}, cMajor, 36, 96, RandomStream(3));
        int stable = 0;
        for (const auto& n : lo) {
            CHECK(n.velocity == static_cast<int>(std::lround(90.0 * (1.0 + 0.3 * -0.5))));
            if (n.pitch == 62) continue;
            ++stable;
            CHECK(n.pitch == 60 || n.pitch == 64);
        }
        CHECK(stable == 4);
        // drums: dynamics only
        std::vector<Note> drums;
        for (int i = 0; i < 4; ++i) drums.push_back(mk(i * 240, 36, 100));
        applyTension(drums, 1.0, TrackRole::Drums, {}, cMajor, 0, 127, RandomStream(1));
        for (const auto& n : drums) CHECK(n.pitch == 36 && n.velocity == 115);
        // bass: notes on a chord onset keep their pitch (the root stays under the harmony)
        std::vector<Note> bass = {mk(0, 36), mk(480, 36), mk(960, 36), mk(1440, 36)};
        applyTension(bass, 1.0, TrackRole::Bass, {cmaj}, cMajor, 24, 60, RandomStream(2));
        CHECK(bass[0].pitch == 36);
        // velocity clamps and register limits
        std::vector<Note> loud = {mk(0, 60, 127)};
        applyTension(loud, 1.0, TrackRole::Lead, {cmaj}, cMajor, 60, 60, RandomStream(1));
        CHECK(loud[0].velocity == 127 && loud[0].pitch == 60);
    }

    // ---- TENSION: compile and the measured tonal tension proxy over fixed seeds ----
    {
        // TENSION 0.5 is neutral: same MIDI as a plan without TENSION
        auto none = run(tensionPlan("", "", ""), 3);
        auto mid = run(tensionPlan("0.5", "0.5", "0.5"), 3);
        CHECK(none.ok() && mid.ok());
        CHECK(scoreSha(*none.composition) == scoreSha(*mid.composition));

        double sumLo = 0, sumNone = 0, sumHi = 0, vLo = 0, vHi = 0, vNone = 0;
        const int seeds = 8;
        for (int s = 1; s <= seeds; ++s) {
            auto lo = run(tensionPlan("0.1", "0.1", "0.1"), static_cast<std::uint64_t>(s));
            auto base = run(tensionPlan("", "", ""), static_cast<std::uint64_t>(s));
            auto hi = run(tensionPlan("0.9", "0.9", "0.9"), static_cast<std::uint64_t>(s));
            CHECK(lo.ok() && base.ok() && hi.ok());
            const double tl = meanTension(*lo.composition), tb = meanTension(*base.composition), th = meanTension(*hi.composition);
            std::printf("seed %d: tension proxy low %.4f none %.4f high %.4f; velocity low %.1f none %.1f high %.1f\n", s, tl, tb, th,
                        meanVelocity(*lo.composition), meanVelocity(*base.composition), meanVelocity(*hi.composition));
            CHECK_MSG(th > tb && tb > tl, "seed " + std::to_string(s));
            CHECK(meanVelocity(*hi.composition) > meanVelocity(*base.composition) && meanVelocity(*base.composition) > meanVelocity(*lo.composition));
            sumLo += tl;
            sumNone += tb;
            sumHi += th;
            vLo += meanVelocity(*lo.composition);
            vHi += meanVelocity(*hi.composition);
            vNone += meanVelocity(*base.composition);
        }
        std::printf("mean tension proxy: low %.4f none %.4f high %.4f (high - low %.4f); mean velocity low %.1f none %.1f high %.1f\n", sumLo / seeds,
                    sumNone / seeds, sumHi / seeds, (sumHi - sumLo) / seeds, vLo / seeds, vNone / seeds, vHi / seeds);
        CHECK((sumHi - sumLo) / seeds > 0.02);

        // tension.curve_correlation follows a planned curve (low, high, low)
        double sumR = 0;
        int positive = 0;
        for (int s = 1; s <= seeds; ++s) {
            auto r = run(tensionPlan("0.1", "0.9", "0.2"), static_cast<std::uint64_t>(s));
            CHECK(r.ok());
            const auto corr = curveCorrelation(*r.composition);
            CHECK(corr.has_value());
            std::printf("seed %d: tension.curve_correlation %.4f\n", s, *corr);
            sumR += *corr;
            if (*corr > 0) ++positive;
        }
        std::printf("mean tension.curve_correlation %.4f, positive in %d of %d seeds\n", sumR / seeds, positive, seeds);
        CHECK(positive == seeds && sumR / seeds > 0.5);
        auto plain = run(tensionPlan("0.1", "0.9", "0.2"));
        CHECK(plain.ok() && count(plain.diagnostics, kNoEffectCode, "/sections/1/tension") == 0);
    }

    // ---- CADENCE: the cadence chord shapes the melody arrival, approach and bass root ----
    {
        struct Case { const char* type; const char* bars; std::vector<int> finalPcs; std::vector<int> approachPcs; int prevBassPc; int finalBassPc; };
        const std::vector<Case> cases = {
            {"AUTHENTIC", "I | IV | V | I", {0}, {2, 11}, 7, 0},
            {"HALF", "I | vi | IV | V", {7, 2}, {}, -1, 7},
            {"PLAGAL", "I | V | IV | I", {0}, {}, 5, 0},
            {"DECEPTIVE", "I | IV | V | vi", {0}, {2, 11}, 7, 9},
        };
        for (const auto& k : cases) {
            int tonicHits = 0, tonicHitsWithout = 0;
            for (int s = 1; s <= 6; ++s) {
                const std::string body = "SECTION S 4 BARS\nHARMONY { " + std::string(k.bars);
                auto with = run(kHead + body + "; CADENCE " + k.type + " }\n" + kTracks, static_cast<std::uint64_t>(s));
                auto without = run(kHead + body + " }\n" + kTracks, static_cast<std::uint64_t>(s));
                CHECK_MSG(with.ok() && without.ok(), k.type);
                CHECK_MSG(count(with.diagnostics, kNoEffectCode, "/harmonies/0/cadences") == 0, k.type);
                const Composition& c = *with.composition;
                const Tick bar4 = c.timeMap.barToTick(3), bar3 = c.timeMap.barToTick(2), end = c.timeMap.barToTick(4);
                const Track* lead = track(c, "LEAD");
                CHECK(lead);
                const Note* last = nullptr;
                const Note* approach = nullptr;
                for (const auto& n : lead->notes)
                    if (n.start < end) { approach = last && n.start != last->start ? last : approach; last = &n; }
                CHECK(last && last->start >= bar4);
                const bool hit = std::find(k.finalPcs.begin(), k.finalPcs.end(), pc(last->pitch)) != k.finalPcs.end();
                CHECK_MSG(hit, std::string(k.type) + " seed " + std::to_string(s) + " final pitch " + std::to_string(last->pitch));
                CHECK_MSG(last->end() == end, k.type);  // the arrival is held to the end of the cadence chord
                if (!k.approachPcs.empty() && approach && approach->start >= bar3) {
                    CHECK_MSG(std::find(k.approachPcs.begin(), k.approachPcs.end(), pc(approach->pitch)) != k.approachPcs.end(),
                              std::string(k.type) + " approach " + std::to_string(approach->pitch));
                    CHECK_MSG(std::abs(approach->pitch - last->pitch) <= 2, k.type);
                }
                if (pc(last->pitch) == k.finalPcs[0]) ++tonicHits;
                const Track* leadWithout = track(*without.composition, "LEAD");
                const Note* lastWithout = nullptr;
                for (const auto& n : leadWithout->notes)
                    if (n.start < end) lastWithout = &n;
                if (lastWithout && pc(lastWithout->pitch) == k.finalPcs[0]) ++tonicHitsWithout;
                // bass: root position on the cadence chords
                const Track* bass = track(c, "BASS");
                CHECK(bass);
                const Note* firstFinal = nullptr;
                const Note* firstPrev = nullptr;
                for (const auto& n : bass->notes) {
                    if (!firstFinal && n.start >= bar4 && n.start < end) firstFinal = &n;
                    if (!firstPrev && n.start >= bar3 && n.start < bar4) firstPrev = &n;
                }
                CHECK(firstFinal && pc(firstFinal->pitch) == k.finalBassPc);
                if (k.prevBassPc >= 0) CHECK(firstPrev && pc(firstPrev->pitch) == k.prevBassPc);
            }
            std::printf("CADENCE %s: melody arrival on the target in 6/6 seeds with CADENCE, %d/6 without\n", k.type, tonicHitsWithout);
            (void)tonicHits;
        }
        // the cadence bar is never reached (sections shorter than the harmony) or no engine plays it: still warned
        auto shortSec = run(kHead + "SECTION A 1 BARS\nSECTION B 1 BARS\nHARMONY { I | V; CADENCE HALF }\n" + kTracks);
        CHECK(shortSec.ok() && count(shortSec.diagnostics, kNoEffectCode, "/harmonies/0/cadences") == 1);
        auto themeOnly = run(kHead + "SECTION S 2 BARS\nHARMONY { V | I; CADENCE AUTHENTIC }\nTHEME M { MOTIF C5 D5 }\nTRACK L { ROLE LEAD; THEME M }\n");
        CHECK(themeOnly.ok() && count(themeOnly.diagnostics, kNoEffectCode, "/harmonies/0/cadences") == 1);
        // VOICING is heard in the pad (MG-1518), so it has no warning
        auto voicing = run(kHead + "SECTION S 2 BARS\nHARMONY { V | I; VOICING OPEN; CADENCE AUTHENTIC }\n" + kTracks);
        CHECK(voicing.ok() && count(voicing.diagnostics, kNoEffectCode, "/harmonies/0/voicing") == 0 &&
              count(voicing.diagnostics, kNoEffectCode, "/harmonies/0/cadences") == 0);
        // deterministic
        auto a = run(kHead + "SECTION S 4 BARS\nHARMONY { I | IV | V | I; CADENCE AUTHENTIC }\n" + kTracks, 5);
        auto b = run(kHead + "SECTION S 4 BARS\nHARMONY { I | IV | V | I; CADENCE AUTHENTIC }\n" + kTracks, 5);
        CHECK(a.ok() && b.ok() && scoreSha(*a.composition) == scoreSha(*b.composition));
    }

    std::puts("mgl_tension_cadence_check: OK");
    return 0;
}
