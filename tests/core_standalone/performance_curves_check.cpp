// MG-2171 backlog.cap_0535b.ac01_propose_tempo_pedal_cc_curves: the performance role (the MG-212 expression specialist)
// proposes a ritardando tempo curve, a sustain pedal and an expression controller curve, not only velocity changes.
// Each candidate is a plan revision whose dry run keeps every note; approving it installs the tempo points or the
// controller events. Inline MGL fixture (PPQ 96, 100 BPM, 4/4 = 384 ticks per bar). Qt-free, offline, deterministic.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/expression_specialist.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
using namespace mg::orch;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {

constexpr Tick kBar = 384, kBeat = 96;
const char* kFixture =
    "MGL 1\nCOMPOSITION \"Curves fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS { ENERGY 0.3 }\n"
    "SECTION B 4 BARS { ENERGY 0.8 }\nHARMONY { C | Am | F | G }\nTRACK PAD { ENGINE pad_voice_led; ROLE pad }\n"
    "TRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";

bool project(mgl::Project& p) {
    auto r = mgl::parseText(kFixture);
    if (!r.ok()) return false;
    p.plan = *r.document;
    auto c = mgl::compile(p.plan);
    if (!c.ok()) return false;
    p.score = *c.composition;
    return true;
}
const Track* track(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
bool sameNotes(const Composition& a, const Composition& b) {
    if (a.tracks.size() != b.tracks.size()) return false;
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        auto x = a.tracks[i].notes, y = b.tracks[i].notes;
        auto key = [](const Note& n, const Note& m) { return std::tie(n.start, n.pitch) < std::tie(m.start, m.pitch); };
        std::sort(x.begin(), x.end(), key);
        std::sort(y.begin(), y.end(), key);
        if (x.size() != y.size()) return false;
        for (std::size_t k = 0; k < x.size(); ++k)
            if (x[k].start != y[k].start || x[k].pitch != y[k].pitch || x[k].duration != y[k].duration || x[k].velocity != y[k].velocity ||
                x[k].articulation != y[k].articulation)
                return false;
    }
    return true;
}
const PerfCurveCandidate* find(const PerfCurveResult& r, PerfCurve c) {
    for (const auto& k : r.candidates)
        if (k.curve == c) return &k;
    return nullptr;
}
std::vector<ControlEvent> ccOf(const Track& t, int controller) {
    std::vector<ControlEvent> out;
    for (const auto& e : t.controls)
        if (e.type == ControlType::ControlChange && e.a == controller) out.push_back(e);
    return out;
}

}  // namespace

MG_TEST_MAIN(performance_curves_check) {
    mgl::Project p;
    CHECK(project(p));
    auto created = CompositionState::create(p);
    CHECK(created.ok());
    auto& st = *created.state;
    const SnapshotPtr snap = st.current();
    const Composition& before = snap->project.score;

    PerfCurveRequest req;
    req.track = "PAD";
    req.section = "A";
    const PerfCurveResult all = proposePerformanceCurves(*snap, req);
    CHECK(all.ok());
    CHECK(all.candidates.size() == 3);  // SC-001
    const PerfCurveCandidate* rit = find(all, PerfCurve::Ritardando);
    const PerfCurveCandidate* pedal = find(all, PerfCurve::SustainPedal);
    const PerfCurveCandidate* swell = find(all, PerfCurve::ExpressionSwell);
    CHECK(rit && pedal && swell);
    std::printf("candidates: %s, %s, %s\n", rit->id.c_str(), pedal->id.c_str(), swell->id.c_str());

    // Deterministic (FR-008).
    const PerfCurveResult again = proposePerformanceCurves(*snap, req);
    CHECK(again.candidates.size() == 3);
    for (std::size_t i = 0; i < 3; ++i) CHECK(again.candidates[i].tempos == all.candidates[i].tempos && again.candidates[i].controls == all.candidates[i].controls);

    // Ritardando (SC-002): last 2 bars of A = bars 3..4 (ticks 768..1536), 8 beats, strictly decreasing to >= 80 BPM,
    // base restored at B (tick 1536).
    CHECK(rit->tempos.size() == 9);
    double prev = 100.0;
    for (std::size_t i = 0; i + 1 < rit->tempos.size(); ++i) {
        const auto& [tick, bpm] = rit->tempos[i];
        CHECK(tick >= 2 * kBar && tick < 4 * kBar);
        CHECK(bpm < prev && bpm >= 80.0);
        prev = bpm;
    }
    CHECK(prev == 80.0);
    CHECK(rit->tempos.back().first == 4 * kBar && rit->tempos.back().second == 100.0);

    // Approve each candidate and read the installed version (SC-004); notes unchanged (SC-001).
    auto approveAndRead = [&](const PerfCurveCandidate& c) -> SnapshotPtr {
        auto staged = st.stage(performanceCurveProposal(*st.current(), c));
        if (!staged.ok()) return nullptr;
        auto done = st.approve({staged.pending->id, staged.pending->baseRevision, "user"});
        return done.ok() ? done.snapshot : nullptr;
    };
    const SnapshotPtr afterRit = approveAndRead(*rit);
    CHECK(afterRit);
    const TimeMap& tm = afterRit->project.score.timeMap;
    CHECK(tm.bpmAt(2 * kBar) < 100.0 && tm.bpmAt(4 * kBar - 1) == 80.0 && tm.bpmAt(4 * kBar) == 100.0 && tm.bpmAt(0) == 100.0);
    CHECK(sameNotes(before, afterRit->project.score));

    // Pedal and swell are proposed again on the current version (the ritardando is in the plan now).
    const PerfCurveResult next = proposePerformanceCurves(*st.current(), req);
    CHECK(next.ok() && find(next, PerfCurve::SustainPedal) && find(next, PerfCurve::ExpressionSwell));
    // Pedal (SC-003): per bar of A, 127 at the bar start and 0 at bar start + 3.5 beats.
    const auto* pd = find(next, PerfCurve::SustainPedal);
    CHECK(pd->controls.size() == 8);
    for (int b = 0; b < 4; ++b) {
        CHECK(pd->controls[2 * b].tick == b * kBar && pd->controls[2 * b].a == 64 && pd->controls[2 * b].b == 127);
        CHECK(pd->controls[2 * b + 1].tick == b * kBar + 3 * kBeat + kBeat / 2 && pd->controls[2 * b + 1].b == 0);
    }
    const SnapshotPtr afterPedal = approveAndRead(*pd);
    CHECK(afterPedal);
    const auto pedalEvents = ccOf(*track(afterPedal->project.score, "PAD"), 64);
    CHECK(pedalEvents.size() >= 8);
    CHECK(sameNotes(before, afterPedal->project.score));
    // Swell (SC-003): one controller-11 value per beat of A (16), non-decreasing from 64 to 127.
    const PerfCurveResult third = proposePerformanceCurves(*st.current(), req);
    const auto* sw = find(third, PerfCurve::ExpressionSwell);
    CHECK(sw && sw->controls.size() == 16);
    CHECK(sw->controls.front().b == 64 && sw->controls.back().b == 127);
    for (std::size_t i = 0; i < sw->controls.size(); ++i) {
        CHECK(sw->controls[i].a == 11 && sw->controls[i].tick == static_cast<Tick>(i) * kBeat);
        if (i) CHECK(sw->controls[i].b >= sw->controls[i - 1].b);
    }
    const SnapshotPtr afterSwell = approveAndRead(*sw);
    CHECK(afterSwell && ccOf(*track(afterSwell->project.score, "PAD"), 11).size() >= 16);
    CHECK(sameNotes(before, afterSwell->project.score));
    std::printf("approved: tempo 100 -> 80 BPM over bars 3-4 and back at B; 8 pedal events; 16 expression values; notes unchanged\n");

    // The last section: no restoring point.
    PerfCurveRequest last = req;
    last.section = "B";
    last.curve = "ritardando";
    const PerfCurveResult lastRit = proposePerformanceCurves(*snap, last);
    CHECK(lastRit.ok() && lastRit.candidates.size() == 1 && lastRit.candidates[0].tempos.size() == 8);

    // Drums: pedal and swell refused, ritardando allowed.
    PerfCurveRequest drums = req;
    drums.track = "DRUMS";
    drums.curve = "sustain_pedal";
    const PerfCurveResult dr = proposePerformanceCurves(*snap, drums);
    CHECK(!dr.ok() && dr.error.code == "orch.expr.bad_request" && dr.error.message.find("DRUMS") != std::string::npos);
    drums.curve = "ritardando";
    CHECK(proposePerformanceCurves(*snap, drums).ok());

    // Bad requests.
    PerfCurveRequest bad = req;
    bad.curve = "vibrato";
    CHECK(proposePerformanceCurves(*snap, bad).error.code == "orch.expr.bad_request");
    bad = req;
    bad.slowdownPercent = 60;
    CHECK(proposePerformanceCurves(*snap, bad).error.code == "orch.expr.bad_request");
    bad = req;
    bad.bars = 5;  // A has 4 bars
    CHECK(proposePerformanceCurves(*snap, bad).error.code == "orch.expr.bad_request");
    bad = req;
    bad.section = "Z";
    CHECK(proposePerformanceCurves(*snap, bad).error.code == "orch.expr.bad_request");

    // A locked track is refused.
    mgl::Project lockedP = p;
    for (auto& t : lockedP.score.tracks)
        if (t.name == "PAD") t.locked = true;
    auto lockedState = CompositionState::create(lockedP);
    CHECK(lockedState.ok());
    const PerfCurveResult lk = proposePerformanceCurves(*lockedState.state->current(), req);
    CHECK(!lk.ok() && lk.error.code == "orch.expr.locked");

    std::printf("performance_curves_check: OK\n");
    return 0;
}
