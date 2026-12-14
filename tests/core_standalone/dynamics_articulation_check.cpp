// MG-1064 (the refactor plan F18-b) velocity curve over editable tracks with a locked lead, staccato/legato with the documented
// overlap policy, and the independent articulation oracle with planted faults. Hand fixtures at 480 PPQ (4/4 bar =
// 1920 ticks). Qt-free, offline. Usage: dynamics_articulation_check [curve|articulation|oracle]
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/analysis/rhythm_relationship.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/rhythm_guide.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::gen;

std::string smfSha(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c))); }

Track track(const std::string& name, TrackRole role, int channel, StableId id) {
    Track t;
    t.id = id;
    t.name = name;
    t.role = role;
    t.channel = channel;
    return t;
}

// Lead (locked), chords, bass, pad (non-target); every note velocity 80, quarter notes over 4 bars.
Composition curveFixture() {
    Composition c;
    StableId nid = 1;
    auto fill = [&](Track& t, int pitch) {
        for (Tick s = 0; s < 7680; s += 480) t.notes.push_back(Note{nid++, s, 480, pitch, 80});
    };
    Track lead = track("Lead", TrackRole::Lead, 0, 100), chords = track("Chords", TrackRole::Chords, 1, 101), bass = track("Bass", TrackRole::Bass, 2, 102),
          pad = track("Pad", TrackRole::Pad, 3, 103);
    fill(lead, 72), fill(chords, 64), fill(bass, 36), fill(pad, 60);
    lead.locked = true;
    c.tracks = {lead, chords, bass, pad};
    return c;
}

int expect(const char* code, const std::string& got) {
    if (got != code) {
        std::fprintf(stderr, "expected %s, got %s\n", code, got.c_str());
        return 1;
    }
    return 0;
}

int caseCurve() {
    const Composition in = curveFixture();
    const std::string inSha = smfSha(in);
    VelocityCurve curve{{{0, 0.6}, {5760, 1.4}}, 7680, {1, 2}};
    ExpressionReport rep;
    auto r = applyVelocityCurve(in, curve, &rep);
    CHECK(r);
    const Composition& out = r.value();
    CHECK(smfSha(in) == inSha);  // input untouched
    // Lead and pad byte-identical, time map identical.
    CHECK(out.tracks[0].notes.size() == in.tracks[0].notes.size() && out.tracks[3].notes.size() == in.tracks[3].notes.size());
    for (std::size_t i = 0; i < in.tracks[0].notes.size(); ++i) CHECK(out.tracks[0].notes[i].velocity == 80);
    for (std::size_t i = 0; i < in.tracks[3].notes.size(); ++i) CHECK(out.tracks[3].notes[i].velocity == 80);
    CHECK(out.timeMap.ppq() == in.timeMap.ppq());
    {  // T013 (FR-004): the non-target tracks plus the whole time map serialise to identical SMF bytes.
        Composition a = in, b = out;
        a.tracks = {in.tracks[0], in.tracks[3]};
        b.tracks = {out.tracks[0], out.tracks[3]};
        CHECK(smfSha(a) == smfSha(b));
    }
    // Hand formula: factor(t) = 0.6 + 0.8 * t / 5760 up to 5760, then 1.4.
    for (int ti : {1, 2}) {
        double prevMean = -1;
        for (int bar = 0; bar < 4; ++bar) {
            double sum = 0;
            int cnt = 0;
            for (std::size_t i = 0; i < in.tracks[ti].notes.size(); ++i) {
                const Note& a = in.tracks[ti].notes[i];
                const Note& b = out.tracks[ti].notes[i];
                CHECK(a.start == b.start && a.pitch == b.pitch && a.duration == b.duration);
                const double f = a.start >= 5760 ? 1.4 : 0.6 + 0.8 * double(a.start) / 5760.0;
                const int want = static_cast<int>(std::lround(80.0 * f));
                CHECK(b.velocity == want);
                if (a.start / 1920 == bar) sum += b.velocity, ++cnt;
            }
            const double mean = sum / cnt;
            CHECK(mean > prevMean);
            prevMean = mean;
        }
    }
    CHECK(rep.edited == 32 && rep.clamped == 0 && rep.lockedSkipped == 0);
    // Clamping at both ends: velocities 120 and 1 with factors 2.0 and 0.25.
    Composition cl = in;
    cl.tracks[1].notes[0].velocity = 120;
    cl.tracks[1].notes[1].velocity = 1;
    VelocityCurve up{{{0, 2.0}}, 480, {1}};
    ExpressionReport r2;
    auto a = applyVelocityCurve(cl, up, &r2);
    CHECK(a && a.value().tracks[1].notes[0].velocity == 127 && r2.clamped == 1 && r2.edited == 1);
    VelocityCurve down{{{480, 0.25}}, 960, {1}};
    auto b = applyVelocityCurve(cl, down, &r2);
    CHECK(b && b.value().tracks[1].notes[1].velocity == 1 && r2.clamped == 1);
    // Locked notes inside an editable track are skipped and counted.
    Composition ln = in;
    ln.tracks[1].notes[2].locked = true;
    auto c = applyVelocityCurve(ln, curve, &r2);
    CHECK(c && c.value().tracks[1].notes[2].velocity == 80 && r2.lockedSkipped == 1);
    // Refusals; input unchanged after each.
    auto code = [&](const Composition& x, const VelocityCurve& v) { auto rr = applyVelocityCurve(x, v); return rr ? std::string("ok") : rr.error().code; };
    CHECK(!expect("dynamics.locked_track", code(in, VelocityCurve{{{0, 1.2}}, 7680, {0}})));
    CHECK(!expect("dynamics.bad_track", code(in, VelocityCurve{{{0, 1.2}}, 7680, {9}})));
    CHECK(!expect("dynamics.bad_curve", code(in, VelocityCurve{{}, 7680, {1}})));
    CHECK(!expect("dynamics.bad_curve", code(in, VelocityCurve{{{960, 1.0}, {480, 1.2}}, 7680, {1}})));
    CHECK(!expect("dynamics.bad_curve", code(in, VelocityCurve{{{0, 2.5}}, 7680, {1}})));
    CHECK(!expect("dynamics.bad_curve", code(in, VelocityCurve{{{960, 1.0}}, 960, {1}})));
    Composition z = in;
    z.tracks[2].notes[5].velocity = 0;
    auto zr = applyVelocityCurve(z, curve);
    CHECK(!zr && zr.error().code == "dynamics.zero_velocity");
    CHECK(zr.error().message.find(std::to_string(z.tracks[2].notes[5].id)) != std::string::npos);
    CHECK(smfSha(in) == inSha);
    std::printf("curve: 32 notes edited, lead and pad unchanged, per-bar means rising\n");
    return 0;
}

Composition lineFixture(const std::vector<Note>& notes) {
    Composition c;
    Track t = track("Bass", TrackRole::Bass, 2, 200);
    t.notes = notes;
    c.tracks = {t};
    return c;
}

int oracleClean(const Composition& a, const Composition& b, Tick s, Tick e) {
    auto v = analysis::articulationOracle(a.tracks[0].notes, b.tracks[0].notes, s, e);
    for (const auto& x : v) std::fprintf(stderr, "oracle: %s note %llu tick %lld\n", x.code.c_str(), (unsigned long long)x.noteId, (long long)x.tick);
    return v.empty() ? 0 : 1;
}

int caseArticulation() {
    // Four C2 quarters -> staccato 0.5.
    const Composition q = lineFixture({{1, 0, 480, 36, 90}, {2, 480, 480, 36, 90}, {3, 960, 480, 36, 90}, {4, 1440, 480, 36, 90}});
    auto st = applyArticulation(q, ArticulationRequest{0, 0, 1920, ArticulationKind::Staccato, 0.5, 0});
    CHECK(st);
    for (std::size_t i = 0; i < 4; ++i) {
        const Note& n = st.value().tracks[0].notes[i];
        CHECK(n.duration == 240 && n.start == q.tracks[0].notes[i].start && n.articulation == Articulation::Staccato);
    }
    CHECK(!oracleClean(q, st.value(), 0, 1920));
    // 200-tick C2s + legato overlap 20: end exactly at the next same-pitch onset; the last at spanEnd.
    const Composition s200 = lineFixture({{1, 0, 200, 36, 90}, {2, 480, 200, 36, 90}, {3, 960, 200, 36, 90}, {4, 1440, 200, 36, 90}});
    auto lg = applyArticulation(s200, ArticulationRequest{0, 0, 1920, ArticulationKind::Legato, 0.5, 20});
    CHECK(lg);
    for (std::size_t i = 0; i < 4; ++i) CHECK(lg.value().tracks[0].notes[i].end() == (i < 3 ? Tick(480 * (i + 1)) : 1920));
    CHECK(lg.value().tracks[0].notes[0].articulation == Articulation::Legato);
    CHECK(!oracleClean(s200, lg.value(), 0, 1920));
    // C2-E2-C2 with gaps: overlaps of 20 only between different pitches.
    const Composition ce = lineFixture({{1, 0, 200, 36, 90}, {2, 480, 200, 40, 90}, {3, 960, 200, 36, 90}});
    auto lc = applyArticulation(ce, ArticulationRequest{0, 0, 1920, ArticulationKind::Legato, 0.5, 20});
    CHECK(lc);
    CHECK(lc.value().tracks[0].notes[0].end() == 500);   // C2 overlaps E2 by 20
    CHECK(lc.value().tracks[0].notes[1].end() == 980);   // E2 overlaps the next C2 by 20
    CHECK(lc.value().tracks[0].notes[2].end() == 1920);  // no later onset: span end
    CHECK(!oracleClean(ce, lc.value(), 0, 1920));
    // Chord track: two notes per onset share the next distinct onset.
    const Composition ch = lineFixture({{1, 0, 100, 60, 90}, {2, 0, 100, 64, 90}, {3, 480, 100, 60, 90}, {4, 480, 100, 67, 90}});
    auto lch = applyArticulation(ch, ArticulationRequest{0, 0, 960, ArticulationKind::Legato, 0.5, 10});
    CHECK(lch);
    CHECK(lch.value().tracks[0].notes[0].end() == 480);  // same pitch at 480: cut at the onset
    CHECK(lch.value().tracks[0].notes[1].end() == 490);  // E overlaps by 10
    CHECK(lch.value().tracks[0].notes[2].end() == 960 && lch.value().tracks[0].notes[3].end() == 960);
    CHECK(!oracleClean(ch, lch.value(), 0, 960));
    // Notes outside the span (one starting before and ending inside, one after) are unchanged.
    const Composition out = lineFixture({{1, 0, 600, 36, 90}, {2, 480, 480, 38, 90}, {3, 960, 480, 40, 90}, {4, 1920, 480, 41, 90}});
    auto os = applyArticulation(out, ArticulationRequest{0, 480, 1440, ArticulationKind::Staccato, 0.25, 0});
    CHECK(os);
    CHECK(os.value().tracks[0].notes[0].duration == 600 && os.value().tracks[0].notes[3].duration == 480);
    CHECK(os.value().tracks[0].notes[1].duration == 120 && os.value().tracks[0].notes[2].duration == 120);
    CHECK(!oracleClean(out, os.value(), 480, 1440));
    {  // T012: a locked note inside the editable target keeps its duration and mark and is counted.
        Composition lq = q;
        lq.tracks[0].notes[1].locked = true;
        ExpressionReport lr;
        auto la = applyArticulation(lq, ArticulationRequest{0, 0, 1920, ArticulationKind::Staccato, 0.5, 0}, &lr);
        CHECK(la && la.value().tracks[0].notes[1].duration == 480 && la.value().tracks[0].notes[1].articulation == Articulation::Normal);
        CHECK(lr.lockedSkipped == 1 && lr.edited == 3);
    }
    // Refusals.
    auto code = [&](const Composition& x, const ArticulationRequest& r) { auto rr = applyArticulation(x, r); return rr ? std::string("ok") : rr.error().code; };
    CHECK(!expect("articulation.bad_track", code(q, ArticulationRequest{3, 0, 1920, ArticulationKind::Staccato, 0.5, 0})));
    Composition lk = q;
    lk.tracks[0].locked = true;
    CHECK(!expect("articulation.locked_track", code(lk, ArticulationRequest{0, 0, 1920, ArticulationKind::Staccato, 0.5, 0})));
    CHECK(!expect("articulation.bad_span", code(q, ArticulationRequest{0, 960, 960, ArticulationKind::Staccato, 0.5, 0})));
    CHECK(!expect("articulation.bad_span", code(q, ArticulationRequest{0, -1, 960, ArticulationKind::Staccato, 0.5, 0})));
    CHECK(!expect("articulation.bad_ratio", code(q, ArticulationRequest{0, 0, 1920, ArticulationKind::Staccato, 0.0, 0})));
    CHECK(!expect("articulation.bad_ratio", code(q, ArticulationRequest{0, 0, 1920, ArticulationKind::Staccato, 1.5, 0})));
    CHECK(!expect("articulation.bad_overlap", code(q, ArticulationRequest{0, 0, 1920, ArticulationKind::Legato, 0.5, 61})));
    CHECK(!expect("articulation.bad_overlap", code(q, ArticulationRequest{0, 0, 1920, ArticulationKind::Legato, 0.5, -1})));
    std::printf("articulation: staccato, legato (same pitch cut, 20-tick overlap between pitches, chords), span and refusals checked\n");
    return 0;
}

int caseOracle() {
    const std::vector<Note> before = {{1, 0, 200, 36, 90}, {2, 480, 200, 36, 90}, {3, 960, 200, 40, 90}, {4, 1440, 200, 43, 90}};
    std::vector<Note> after = before;
    after[0].duration = 600;  // same-pitch overlap into note 2 -> hanging_note
    after[2].start = 970;     // moved start -> boundary_drift
    after[3].duration = 600;  // in-span note now past spanEnd 1920 -> boundary_drift
    std::vector<Note> zero = before;
    zero[1].duration = 0;     // nonpositive_duration
    std::map<std::string, int> count;
    for (const auto& v : analysis::articulationOracle(before, after, 0, 1920)) ++count[v.code];
    for (const auto& v : analysis::articulationOracle(before, zero, 0, 1920)) ++count[v.code];
    CHECK(count["articulation.hanging_note"] == 1);
    CHECK(count["articulation.boundary_drift"] == 2);
    CHECK(count["articulation.nonpositive_duration"] == 1);
    CHECK(count.size() == 3);
    CHECK(analysis::articulationOracle(before, before, 0, 1920).empty());
    std::printf("oracle: planted hanging_note 1, boundary_drift 2, nonpositive_duration 1\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(dynamics_articulation_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    struct Case { const char* name; int (*fn)(); };
    const Case cases[] = {{"curve", caseCurve}, {"articulation", caseArticulation}, {"oracle", caseOracle}};
    bool any = false;
    for (const auto& c : cases) {
        if (!which.empty() && which != c.name) continue;
        any = true;
        if (int rc = c.fn()) {
            std::fprintf(stderr, "dynamics_articulation_check: case %s failed\n", c.name);
            return rc;
        }
    }
    if (!any) {
        std::fprintf(stderr, "dynamics_articulation_check: unknown case '%s'\n", which.c_str());
        return 2;
    }
    std::printf("dynamics_articulation_check: OK\n");
    return 0;
}
