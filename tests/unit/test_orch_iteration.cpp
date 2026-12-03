// MG-219 critique iteration: bounded critique -> revise rounds on a private copy (MG-216 critic, MG-217 revision),
// acceptance by measured finding load with a margin, stagnation and budget stops, traceable rounds, rollback proposals
// through the MG-202 state, honest reporting. Fixtures are original inline MGL plans (PPQ 96, 4/4). The oracle in this
// file replays every recorded round independently (MGL applyTransaction) and re-measures the load with the critic.
#include "mg_test_main.h"
#include <QtTest>

#include <atomic>
#include <cmath>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/critique_iteration.h"
#include "midigenesis/orchestration/independent_critic.h"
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
    "MGL 1\nCOMPOSITION \"Iteration fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY { C | Am | F | G }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";
std::unique_ptr<orch::CompositionState> makeState() {
    auto r = orch::CompositionState::create(projectFrom(kFixture));
    if (!r.ok()) qFatal("create: %s", r.error.message.c_str());
    return std::move(r.state);
}
orch::IterationOptions opts() {
    orch::IterationOptions o;
    o.critic.flagThreshold = 0.05;
    o.maxRounds = 4;
    o.patience = 2;
    o.margin = 0.0;
    return o;
}
double oracleLoad(const Composition& score, const std::vector<orch::IntentConstraint>& constraints, const orch::CriticOptions& co) {
    orch::CriticInput in;
    in.score = score;
    in.constraints = constraints;
    const auto r = orch::critique(in, co);
    double load = 0;
    for (const auto& f : r.findings) load += std::abs(f.deviation);
    return load;
}
class CountingProvider : public ai::ModelProvider {
public:
    int requests = 0;
    std::string name() const override { return "counting-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::claudeCapabilities();
        c.kind = ai::ProviderKind::Mock;
        c.remote = false;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++requests;
        ai::StructuredResponse r;
        r.ok = true;
        r.isMock = true;
        r.text = R"({"commentary":"The measured deviations concentrate in two bars."})";
        r.stopReason = ai::StopReason::EndTurn;
        r.usage.reported = true;
        r.usage.outputTokens = 12;
        return r;
    }
};
}  // namespace

class TestOrchIteration : public QObject {
    Q_OBJECT
private slots:
    void boundedRounds();
    void acceptanceRule();
    void stagnation();
    void deterministic();
    void noFindings();
    void lockedUntouched();
    void traceable();
    void rollback();
    void providerBudget();
    void timeBudget();
    void cancellation();
    void honestReport();
    void badOptions();
    void budgetStopsBeforeNextRound();
};

void TestOrchIteration::budgetStopsBeforeNextRound() {
    CountingProvider mock;
    auto st = makeState();
    auto o = opts();
    o.provider = &mock;
    o.maxProviderCalls = 1;
    o.maxRounds = 8;
    o.patience = 3;
    const auto r = orch::iterateCritique(*st->current(), o);
    QCOMPARE(mock.requests, 1);  // the initial critique's commentary
    QVERIFY(r.rounds.empty());
    QCOMPARE(r.stop, orch::IterationStop::Budget);
    QVERIFY(r.stopDetail.find("provider budget") != std::string::npos);
}

void TestOrchIteration::boundedRounds() {
    auto st = makeState();
    const auto before = st->current()->contentRevision;
    for (int rounds : {1, 2, 4}) {
        auto o = opts();
        o.maxRounds = rounds;
        o.patience = 3;
        const auto r = orch::iterateCritique(*st->current(), o);
        QVERIFY2(r.ok(), r.error.c_str());
        QVERIFY(static_cast<int>(r.rounds.size()) <= rounds);
        QVERIFY(r.stop != orch::IterationStop::None);
        if (static_cast<int>(r.rounds.size()) == rounds && r.stop == orch::IterationStop::MaxRounds) QVERIFY(true);
    }
    QCOMPARE(st->current()->contentRevision, before);  // the shared state is never changed
    QVERIFY(st->pending().empty());
}

void TestOrchIteration::acceptanceRule() {
    auto st = makeState();
    const auto s = st->current();
    auto o = opts();
    o.margin = 0.01;
    const auto r = orch::iterateCritique(*s, o);
    QVERIFY2(r.ok(), r.error.c_str());
    QVERIFY(!r.rounds.empty());
    // independent replay
    mgl::Project current = s->project;
    QCOMPARE(mgl::revisionOf(current), r.initial.revision);
    QVERIFY(std::abs(oracleLoad(current.score, s->constraints, o.critic) - r.initial.load) < 1e-9);
    for (const auto& round : r.rounds) {
        QCOMPARE(round.before.revision, mgl::revisionOf(current));
        mgl::Project copy = current;
        auto tx = round.transaction;
        tx.baseRevision = mgl::revisionOf(copy);
        QVERIFY(mgl::applyTransaction(copy, tx).ok);
        QCOMPARE(mgl::revisionOf(copy), round.after.revision);
        const double after = oracleLoad(copy.score, s->constraints, o.critic);
        QVERIFY(std::abs(after - round.after.load) < 1e-9);
        if (round.accepted) {
            QVERIFY(after <= round.before.load - o.margin + 1e-12);
            QVERIFY(round.after.findings <= round.before.findings);
            current = copy;
        } else {
            QVERIFY(!round.reason.empty());
        }
    }
    QCOMPARE(r.final.revision, mgl::revisionOf(current));
}

void TestOrchIteration::stagnation() {
    auto st = makeState();
    auto o = opts();
    o.margin = 1000;  // unreachable
    o.patience = 2;
    o.maxRounds = 8;
    const auto r = orch::iterateCritique(*st->current(), o);
    QVERIFY(r.acceptedRounds.empty());
    for (const auto& round : r.rounds) QVERIFY(!round.accepted);
    if (r.stop == orch::IterationStop::Stagnation) QCOMPARE(static_cast<int>(r.rounds.size()), 2);
    else QCOMPARE(r.stop, orch::IterationStop::NoCandidate);
    QCOMPARE(r.final.revision, r.initial.revision);  // rolled back
}

void TestOrchIteration::deterministic() {
    auto a = makeState();
    auto b = makeState();
    const auto ra = orch::iterateCritique(*a->current(), opts());
    const auto rb = orch::iterateCritique(*b->current(), opts());
    QCOMPARE(orch::iterationResultToJson(ra).dump(), orch::iterationResultToJson(rb).dump());
}

void TestOrchIteration::noFindings() {
    auto st = makeState();
    auto o = opts();
    o.critic.flagThreshold = 1.0;
    const auto r = orch::iterateCritique(*st->current(), o);
    QVERIFY2(r.ok(), r.error.c_str());
    if (r.initial.findings == 0) {
        QCOMPARE(r.stop, orch::IterationStop::NoFindings);
        QVERIFY(r.rounds.empty());
    }
}

void TestOrchIteration::lockedUntouched() {
    auto st = makeState();
    auto req = orch::requestOn(*st->current(), "user", orch::ChangeKind::LockUpdate);
    orch::LockEdit e;
    e.target = orch::LockTarget::Track;
    e.name = "LEAD";
    req.lockEdits = {e};
    auto staged = st->stage(req);
    QVERIFY(staged.ok());
    QVERIFY(st->approve({staged.pending->id, staged.pending->baseRevision, "user"}).ok());
    const auto s = st->current();
    const auto r = orch::iterateCritique(*s, opts());
    for (const auto& round : r.rounds) QVERIFY(round.track != "LEAD");
    for (int k : r.acceptedRounds) {
        const auto p = orch::iterationProposal(*s, r, k);
        QVERIFY2(p.request, p.error.c_str());
        auto ok = st->stage(*p.request);
        QVERIFY(ok.ok());
        QVERIFY(st->reject(ok.pending->id).ok());
    }
}

void TestOrchIteration::traceable() {
    auto st = makeState();
    const auto r = orch::iterateCritique(*st->current(), opts());
    int expected = 1;
    for (const auto& round : r.rounds) {
        QCOMPARE(round.index, expected++);
        QVERIFY(!round.before.revision.empty() && !round.after.revision.empty());
        QVERIFY(!round.findingId.empty() && !round.metric.empty() && !round.track.empty());
        QVERIFY(round.bar >= 1 && round.bars >= 1 && round.seed > 0);
        QVERIFY(!round.transaction.ops.empty());
        QVERIFY(round.notesAdded + round.notesRemoved + round.notesModified > 0);
        QVERIFY(!round.reason.empty());
        QVERIFY(round.before.findings > 0);
    }
    const auto j = orch::iterationResultToJson(r);
    QCOMPARE(j["rounds"].asArray().size(), r.rounds.size());
    QCOMPARE(j["stop"].asString(), orch::iterationStopName(r.stop));
}

void TestOrchIteration::rollback() {
    auto st = makeState();
    const auto s = st->current();
    const auto r = orch::iterateCritique(*s, opts());
    QVERIFY2(!r.acceptedRounds.empty(), orch::iterationResultToJson(r).dump().c_str());
    for (int k : r.acceptedRounds) {
        const auto p = orch::iterationProposal(*s, r, k);
        QVERIFY2(p.request, p.error.c_str());
        QCOMPARE(p.request->author, std::string("revision_specialist"));
        auto fresh = makeState();
        QCOMPARE(fresh->current()->contentRevision, s->contentRevision);
        auto req = *p.request;
        auto staged = fresh->stage(req);
        QVERIFY2(staged.ok(), staged.error.message.c_str());
        const auto applied = fresh->approve({staged.pending->id, staged.pending->baseRevision, "user"});
        QVERIFY(applied.ok());
        QCOMPARE(applied.snapshot->contentRevision, r.rounds[static_cast<std::size_t>(k - 1)].after.revision);
    }
    QCOMPARE(orch::iterationProposal(*s, r, 0).error, std::string("orch.iter.bad_round"));
    QCOMPARE(orch::iterationProposal(*s, r, 99).error, std::string("orch.iter.bad_round"));
    for (const auto& round : r.rounds)
        if (!round.accepted) QCOMPARE(orch::iterationProposal(*s, r, round.index).error, std::string("orch.iter.bad_round"));
}

void TestOrchIteration::providerBudget() {
    for (int budget : {0, 1, 2}) {
        CountingProvider mock;
        auto st = makeState();
        auto o = opts();
        o.provider = &mock;
        o.maxProviderCalls = budget;
        o.maxRounds = 8;
        o.patience = 3;
        const auto r = orch::iterateCritique(*st->current(), o);
        QVERIFY(mock.requests <= budget);
        QCOMPARE(r.providerCalls, mock.requests);
        if (static_cast<int>(r.rounds.size()) < o.maxRounds && r.stop == orch::IterationStop::Budget) QVERIFY(mock.requests == budget);
        if (budget == 0) QCOMPARE(r.stop, orch::IterationStop::Budget);
    }
    // offline: never stopped by the provider budget
    auto st = makeState();
    auto o = opts();
    o.maxProviderCalls = 0;
    QVERIFY(orch::iterateCritique(*st->current(), o).stop != orch::IterationStop::Budget);
}

void TestOrchIteration::timeBudget() {
    auto st = makeState();
    auto o = opts();
    o.maxMillis = 1;
    o.maxRounds = 8;
    o.patience = 3;
    const auto r = orch::iterateCritique(*st->current(), o);
    QVERIFY(r.stop == orch::IterationStop::Time || r.stop == orch::IterationStop::NoCandidate);
    QVERIFY(r.rounds.size() < 8);
}

void TestOrchIteration::cancellation() {
    auto st = makeState();
    std::atomic<bool> cancel{true};
    const auto r = orch::iterateCritique(*st->current(), opts(), &cancel);
    QCOMPARE(r.stop, orch::IterationStop::Cancelled);
    QVERIFY(r.rounds.empty());
}

void TestOrchIteration::honestReport() {
    auto st = makeState();
    const auto r = orch::iterateCritique(*st->current(), opts());
    QVERIFY(r.basis.find("measured") != std::string::npos);
    QVERIFY(r.basis.find("not") != std::string::npos);
    QVERIFY(!orch::claimsListening(r.basis));
    const auto text = orch::iterationResultToJson(r).dump();
    for (const char* w : {"sounds better", "better music", "higher quality", "we listened", "heard"}) QVERIFY2(text.find(w) == std::string::npos, w);
}

void TestOrchIteration::badOptions() {
    auto st = makeState();
    auto bad = [&](orch::IterationOptions o) {
        if (!orch::validateIterationOptions(o)) return false;
        const auto r = orch::iterateCritique(*st->current(), o);
        return r.error.rfind("orch.iter.bad_request", 0) == 0 && r.rounds.empty();
    };
    auto o = opts();
    QVERIFY(!orch::validateIterationOptions(o));
    o.maxRounds = 0;
    QVERIFY(bad(o));
    o = opts();
    o.maxRounds = 9;
    QVERIFY(bad(o));
    o = opts();
    o.margin = -0.1;
    QVERIFY(bad(o));
    o = opts();
    o.margin = std::nan("");
    QVERIFY(bad(o));
    o = opts();
    o.patience = 4;
    QVERIFY(bad(o));
    o = opts();
    o.maxProviderCalls = 9;
    QVERIFY(bad(o));
    o = opts();
    o.maxOutputTokens = -1;
    QVERIFY(bad(o));
    o = opts();
    o.maxMillis = 600001;
    QVERIFY(bad(o));
    o = opts();
    o.revision.candidatesPerFinding = 9;
    QVERIFY(bad(o));
}

MG_QTEST_GUILESS_MAIN(test_orch_iteration, TestOrchIteration)
#include "test_orch_iteration.moc"
