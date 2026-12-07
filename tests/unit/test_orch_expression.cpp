// MG-212 expression specialist: per-track/section profiles, arbitrary velocity and timing jitter (reversals of the
// residual after removing the metric-weight pattern), flat dynamics and clipping; deterministic, bounded shapes
// (phrase arch, crescendo, diminuendo, metric accent, cadence ritardando, articulation contrast) applied as plan
// revisions with exact note directives; locks, proposals through the MG-202 state and provider commentary. Fixtures are
// original inline MGL plans and hand-built notes (PPQ 96, 4/4 = 384 ticks per bar). The oracle in this file recomputes
// the jitter measure and the bounds from note lists.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/expression_specialist.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
namespace mgl = mg::mgl;
namespace orch = mg::orch;

namespace {
std::string describe(const std::vector<mgl::Diagnostic>& ds) {
    std::string s;
    for (const auto& d : ds) s += mgl::formatDiagnostic(d) + " [" + d.path + "]\n";
    return s;
}
mgl::Project projectFrom(const std::string& text) {
    auto r = mgl::parseText(text);
    if (!r.ok()) qFatal("parse: %s", describe(r.diagnostics).c_str());
    mgl::Project p;
    p.plan = *r.document;
    auto c = mgl::compile(p.plan);
    if (!c.ok()) qFatal("compile: %s", describe(c.diagnostics).c_str());
    p.score = *c.composition;
    return p;
}
const char* kFixture =
    "MGL 1\nCOMPOSITION \"Expression fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS { ENERGY 0.3 }\n"
    "SECTION B 4 BARS { ENERGY 0.8 }\nHARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK PAD { ENGINE pad_voice_led; ROLE pad }\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";
const char* kHand = "MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 8 BARS\nTRACK LD { ROLE lead }\n";
constexpr Tick kBar = 384;
std::unique_ptr<orch::CompositionState> makeState(mgl::Project p) {
    auto r = orch::CompositionState::create(std::move(p));
    if (!r.ok()) qFatal("create: %s", r.error.message.c_str());
    return std::move(r.state);
}
void approveLock(orch::CompositionState& st, const orch::LockEdit& e) {
    auto req = orch::requestOn(*st.current(), "user", orch::ChangeKind::LockUpdate);
    req.lockEdits = {e};
    auto s = st.stage(req);
    if (!s.ok()) qFatal("lock: %s", s.error.message.c_str());
    if (!st.approve({s.pending->id, s.pending->baseRevision, "user"}).ok()) qFatal("lock approve");
}
Track* trackOf(Composition& c, const std::string& name) {
    for (auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
const Track* track(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
void put(mgl::Project& p, const std::string& name, Tick start, int pitch, int velocity, Tick dur = 96) {
    Track* t = trackOf(p.score, name);
    if (!t) qFatal("no track %s", name.c_str());
    Note n;
    n.id = p.score.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = velocity;
    t->notes.push_back(n);
    t->sortEvents();
}
orch::Snapshot snap(const mgl::Project& p) { return orch::buildSnapshot(p, {}, 1, 0); }
const orch::ExprFinding* find(const orch::ExprReview& r, const std::string& code, const std::string& trk = {}) {
    for (const auto& f : r.findings)
        if (f.code == code && (trk.empty() || f.track == trk)) return &f;
    return nullptr;
}
std::vector<Note> notesIn(const Composition& c, const std::string& name, Tick s0, Tick s1) {
    std::vector<Note> out;
    for (const auto& n : track(c, name)->notes)
        if (n.start >= s0 && n.start < s1) out.push_back(n);
    std::sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return out;
}
// Alternating velocities by onset index inside [s0, s1) (arbitrary jitter).
void jitterify(mgl::Project& p, const std::string& name, Tick s0, Tick s1) {
    std::map<Tick, int> index;
    for (const auto& n : track(p.score, name)->notes)
        if (n.start >= s0 && n.start < s1) index.emplace(n.start, 0);
    int k = 0;
    for (auto& [t, i] : index) i = k++;
    for (auto& n : trackOf(p.score, name)->notes)
        if (index.count(n.start)) n.velocity = index[n.start] % 2 ? 62 : 98;
}
// Independent oracle (spec Clarifications): reversals of the weight-centred residual.
int weightOf(Tick t) {
    const Tick in = t % kBar;
    if (in == 0) return 3;
    if (in == kBar / 2) return 2;
    if (in % 96 == 0) return 1;
    return 0;
}
double oracleVelocityJitter(const std::vector<Note>& notes) {
    std::map<Tick, std::vector<int>> on;
    for (const auto& n : notes) on[n.start].push_back(n.velocity);
    std::vector<std::pair<Tick, double>> v;
    for (const auto& [t, vs] : on) {
        double s = 0;
        for (int x : vs) s += x;
        v.push_back({t, std::round(s / vs.size())});
    }
    if (v.size() < 3) return 0;
    std::map<int, std::pair<double, int>> group;
    for (const auto& [t, x] : v) {
        group[weightOf(t)].first += x;
        group[weightOf(t)].second += 1;
    }
    std::vector<double> r;
    for (const auto& [t, x] : v) r.push_back(x - group[weightOf(t)].first / group[weightOf(t)].second);
    int rev = 0;
    for (std::size_t i = 1; i + 1 < r.size(); ++i) {
        const double a = r[i] - r[i - 1], b = r[i + 1] - r[i];
        if (a * b < 0 && std::abs(a) >= 6 && std::abs(b) >= 6) ++rev;
    }
    return static_cast<double>(rev) / static_cast<double>(r.size() - 2);
}
mgl::Project applyPlan(const mgl::Project& base, const orch::ExprCandidate& c) {
    mgl::CompileOptions o;
    o.seed = c.seed;
    o.base = &base.score;
    auto r = mgl::compile(c.plan, o);
    if (!r.ok()) qFatal("compile candidate: %s", describe(r.diagnostics).c_str());
    mgl::Project p;
    p.plan = c.plan;
    p.score = *r.composition;
    return p;
}
bool sameContent(const Note& a, const Note& b) {
    return a.start == b.start && a.duration == b.duration && a.pitch == b.pitch && a.velocity == b.velocity && a.articulation == b.articulation;
}
ai::ProviderCapabilities mockCaps() {
    auto c = ai::claudeCapabilities();
    c.kind = ai::ProviderKind::Mock;
    c.remote = false;
    return c;
}
ai::StructuredResponse okText(std::string t) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = std::move(t);
    r.stopReason = ai::StopReason::EndTurn;
    return r;
}
std::string why(const orch::ExprResult& r) {
    std::string s = r.error.code + " " + r.error.message;
    for (const auto& d : r.dropped) s += "\n  " + d;
    return s;
}
mgl::Project jitteryFixture() {
    auto p = projectFrom(kFixture);
    jitterify(p, "LEAD", 0, 4 * kBar);
    return p;
}
const orch::ExprCandidate* byShape(const orch::ExprResult& r, orch::ExprShape s) {
    for (const auto& c : r.candidates)
        if (c.shape == s) return &c;
    return nullptr;
}
}  // namespace

class TestOrchExpression : public QObject {
    Q_OBJECT
private slots:
    void roleProfile();
    void shapeNamesAndWeights();
    void velocityJitterFound();
    void timingJitterFound();
    void structuredNotJitter();
    void flatAndClipped();
    void shortSectionNotJudged();
    void noTracks();
    void velocityShapesRemoveJitter();
    void ritardandoBounded();
    void articulationContrast();
    void neverIncreasesJitter();
    void deterministicAndSeedFree();
    void outsideUnchanged();
    void energyRanking();
    void badRequests();
    void lockedBarsKept();
    void lockedRefused();
    void proposalThroughState();
    void providerCommentary();
};

void TestOrchExpression::roleProfile() {
    const auto* p = orch::findRoleProfile("expression_specialist");
    QVERIFY(p && p->proposesChanges);
}

void TestOrchExpression::shapeNamesAndWeights() {
    QCOMPARE(orch::allExprShapes().size(), std::size_t(6));
    for (auto s : orch::allExprShapes()) QCOMPARE(*orch::exprShapeFromName(orch::exprShapeName(s)), s);
    QVERIFY(!orch::exprShapeFromName("swing").has_value());
    auto p = projectFrom(kHand);
    const auto& c = p.score;
    QCOMPARE(orch::expressionWeight(c, 0), 3);
    QCOMPARE(orch::expressionWeight(c, 192), 2);
    QCOMPARE(orch::expressionWeight(c, 96), 1);
    QCOMPARE(orch::expressionWeight(c, 48), 0);
    auto q = projectFrom("MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 3/4\nSECTION A 2 BARS\nTRACK LD { ROLE lead }\n");
    QCOMPARE(orch::expressionWeight(q.score, 288), 3);  // bar 2 of 3/4
    QCOMPARE(orch::expressionWeight(q.score, 144), 0);  // no half-bar accent in 3/4
    QCOMPARE(orch::expressionWeight(q.score, 192), 1);
}

void TestOrchExpression::velocityJitterFound() {
    auto p = projectFrom(kHand);
    for (int i = 0; i < 16; ++i) put(p, "LD", i * 128, 72, i % 2 ? 70 : 90);
    const auto r = orch::analyseExpression(snap(p));
    const auto* f = find(r, "expr.velocity_jitter", "LD");
    QVERIFY(f);
    QCOMPARE(f->bar, 1);
    QCOMPARE(f->section, std::string("A"));
    QVERIFY(f->explanation.find("Bar 1") != std::string::npos);
    QCOMPARE(r.profiles.size(), std::size_t(1));
    QVERIFY(std::abs(r.profiles.front().velocityJitter - oracleVelocityJitter(track(p.score, "LD")->notes)) < 1e-4);
    QVERIFY(r.profiles.front().velocityJitter >= orch::kExprJitterLimit);
}

void TestOrchExpression::timingJitterFound() {
    auto p = projectFrom(kHand);
    for (int i = 0; i < 16; ++i) put(p, "LD", 96 + i * 96 + (i % 2 ? -6 : 6), 72, 80, 48);
    const auto r = orch::analyseExpression(snap(p));
    QVERIFY(find(r, "expr.timing_jitter", "LD"));
    QVERIFY(!find(r, "expr.velocity_jitter", "LD"));
    QVERIFY(r.profiles.front().timingJitter >= orch::kExprJitterLimit);
}

void TestOrchExpression::structuredNotJitter() {
    {  // a smooth crescendo
        auto p = projectFrom(kHand);
        for (int i = 0; i < 16; ++i) put(p, "LD", i * 96, 72, 40 + 4 * i);
        const auto r = orch::analyseExpression(snap(p));
        QVERIFY(!find(r, "expr.velocity_jitter"));
        QVERIFY(!find(r, "expr.flat_dynamics"));
    }
    {  // a strong-weak eighth-note accent pattern
        auto p = projectFrom(kHand);
        for (int i = 0; i < 16; ++i) put(p, "LD", i * 48, 72, i % 2 ? 60 : 100, 48);
        const auto r = orch::analyseExpression(snap(p));
        QVERIFY(!find(r, "expr.velocity_jitter"));
        QVERIFY(oracleVelocityJitter(track(p.score, "LD")->notes) < orch::kExprJitterLimit);
    }
}

void TestOrchExpression::flatAndClipped() {
    auto p = projectFrom(kHand);
    for (int i = 0; i < 8; ++i) put(p, "LD", i * 96, 72, 80);
    const auto r = orch::analyseExpression(snap(p));
    const auto* f = find(r, "expr.flat_dynamics", "LD");
    QVERIFY(f && f->severity == orch::FindingSeverity::Info);
    auto q = projectFrom(kHand);
    for (int i = 0; i < 4; ++i) put(q, "LD", i * 96, 72, i == 2 ? 127 : 80 + i);
    const auto r2 = orch::analyseExpression(snap(q));
    const auto* c = find(r2, "expr.clipped", "LD");
    QVERIFY(c && c->severity == orch::FindingSeverity::Warning && c->tick == 192);
    QCOMPARE(r2.profiles.front().clipped, 1);
}

void TestOrchExpression::shortSectionNotJudged() {
    auto p = projectFrom(kHand);
    for (int i = 0; i < 7; ++i) put(p, "LD", i * 128, 72, i % 2 ? 70 : 90);
    const auto r = orch::analyseExpression(snap(p));
    QVERIFY(!find(r, "expr.velocity_jitter"));
    QVERIFY(!find(r, "expr.flat_dynamics"));
}

void TestOrchExpression::noTracks() {
    const auto r = orch::analyseExpression(snap(projectFrom("MGL 1\nPPQ 96\nKEY C_MAJOR\nSECTION A 2 BARS\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n")));
    QCOMPARE(r.error, std::string("orch.expr.no_tracks"));
}

void TestOrchExpression::velocityShapesRemoveJitter() {
    const auto p = jitteryFixture();
    const auto before = notesIn(p.score, "LEAD", 0, 4 * kBar);
    QVERIFY(before.size() >= 8);
    const auto review = orch::analyseExpression(snap(p), {"LEAD"});
    QVERIFY2(find(review, "expr.velocity_jitter", "LEAD"), review.summary.c_str());
    // notes crossing into section B are kept as they are; the base is the mean of the shaped notes
    double sum = 0;
    int count = 0;
    for (const auto& n : before)
        if (n.end() <= 4 * kBar) {
            sum += n.velocity;
            ++count;
        }
    const int base = static_cast<int>(std::lround(sum / count));
    for (auto shape : {orch::ExprShape::PhraseArch, orch::ExprShape::Crescendo, orch::ExprShape::Diminuendo, orch::ExprShape::MetricAccent}) {
        for (int depth : {16, 15}) {
            auto st = makeState(p);
            orch::ExprRequest req;
            req.track = "LEAD";
            req.section = "A";
            req.shape = orch::exprShapeName(shape);
            req.depth = depth;
            const auto res = orch::proposeExpression(*st->current(), req);
            QVERIFY2(res.ok() && res.candidates.size() == 1, why(res).c_str());
            const auto& cand = res.candidates.front();
            QCOMPARE(cand.base, base);
            const auto applied = applyPlan(p, cand);
            const auto after = notesIn(applied.score, "LEAD", 0, 4 * kBar);
            QCOMPARE(after.size(), before.size());
            for (std::size_t i = 0; i < after.size(); ++i) {
                QCOMPARE(after[i].pitch, before[i].pitch);
                QCOMPARE(after[i].start, before[i].start);
                QVERIFY(after[i].velocity >= 1 && after[i].velocity <= 127);
                if (before[i].end() > 4 * kBar) {
                    QVERIFY(sameContent(after[i], before[i]));
                    continue;
                }
                QVERIFY2(std::abs(after[i].velocity - base) * 2 <= depth, (req.shape + " velocity " + std::to_string(after[i].velocity)).c_str());
            }
            const auto r = orch::analyseExpression(snap(applied), {"LEAD"});
            // MG-894: only the shaped section A is judged; section B (ENERGY 0.8) now plays its engine velocities 1.15x
            // louder, which can raise their own residual above the jitter limit without any change to section A.
            bool jitterInA = false;
            for (const auto& f : r.findings) jitterInA = jitterInA || (f.code == "expr.velocity_jitter" && f.track == "LEAD" && f.section == "A");
            QVERIFY2(!jitterInA, req.shape.c_str());
            QVERIFY(oracleVelocityJitter(after) < orch::kExprJitterLimit);
            QVERIFY(cand.velocityJitterAfter < cand.velocityJitterBefore);
            QVERIFY(cand.maxVelocityOffset * 2 <= depth);
        }
    }
}

void TestOrchExpression::ritardandoBounded() {
    const auto p = projectFrom(kFixture);
    auto st = makeState(p);
    orch::ExprRequest req;
    req.track = "LEAD";
    req.section = "A";
    req.shape = "cadence_ritardando";
    const auto res = orch::proposeExpression(*st->current(), req);
    QVERIFY2(res.ok() && res.candidates.size() == 1, why(res).c_str());
    const auto& cand = res.candidates.front();
    const auto before = notesIn(p.score, "LEAD", 0, 4 * kBar);
    const auto applied = applyPlan(p, cand);
    const auto after = notesIn(applied.score, "LEAD", 0, 4 * kBar);
    QCOMPARE(after.size(), before.size());
    const Tick maxShift = 96 / 12;
    for (std::size_t i = 0; i < after.size(); ++i) {
        QCOMPARE(after[i].pitch, before[i].pitch);
        QCOMPARE(after[i].velocity, before[i].velocity);
        const Tick shift = after[i].start - before[i].start;
        if (before[i].start < 3 * kBar || before[i].end() > 4 * kBar) QCOMPARE(shift, Tick(0));
        QVERIFY(shift >= 0 && shift <= maxShift);
        QVERIFY(after[i].end() <= 4 * kBar);
        QVERIFY(after[i].duration >= 1);
    }
    QVERIFY(cand.maxShift > 0 && cand.maxShift <= maxShift);
}

void TestOrchExpression::articulationContrast() {
    const auto p = projectFrom(kFixture);
    auto st = makeState(p);
    orch::ExprRequest req;
    req.track = "LEAD";
    req.section = "A";
    req.shape = "articulation_contrast";
    const auto res = orch::proposeExpression(*st->current(), req);
    QVERIFY2(res.ok() && res.candidates.size() == 1, why(res).c_str());
    const auto before = notesIn(p.score, "LEAD", 0, 4 * kBar);
    const auto after = notesIn(applyPlan(p, res.candidates.front()).score, "LEAD", 0, 4 * kBar);
    QCOMPARE(after.size(), before.size());
    for (std::size_t i = 0; i < after.size(); ++i) {
        QCOMPARE(after[i].start, before[i].start);
        QCOMPARE(after[i].duration, before[i].duration);
        QCOMPARE(after[i].velocity, before[i].velocity);
        if (before[i].end() > 4 * kBar) continue;
        const Articulation want = before[i].duration <= 48 ? Articulation::Staccato : before[i].duration >= 192 ? Articulation::Legato : Articulation::Normal;
        QCOMPARE(after[i].articulation, want);  // synth_lead supports all articulations
    }
}

void TestOrchExpression::neverIncreasesJitter() {
    auto st = makeState(jitteryFixture());
    orch::ExprRequest req;
    req.track = "LEAD";
    req.section = "A";
    const auto res = orch::proposeExpression(*st->current(), req);
    QVERIFY2(res.ok() && res.candidates.size() >= 4, why(res).c_str());
    for (const auto& c : res.candidates) {
        const bool velocityShape = c.shape != orch::ExprShape::CadenceRitardando && c.shape != orch::ExprShape::ArticulationContrast;
        if (velocityShape) QVERIFY(c.velocityJitterAfter <= c.velocityJitterBefore + 1e-9);
        if (c.shape == orch::ExprShape::CadenceRitardando) QVERIFY(c.timingJitterAfter <= c.timingJitterBefore + 1e-9);
        for (std::size_t i = 0; i < c.after.size(); ++i) {
            if (velocityShape) QCOMPARE(c.after[i].start, c.before[i].start);  // onsets untouched
            else QCOMPARE(c.after[i].velocity, c.before[i].velocity);        // velocities untouched
        }
    }
}

void TestOrchExpression::deterministicAndSeedFree() {
    auto st = makeState(jitteryFixture());
    orch::ExprRequest req;
    req.track = "LEAD";
    req.section = "A";
    orch::RoleContext a, b;
    b.seed = 99;
    const auto x = orch::proposeExpression(*st->current(), req, a);
    const auto y = orch::proposeExpression(*st->current(), req, b);
    QVERIFY(x.ok());
    QCOMPARE(x.candidates.size(), y.candidates.size());
    for (std::size_t i = 0; i < x.candidates.size(); ++i) {
        QCOMPARE(x.candidates[i].id, y.candidates[i].id);
        QVERIFY(x.candidates[i].after == y.candidates[i].after);
        QVERIFY(mgl::sameAst(x.candidates[i].plan, y.candidates[i].plan));
        QCOMPARE(x.candidates[i].score, y.candidates[i].score);
    }
}

void TestOrchExpression::outsideUnchanged() {
    const auto p = jitteryFixture();
    auto st = makeState(p);
    orch::ExprRequest req;
    req.track = "LEAD";
    req.section = "A";
    req.shape = "crescendo";
    const auto res = orch::proposeExpression(*st->current(), req);
    QVERIFY2(res.ok(), why(res).c_str());
    const auto applied = applyPlan(p, res.candidates.front());
    for (const char* name : {"LEAD", "PAD", "DRUMS"}) {
        const Tick from = std::string(name) == "LEAD" ? 4 * kBar : 0;
        const auto a = notesIn(p.score, name, from, 8 * kBar), b = notesIn(applied.score, name, from, 8 * kBar);
        QCOMPARE(a.size(), b.size());
        for (std::size_t i = 0; i < a.size(); ++i) QVERIFY2(sameContent(a[i], b[i]), name);
    }
    QVERIFY(orch::lockViolations(p.score, applied.score).empty());
}

void TestOrchExpression::energyRanking() {
    auto st = makeState(jitteryFixture());
    orch::ExprRequest req;
    req.track = "LEAD";
    req.section = "A";  // energy 0.3, next section 0.8
    const auto res = orch::proposeExpression(*st->current(), req);
    QVERIFY2(res.ok(), why(res).c_str());
    const auto* up = byShape(res, orch::ExprShape::Crescendo);
    const auto* down = byShape(res, orch::ExprShape::Diminuendo);
    QVERIFY(up && down);
    QVERIFY(up->score > down->score);
    std::size_t iu = 0, id = 0;
    for (std::size_t i = 0; i < res.candidates.size(); ++i) {
        if (&res.candidates[i] == up) iu = i;
        if (&res.candidates[i] == down) id = i;
    }
    QVERIFY(iu < id);
}

void TestOrchExpression::badRequests() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    auto code = [&](orch::ExprRequest r) { return orch::proposeExpression(*s, r).error.code; };
    orch::ExprRequest ok;
    ok.track = "LEAD";
    ok.section = "A";
    auto r = ok;
    r.shape = "swing";
    QCOMPARE(code(r), std::string("orch.expr.bad_request"));
    r = ok;
    r.track = "NOPE";
    QCOMPARE(code(r), std::string("orch.expr.bad_request"));
    r = ok;
    r.track = "DRUMS";
    QCOMPARE(code(r), std::string("orch.expr.bad_request"));
    r = ok;
    r.section = "Z";
    QCOMPARE(code(r), std::string("orch.expr.bad_request"));
    r = ok;
    r.depth = 0;
    QCOMPARE(code(r), std::string("orch.expr.bad_request"));
    r.depth = 41;
    QCOMPARE(code(r), std::string("orch.expr.bad_request"));
    r = ok;
    r.maxShift = 25;  // above PPQ/4 = 24
    QCOMPARE(code(r), std::string("orch.expr.bad_request"));
}

void TestOrchExpression::lockedBarsKept() {
    auto st = makeState(projectFrom(kFixture));  // the plan reproduces the score, so kept bars stay exact on recompile
    const auto& c0 = st->current()->project.score;
    const Note* target = nullptr;
    for (const auto& n : track(c0, "LEAD")->notes)
        if (n.start >= kBar && n.end() <= 2 * kBar) {
            target = &n;
            break;
        }
    QVERIFY(target);
    const Note locked0 = *target;
    orch::LockEdit e;
    e.target = orch::LockTarget::Note;
    e.noteId = target->id;
    approveLock(*st, e);
    const auto s = st->current();
    orch::ExprRequest req;
    req.track = "LEAD";
    req.section = "A";
    req.shape = "crescendo";
    const auto res = orch::proposeExpression(*s, req);
    QVERIFY2(res.ok() && !res.candidates.empty(), why(res).c_str());
    const auto& cand = res.candidates.front();
    QVERIFY(std::any_of(cand.keptBars.begin(), cand.keptBars.end(), [](const auto& kb) { return kb.first == 2; }));
    QVERIFY(std::find(cand.shapedBars.begin(), cand.shapedBars.end(), 2) == cand.shapedBars.end());
    QVERIFY(!cand.shapedBars.empty());
    auto staged = st->stage(orch::expressionProposal(*s, cand));
    QVERIFY2(staged.ok(), (staged.error.code + " " + staged.error.message).c_str());
    auto c = st->approve({staged.pending->id, staged.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    const auto& after = track(c.snapshot->project.score, "LEAD")->notes;
    QVERIFY(std::any_of(after.begin(), after.end(), [&](const Note& n) { return n.locked && sameContent(n, locked0); }));
    // every note of bar 2 is unchanged
    const auto b2before = notesIn(s->project.score, "LEAD", kBar, 2 * kBar), b2after = notesIn(c.snapshot->project.score, "LEAD", kBar, 2 * kBar);
    QCOMPARE(b2before.size(), b2after.size());
    for (std::size_t i = 0; i < b2before.size(); ++i) QVERIFY(sameContent(b2before[i], b2after[i]));
}

void TestOrchExpression::lockedRefused() {
    for (const auto target : {orch::LockTarget::Track, orch::LockTarget::Section}) {
        auto st = makeState(projectFrom(kFixture));
        orch::LockEdit e;
        e.target = target;
        e.name = target == orch::LockTarget::Track ? "LEAD" : "A";
        approveLock(*st, e);
        orch::ExprRequest req;
        req.track = "LEAD";
        req.section = "A";
        const auto r = orch::proposeExpression(*st->current(), req);
        QCOMPARE(r.error.code, std::string("orch.expr.locked"));
        QVERIFY(r.candidates.empty());
    }
}

void TestOrchExpression::proposalThroughState() {
    auto st = makeState(jitteryFixture());
    const auto before = st->current();
    orch::ExprRequest req;
    req.track = "LEAD";
    req.section = "A";
    req.shape = "phrase_arch";
    const auto res = orch::proposeExpression(*before, req);
    QVERIFY2(res.ok() && !res.candidates.empty(), why(res).c_str());
    const auto& cand = res.candidates.front();
    const auto prop = orch::expressionProposal(*before, cand);
    QCOMPARE(prop.author, std::string("expression_specialist"));
    QCOMPARE(prop.kind, orch::ChangeKind::PlanRevision);
    QVERIFY(!prop.rationale.empty());
    auto s = st->stage(prop);
    QVERIFY2(s.ok(), (s.error.code + " " + s.error.message).c_str());
    QCOMPARE(st->current().get(), before.get());
    auto c = st->approve({s.pending->id, s.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    const auto after = notesIn(c.snapshot->project.score, "LEAD", 0, 4 * kBar);
    std::vector<Note> want = cand.after;
    std::sort(want.begin(), want.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    std::vector<Note> shaped;
    for (const auto& n : after)
        if (std::any_of(want.begin(), want.end(), [&](const Note& w) { return w.start == n.start && w.pitch == n.pitch; })) shaped.push_back(n);
    QCOMPARE(shaped.size(), want.size());
    for (std::size_t i = 0; i < want.size(); ++i) QVERIFY(sameContent(shaped[i], want[i]));
}

void TestOrchExpression::providerCommentary() {
    auto st = makeState(jitteryFixture());
    const auto offline = orch::analyseExpression(*st->current());
    QVERIFY(offline.error.empty());
    {
        ai::ScriptedModelProvider mock("scripted-expr", mockCaps(), {okText(R"({"commentary":"Uneven lead velocities; a phrase arch would smooth them."})")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::analyseExpression(*st->current(), {}, ctx);
        QCOMPARE(r.commentary, std::string("Uneven lead velocities; a phrase arch would smooth them."));
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Mock);
        QVERIFY(r.provenance.label().find("not a real model") != std::string::npos);
        QVERIFY(!orch::promptMinimizationViolation(mock.lastRequest(), ctx.budget).has_value());
        QCOMPARE(r.findings.size(), offline.findings.size());
    }
    {
        ai::ScriptedModelProvider mock("scripted-expr", mockCaps(), {okText("not json")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::analyseExpression(*st->current(), {}, ctx);
        QVERIFY(r.commentary.empty());
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Offline);
    }
    QCOMPARE(orch::expressionReviewToJson(offline).dump(), orch::expressionReviewToJson(orch::analyseExpression(*st->current())).dump());
}

MG_QTEST_GUILESS_MAIN(test_orch_expression, TestOrchExpression)
#include "test_orch_expression.moc"
