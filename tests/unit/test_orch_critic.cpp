// MG-216 independent critic: structured, bar- and track-localized findings from registered symbolic metrics
// (MG-272 localization), unknown metrics reported, no listening claims, independence from the proposing roles (input
// built only from the score and intent constraints; explicit context recorded and never changing findings), lock
// marking, MG-281 critique schema conversion and provider commentary. Fixtures are original hand-built notes and
// inline MGL plans (PPQ 96, 4/4 = 384 ticks per bar). The oracle in this file recomputes the stepwise ratio of a bar.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/evolution/critic_guided.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/independent_critic.h"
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
constexpr Tick kBar = 384;
const char* kHand = "MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\nTRACK LD { ROLE lead }\n";
// Eight bars of stepwise eighth notes; bar 5 leaps by sixths, sevenths and octaves.
mgl::Project handScore() {
    auto p = projectFrom(kHand);
    Track* t = nullptr;
    for (auto& x : p.score.tracks)
        if (x.name == "LD") t = &x;
    const int step[] = {60, 62, 64, 65, 67, 65, 64, 62};
    const int leap[] = {60, 69, 59, 71, 60, 72, 57, 70};
    for (int b = 0; b < 8; ++b)
        for (int k = 0; k < 8; ++k) {
            Note n;
            n.id = p.score.allocateId();
            n.start = b * kBar + k * 48;
            n.duration = 48;
            n.pitch = b == 4 ? leap[k] : step[k];
            t->notes.push_back(n);
        }
    t->sortEvents();
    return p;
}
const char* kFixture =
    "MGL 1\nCOMPOSITION \"Critic fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY { C | Am | F | G }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";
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
orch::CriticInput inputOf(const mgl::Project& p) { return orch::criticInputFrom(orch::buildSnapshot(p, {}, 1, 0)); }
const orch::CriticFinding* findBar(const orch::CriticReport& r, int bar) {
    for (const auto& f : r.findings)
        if (f.kind == "bar" && f.bar == bar) return &f;
    return nullptr;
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
// Oracle: share of melodic intervals of at most 2 semitones between consecutive notes starting in the bar.
double oracleStepwise(const Composition& c, int bar0) {
    std::vector<int> ps;
    for (const auto& n : c.tracks.front().notes)
        if (n.start >= bar0 * kBar && n.start < (bar0 + 1) * kBar) ps.push_back(n.pitch);
    int steps = 0;
    for (std::size_t i = 1; i < ps.size(); ++i) steps += std::abs(ps[i] - ps[i - 1]) <= 2 ? 1 : 0;
    return ps.size() < 2 ? 0.0 : static_cast<double>(steps) / static_cast<double>(ps.size() - 1);
}
}  // namespace

class TestOrchCritic : public QObject {
    Q_OBJECT
private slots:
    void roleProfile();
    void barLocalized();
    void structuredActionable();
    void unknownsReported();
    void noListeningClaims();
    void badOptions();
    void independence();
    void explicitContext();
    void lockedMarked();
    void critiqueSchema();
    void deterministicBounded();
    void providerCommentary();
};

void TestOrchCritic::roleProfile() {
    const auto* p = orch::findRoleProfile("independent_critic");
    QVERIFY(p);
    QVERIFY(!p->proposesChanges);
}

void TestOrchCritic::barLocalized() {
    const auto p = handScore();
    orch::CriticOptions o;
    o.metrics = {"melody.stepwise_ratio"};
    const auto r = orch::critique(inputOf(p), o);
    QVERIFY2(r.error.empty(), r.summary.c_str());
    const auto* f = findBar(r, 5);
    QVERIFY2(f, r.summary.c_str());
    QCOMPARE(f->metric, std::string("melody.stepwise_ratio"));
    QCOMPARE(f->bars, 1);
    QCOMPARE(f->area, evo::CritiqueArea::Melody);
    QCOMPARE(f->suggestedRole, std::string("melody_specialist"));
    QVERIFY(f->deviation < 0);
    QVERIFY(f->value < f->typical);
    QVERIFY(oracleStepwise(p.score, 4) < oracleStepwise(p.score, 0));  // the oracle agrees on the direction
    QVERIFY(f->text.rfind("Bar 5:", 0) == 0);
    QCOMPARE(f->noteIds.size(), std::size_t(8));
    // no other bar is flagged for this metric (every other bar is stepwise)
    for (const auto& g : r.findings)
        if (g.kind == "bar") QCOMPARE(g.bar, 5);
}

void TestOrchCritic::structuredActionable() {
    auto st = makeState(projectFrom(kFixture));
    orch::CriticOptions o;
    o.flagThreshold = 0.05;
    const auto r = orch::critique(orch::criticInputFrom(*st->current()), o);
    QVERIFY(r.error.empty());
    QVERIFY(!r.findings.empty());
    const int total = st->current()->project.score.totalBars();
    for (const auto& f : r.findings) {
        QVERIFY(!f.id.empty() && !f.metric.empty() && !f.text.empty() && !f.suggestion.empty() && !f.suggestedRole.empty());
        QVERIFY(f.bar >= 1 && f.bar + f.bars - 1 <= std::max(total, 1));
        QVERIFY(f.severity >= 0 && f.severity <= 1 && f.confidence >= 0 && f.confidence <= 1);
        QVERIFY(f.kind == "bar" || f.kind == "track" || f.kind == "phrase");
        if (f.kind == "track") QVERIFY(!f.track.empty());
        QVERIFY(orch::findRoleProfile(f.suggestedRole) != nullptr);
    }
    for (std::size_t i = 1; i < r.findings.size(); ++i) QVERIFY(r.findings[i - 1].severity >= r.findings[i].severity);
}

void TestOrchCritic::unknownsReported() {
    const auto p = handScore();  // no chords, single voice
    orch::CriticOptions o;
    o.metrics = {"melody.stepwise_ratio", "harmony.chord_tone_ratio"};
    const auto r = orch::critique(inputOf(p), o);
    QVERIFY(r.error.empty());
    QVERIFY(std::any_of(r.unknowns.begin(), r.unknowns.end(), [](const orch::CriticUnknown& u) { return u.metric == "harmony.chord_tone_ratio" && !u.reason.empty(); }));
    QVERIFY(std::none_of(r.findings.begin(), r.findings.end(), [](const orch::CriticFinding& f) { return f.metric == "harmony.chord_tone_ratio"; }));
    QVERIFY(r.summary.find("unknown") != std::string::npos);
}

void TestOrchCritic::noListeningClaims() {
    auto st = makeState(projectFrom(kFixture));
    orch::CriticOptions o;
    o.flagThreshold = 0.05;
    const auto r = orch::critique(orch::criticInputFrom(*st->current()), o);
    for (const auto& f : r.findings) {
        QVERIFY2(!orch::claimsListening(f.text), f.text.c_str());
        QVERIFY2(!orch::claimsListening(f.suggestion), f.suggestion.c_str());
    }
    QVERIFY(!orch::claimsListening(r.summary));
    QVERIFY(r.basis.find("no audio") != std::string::npos);
    QVERIFY(orch::claimsListening("I heard a clash in bar 3"));
    QVERIFY(orch::claimsListening("It sounds muddy"));
    QVERIFY(!orch::claimsListening("Bar 3 measures 0.20 against 0.65"));
}

void TestOrchCritic::badOptions() {
    const auto in = inputOf(handScore());
    orch::CriticOptions o;
    o.metrics = {"no.such_metric"};
    QCOMPARE(orch::critique(in, o).error, std::string("orch.critic.bad_options"));
    o.metrics = {"melody.stepwise_ratio", "melody.stepwise_ratio"};
    QCOMPARE(orch::critique(in, o).error, std::string("orch.critic.bad_options"));
    o = {};
    o.flagThreshold = 0;
    QCOMPARE(orch::critique(in, o).error, std::string("orch.critic.bad_options"));
    o = {};
    o.maxFindings = 0;
    QCOMPARE(orch::critique(in, o).error, std::string("orch.critic.bad_options"));
    orch::CriticInput many = in;
    many.context.assign(9, "x");
    QCOMPARE(orch::critique(many, {}).error, std::string("orch.critic.bad_options"));
    orch::CriticInput empty;
    QCOMPARE(orch::critique(empty, {}).error, std::string("orch.critic.empty_score"));
}

void TestOrchCritic::independence() {
    // a proposal with a distinctive rationale is approved; the critic sees only the resulting score
    auto st = makeState(projectFrom(kFixture));
    const auto s0 = st->current();
    auto req = orch::requestOn(*s0, "melody_specialist", orch::ChangeKind::Transaction);
    mgl::TxOp op;
    op.kind = mgl::TxOpKind::RegeneratePhrase;
    op.track = "LEAD";
    op.from = 2;
    op.to = 3;
    op.seed = 77;
    req.transaction.ops = {op};
    req.rationale = "ZEBRA-RATIONALE: the melody specialist thinks bar 2 is perfect";
    auto staged = st->stage(req);
    QVERIFY(staged.ok());
    auto c = st->approve({staged.pending->id, staged.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    orch::CriticOptions o;
    o.flagThreshold = 0.05;
    const auto afterApproval = orch::critique(orch::criticInputFrom(*c.snapshot), o);
    // the same score in a fresh snapshot with no history
    const auto fresh = orch::critique(inputOf(c.snapshot->project), o);
    QCOMPARE(orch::criticReportToJson(afterApproval).dump(), orch::criticReportToJson(fresh).dump());
    QVERIFY(orch::criticReportToJson(afterApproval).dump().find("ZEBRA") == std::string::npos);
    QCOMPARE(afterApproval.inputs, (std::vector<std::string>{"score", "intent constraints"}));
}

void TestOrchCritic::explicitContext() {
    auto in = inputOf(projectFrom(kFixture));
    orch::CriticOptions o;
    o.flagThreshold = 0.05;
    const auto plain = orch::critique(in, o);
    in.context = {"proposal p3 rationale: smoother line in bars 2-3"};
    const auto withCtx = orch::critique(in, o);
    QCOMPARE(withCtx.findings.size(), plain.findings.size());
    for (std::size_t i = 0; i < plain.findings.size(); ++i) {
        QCOMPARE(withCtx.findings[i].id, plain.findings[i].id);
        QCOMPARE(withCtx.findings[i].text, plain.findings[i].text);
    }
    QCOMPARE(withCtx.inputs.back(), std::string("explicit context (1)"));
    QCOMPARE(withCtx.context.size(), std::size_t(1));
}

void TestOrchCritic::lockedMarked() {
    auto st = makeState(handScore());
    orch::LockEdit e;
    e.target = orch::LockTarget::Track;
    e.name = "LD";
    approveLock(*st, e);
    orch::CriticOptions o;
    o.metrics = {"melody.stepwise_ratio"};
    const auto r = orch::critique(orch::criticInputFrom(*st->current()), o);
    const auto* f = findBar(r, 5);
    QVERIFY(f && f->locked);
    QVERIFY(f->text.find("locked") != std::string::npos);
}

void TestOrchCritic::critiqueSchema() {
    auto st = makeState(projectFrom(kFixture));
    orch::CriticOptions o;
    o.flagThreshold = 0.05;
    const auto r = orch::critique(orch::criticInputFrom(*st->current()), o);
    const auto crit = orch::toCritique(r);
    QCOMPARE(crit.findings.size(), std::min(r.findings.size(), evo::kMaxCritiqueFindings));
    QCOMPARE(crit.source, evo::CritiqueSource::Offline);
    auto parsed = evo::critiqueFromJson(evo::critiqueToJson(crit));
    QVERIFY2(parsed.ok(), parsed.ok() ? "" : parsed.error().message.c_str());
    const auto plan = evo::critiqueToOperators(crit, st->current()->project.score);
    QCOMPARE(plan.operators.size() + plan.rejections.size(), crit.findings.size());
}

void TestOrchCritic::deterministicBounded() {
    auto in = inputOf(projectFrom(kFixture));
    orch::CriticOptions o;
    o.flagThreshold = 0.01;
    o.maxFindings = 3;
    const auto a = orch::critique(in, o), b = orch::critique(in, o);
    QCOMPARE(orch::criticReportToJson(a).dump(), orch::criticReportToJson(b).dump());
    QVERIFY(a.findings.size() <= 3);
}

void TestOrchCritic::providerCommentary() {
    const auto in = inputOf(handScore());
    orch::CriticOptions o;
    o.metrics = {"melody.stepwise_ratio"};
    const auto offline = orch::critique(in, o);
    {
        ai::ScriptedModelProvider mock("scripted-critic", mockCaps(), {okText(R"({"commentary":"Bar 5 is the only leap-heavy bar by the stepwise measure."})")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::critique(in, o, ctx);
        QCOMPARE(r.commentary, std::string("Bar 5 is the only leap-heavy bar by the stepwise measure."));
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Mock);
        QVERIFY(r.provenance.label().find("not a real model") != std::string::npos);
        QVERIFY(!orch::promptMinimizationViolation(mock.lastRequest(), ctx.budget).has_value());
        QCOMPARE(r.findings.size(), offline.findings.size());
    }
    {
        ai::ScriptedModelProvider mock("scripted-critic", mockCaps(), {okText(R"({"commentary":"I listened to it and bar 5 sounds wrong."})")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::critique(in, o, ctx);
        QVERIFY(r.commentary.empty());
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Offline);
        QVERIFY(r.provenance.fallbackReason.find("listening") != std::string::npos);
    }
}

MG_QTEST_GUILESS_MAIN(test_orch_critic, TestOrchCritic)
#include "test_orch_critic.moc"
