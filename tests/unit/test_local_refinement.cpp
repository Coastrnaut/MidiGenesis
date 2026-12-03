// MG-280 local refinement (written before the implementation). Known-objective tests: the optimum of a
// separable objective over the region's lead notes is known exactly (every unlocked note at the target pitch,
// locked notes fixed). Every method must keep material outside the region, locked material and the hard
// constraint intact; annealing at T0 = 0 must reproduce hill climbing exactly; the Pareto archive must stay
// mutually non-dominated.
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>

#include "midigenesis/core/validate.h"
#include "midigenesis/evolution/local_refinement.h"

using namespace mg;
using namespace mg::evo;

namespace {
constexpr Tick kBar = 1920;
constexpr Tick kRegionEnd = 4 * kBar;  // bars 0..3

Note mk(Composition& c, Tick s, Tick d, int p, int v) { Note n; n.id = c.allocateId(); n.start = s; n.duration = d; n.pitch = p; n.velocity = v; return n; }

Composition fixture() {
    Composition c;
    c.key.tonic = 0; c.key.scale = "major";
    c.sections = {{"a", "verse", 0, 4, 0.5, 0.5, false}, {"b", "chorus", 4, 4, 0.5, 0.5, false}};
    Track lead; lead.id = c.allocateId(); lead.name = "Lead"; lead.role = TrackRole::Lead; lead.channel = 0; lead.program = 81;
    const int ps[] = {60, 64, 67, 62, 65, 66, 69, 72, 71, 69, 60, 64};
    for (int i = 0; i < 12; ++i) lead.notes.push_back(mk(c, i * 640, 480, ps[i], 70 + i * 3));        // bars 0..3
    for (int i = 0; i < 8; ++i) lead.notes.push_back(mk(c, kRegionEnd + i * 960, 480, 60 + i, 90));    // bars 4..7
    c.tracks.push_back(lead);
    Track bass; bass.id = c.allocateId(); bass.name = "Bass"; bass.role = TrackRole::Bass; bass.channel = 1;
    for (int b = 0; b < 8; ++b) bass.notes.push_back(mk(c, b * kBar, kBar, 36 + (b % 4) * 2, 90));
    c.tracks.push_back(bass);
    for (auto& t : c.tracks) t.sortEvents();
    return c;
}

std::vector<Note> regionLead(const Composition& c) {
    std::vector<Note> v;
    for (auto& n : c.tracks[0].notes) if (n.start < kRegionEnd) v.push_back(n);
    return v;
}
double pitchObjective(const Composition& c) { double s = 0; for (auto& n : regionLead(c)) s -= std::abs(n.pitch - 67); return s; }
double velocityObjective(const Composition& c) { double s = 0; for (auto& n : regionLead(c)) s -= std::abs(n.velocity - 100); return s; }
std::vector<Note> outside(const Composition& c) {
    std::vector<Note> v;
    for (auto& t : c.tracks) for (auto& n : t.notes) if (n.start >= kRegionEnd || &t != &c.tracks[0]) v.push_back(n);
    return v;
}
RefinementConfig pitchConfig(RefinementMethod m, int iters) {
    RefinementConfig cfg;
    cfg.method = m; cfg.iterations = iters; cfg.seed = 11;
    cfg.region = {0, 0, 4};
    cfg.ops = {"motif.step_one_note"};
    return cfg;
}
void checkPreserved(const Composition& start, const Composition& got) {
    QVERIFY(!hasErrors(validateComposition(got)));
    QVERIFY(outside(got) == outside(start));
    for (auto& n : start.tracks[0].notes) if (n.locked) {
        bool found = false;
        for (auto& m : got.tracks[0].notes) if (m == n) found = true;
        QVERIFY(found);
    }
    QCOMPARE(regionLead(got).size(), regionLead(start).size());
}
}  // namespace

class TestLocalRefinement : public QObject {
    Q_OBJECT
private slots:
    void dominanceOracle() {
        QVERIFY(dominates({1, 2}, {1, 1}));
        QVERIFY(!dominates({1, 1}, {1, 1}));
        QVERIFY(!dominates({2, 0}, {1, 1}));
        QVERIFY(!dominates({1}, {0, 0}));
        QCOMPARE(refinementMethodName(RefinementMethod::Annealing), std::string("annealing"));
        QVERIFY(refinementMethodFromName("pareto").ok());
        QVERIFY(!refinementMethodFromName("tabu").ok());
    }

    void hillClimbReachesKnownOptimum() {
        Composition start = fixture();
        start.tracks[0].notes[0].locked = true;   // pitch 60 stays: optimum = -7
        auto r = refine(start, pitchConfig(RefinementMethod::HillClimb, 800), pitchObjective);
        QVERIFY(r.ok());
        const auto& res = r.value();
        QCOMPARE(res.initialScore, pitchObjective(start));
        QCOMPARE(res.bestScore, -7.0);
        QCOMPARE(pitchObjective(res.best), -7.0);
        for (auto& n : regionLead(res.best)) if (!n.locked) QCOMPARE(n.pitch, 67);
        checkPreserved(start, res.best);
        for (std::size_t i = 1; i < res.bestTrajectory.size(); ++i) QVERIFY(res.bestTrajectory[i] >= res.bestTrajectory[i - 1]);
        for (auto& s : res.log) if (s.accepted) QVERIFY(s.applied);
        QCOMPARE(res.proposals, 800);
        QCOMPARE(res.stopReason, std::string("iterations"));
        auto again = refine(start, pitchConfig(RefinementMethod::HillClimb, 800), pitchObjective);
        QCOMPARE(toJson(again.value().best).dump(), toJson(res.best).dump());
    }

    void annealingAtZeroTemperatureEqualsHillClimb() {
        Composition start = fixture();
        auto hc = refine(start, pitchConfig(RefinementMethod::HillClimb, 300), pitchObjective).value();
        auto cfg = pitchConfig(RefinementMethod::Annealing, 300);
        cfg.initialTemperature = 0.0;
        auto sa = refine(start, cfg, pitchObjective).value();
        QCOMPARE(toJson(sa.best).dump(), toJson(hc.best).dump());
        QVERIFY(sa.bestTrajectory == hc.bestTrajectory);
        QCOMPARE(sa.accepted, hc.accepted);
    }

    void annealingAcceptsWorseningAndKeepsBest() {
        Composition start = fixture();
        auto cfg = pitchConfig(RefinementMethod::Annealing, 800);
        cfg.initialTemperature = 3.0; cfg.cooling = 0.99;
        auto r = refine(start, cfg, pitchObjective).value();
        bool worse = false;
        double cur = r.initialScore;
        for (auto& s : r.log) if (s.accepted) { if (s.score < cur) worse = true; cur = s.score; }
        QVERIFY(worse);                                        // Metropolis acceptance of a worsening move
        for (std::size_t i = 1; i < r.bestTrajectory.size(); ++i) QVERIFY(r.bestTrajectory[i] >= r.bestTrajectory[i - 1]);
        QCOMPARE(pitchObjective(r.best), r.bestScore);
        QVERIFY(r.bestScore >= r.initialScore);
        QVERIFY(r.bestScore >= -6.0);                          // near the optimum (0)
        checkPreserved(start, r.best);
    }

    void beamIsBoundedAndReachesOptimum() {
        Composition start = fixture();
        auto cfg = pitchConfig(RefinementMethod::Beam, 1500);
        cfg.beamWidth = 3; cfg.beamExpansions = 2;
        auto r = refine(start, cfg, pitchObjective).value();
        QVERIFY(r.maxBeamSize <= 3);
        QCOMPARE(r.bestScore, 0.0);
        QCOMPARE(pitchObjective(r.best), 0.0);
        for (std::size_t i = 1; i < r.bestTrajectory.size(); ++i) QVERIFY(r.bestTrajectory[i] >= r.bestTrajectory[i - 1]);
        checkPreserved(start, r.best);
    }

    void paretoArchiveNonDominated() {
        Composition start = fixture();
        RefinementConfig cfg = pitchConfig(RefinementMethod::Pareto, 600);
        cfg.ops = {"motif.step_one_note", "expression.velocity_up", "expression.velocity_down", "expression.humanize_velocity"};
        auto objs = [](const Composition& c) { return std::vector<double>{pitchObjective(c), velocityObjective(c)}; };
        auto r = refine(start, cfg, {}, objs);
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
        const auto& res = r.value();
        QVERIFY(!res.front.empty());
        QCOMPARE(res.front.size(), res.frontObjectives.size());
        QVERIFY(res.front.size() <= kMaxParetoArchive);
        for (std::size_t i = 0; i < res.front.size(); ++i) {
            QVERIFY(res.frontObjectives[i] == objs(res.front[i]));
            for (std::size_t j = 0; j < res.front.size(); ++j) if (i != j) QVERIFY(!dominates(res.frontObjectives[j], res.frontObjectives[i]));
            checkPreserved(start, res.front[i]);
        }
        QVERIFY(!dominates(res.initialObjectives, res.bestObjectives));
        QVERIFY(res.bestObjectives[0] > res.initialObjectives[0] || res.bestObjectives[1] > res.initialObjectives[1]);
        for (auto& s : res.log) if (s.accepted) QCOMPARE(s.objectives.size(), std::size_t(2));
    }

    void hardConstraintAndLocksPreserved() {
        Composition start = fixture();
        for (std::size_t i = 0; i < 12; i += 3) start.tracks[0].notes[i].locked = true;
        RefinementConfig cfg = pitchConfig(RefinementMethod::HillClimb, 400);
        cfg.ops = {"motif.step_one_note", "rhythm.rest_insert", "arrangement.octave_double"};
        auto sameCount = [n = regionLead(start).size()](const Composition& c) { return regionLead(c).size() == n; };
        auto r = refine(start, cfg, pitchObjective, {}, sameCount).value();
        QVERIFY(r.rejectedByConstraint > 0);
        checkPreserved(start, r.best);
        for (auto method : {RefinementMethod::Beam, RefinementMethod::Annealing}) {
            auto c2 = cfg; c2.method = method; c2.initialTemperature = 1.0;
            auto r2 = refine(start, c2, pitchObjective, {}, sameCount).value();
            checkPreserved(start, r2.best);
        }
    }

    void typedErrors() {
        Composition start = fixture();
        auto code = [&](RefinementConfig cfg, const ScoreFn& s, const ObjectivesFn& o = {}, const ConstraintFn& k = {}) {
            auto r = refine(start, cfg, s, o, k);
            return r.ok() ? std::string("ok") : r.error().code;
        };
        auto base = pitchConfig(RefinementMethod::HillClimb, 10);
        { auto c = base; c.iterations = 0; QCOMPARE(code(c, pitchObjective), std::string("refine.bad_config")); }
        { auto c = base; c.method = RefinementMethod::Beam; c.beamWidth = 0; QCOMPARE(code(c, pitchObjective), std::string("refine.bad_config")); }
        { auto c = base; c.method = RefinementMethod::Annealing; c.cooling = 1.5; QCOMPARE(code(c, pitchObjective), std::string("refine.bad_config")); }
        { auto c = base; c.method = RefinementMethod::Pareto; QCOMPARE(code(c, pitchObjective), std::string("refine.bad_config")); }
        { QCOMPARE(code(base, {}), std::string("refine.bad_config")); }
        { auto c = base; c.ops = {"motif.nope"}; QCOMPARE(code(c, pitchObjective), std::string("mutation.unknown_op")); }
        { auto c = base; c.region = {0, 6, 4}; QCOMPARE(code(c, pitchObjective), std::string("mutation.bad_target")); }
        { auto c = base; c.region = {5, 0, 0}; QCOMPARE(code(c, pitchObjective), std::string("mutation.bad_target")); }
        QCOMPARE(code(base, pitchObjective, {}, [](const Composition&) { return false; }), std::string("refine.constraint_violated"));
        std::atomic<bool> cancel{true};
        auto r = refine(start, base, pitchObjective, {}, {}, &cancel);
        QVERIFY(r.ok());
        QCOMPARE(r.value().stopReason, std::string("cancelled"));
        QCOMPARE(r.value().proposals, 0);
    }
};

MG_QTEST_GUILESS_MAIN(test_local_refinement, TestLocalRefinement)
#include "test_local_refinement.moc"
