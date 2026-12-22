// MG-2379 (extends MG-219): opt-in critique iteration policies.
//   ac01  backlog.r8_106.ac01: collateral bound 0 gives accepted rounds with 0 collateral notes; a planted decision with
//         collateral 3 over bound 1 is rejected with the contract text; the collateral counter counts a note moved outside
//         the finding's bars; the minimal candidate round's transaction saved and loaded reproduces its revision; no
//         accepted round gives none.
//   ac02  backlog.r8_106.ac02: a planted pair whose after report adds a severity-0.9 finding is rejected as a new finding;
//         below the threshold or with the policy off the MG-219 rule decides.
//   ac03  backlog.r8_106.ac03: a planted later round bringing back a finding resolved in round 1 is rejected naming the
//         round; the loop result lists its obligations; two fake providers with different commentary give identical
//         decisions, reasons, obligations and final revision.
//   ac05  backlog.r8_106.ac05: a candidate worse on every objective is dominated; the loop with the Pareto record gives each
//         round the flag and count; with every policy off the JSON equals the default run's.
// Synthetic MGL fixture; fake providers only (no network); Qt-free.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <cstdio>
#include <memory>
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

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                         \
    do {                                                                           \
        if (!(cond)) {                                                             \
            std::fprintf(stderr, "FAIL %s (%s:%d)\n", what, __FILE__, __LINE__); \
            ++g_failures;                                                          \
        }                                                                          \
    } while (0)

const char* kFixture =
    "MGL 1\nCOMPOSITION \"Iteration fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY { C | Am | F | G }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

std::unique_ptr<orch::CompositionState> makeState() {
    auto r = mgl::parseText(kFixture);
    if (!r.ok()) return nullptr;
    mgl::Project p;
    p.plan = *r.document;
    auto c = mgl::compile(p.plan);
    if (!c.ok()) return nullptr;
    p.score = *c.composition;
    auto s = orch::CompositionState::create(p);
    if (!s.ok()) return nullptr;
    return std::move(s.state);
}

orch::IterationOptions opts() {
    orch::IterationOptions o;
    o.critic.flagThreshold = 0.05;
    o.maxRounds = 4;
    o.patience = 2;
    o.margin = 0.0;
    return o;
}

orch::CriticFinding finding(const std::string& metric, int bar, double deviation, double severity) {
    orch::CriticFinding f;
    f.id = metric + "@bar" + std::to_string(bar);
    f.metric = metric;
    f.kind = "bar";
    f.bar = bar;
    f.bars = 1;
    f.deviation = deviation;
    f.severity = severity;
    return f;
}

orch::IterationMeasure measureOf(const orch::CriticReport& r) {
    orch::IterationMeasure m;
    m.findings = r.findings.size();
    m.load = orch::findingLoad(r);
    return m;
}

orch::RoundDecisionInput pairInput(const orch::CriticReport& b, const orch::CriticReport& a) {
    orch::RoundDecisionInput in;
    in.before = &b;
    in.after = &a;
    in.beforeMeasure = measureOf(b);
    in.afterMeasure = measureOf(a);
    return in;
}

class CommentProvider : public ai::ModelProvider {
public:
    explicit CommentProvider(std::string text) : text_(std::move(text)) {}
    std::string name() const override { return "comment-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::claudeCapabilities();
        c.kind = ai::ProviderKind::Mock;
        c.remote = false;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ai::StructuredResponse r;
        r.ok = true;
        r.isMock = true;
        r.text = "{\"commentary\":\"" + text_ + "\"}";
        r.stopReason = ai::StopReason::EndTurn;
        r.usage.reported = true;
        r.usage.outputTokens = 10;
        return r;
    }

private:
    std::string text_;
};

void ac01() {
    auto st = makeState();
    EXPECT(st != nullptr, "fixture");
    if (!st) return;
    const auto s = st->current();
    auto o = opts();
    o.maxCollateralNotes = 0;
    const auto r = orch::iterateCritique(*s, o);
    EXPECT(r.ok(), "loop runs");
    for (const auto& round : r.rounds) {
        if (round.reason.rfind("rejected: the patch", 0) == 0) continue;
        EXPECT(round.collateral >= 0, "collateral measured while the bound is on");
        if (round.accepted) EXPECT(round.collateral == 0, "accepted rounds have no collateral");
        if (round.collateral > 0) EXPECT(round.reason.find("collateral ") != std::string::npos, "collateral reason");
    }
    EXPECT(orch::iterationResultToJson(r).dump().find("\"collateral\"") != std::string::npos, "collateral in JSON");
    // planted decision
    orch::CriticReport b, a;
    b.findings = {finding("melody.stepwise_ratio", 2, 0.4, 0.8)};
    auto in = pairInput(b, a);
    in.collateral = 3;
    in.maxCollateralNotes = 1;
    const auto d = orch::decideIterationRound(in);
    EXPECT(!d.accepted && d.reason == "rejected, rolled back: collateral 3 notes outside the finding > bound 1", "planted collateral rejected");
    // collateral counter: move one note of bar 1 and one of bar 5, finding at bar 1
    Composition before = s->project.score, after = before;
    int moved = 0;
    for (auto& t : after.tracks)
        for (auto& n : t.notes) {
            const int bar = static_cast<int>(n.start / after.timeMap.ticksPerBar(0));
            if ((bar == 0 && moved == 0) || (bar == 4 && moved == 1)) {
                n.pitch += 1;
                ++moved;
            }
        }
    EXPECT(moved == 2, "two notes moved");
    EXPECT(orch::iterationCollateralNotes(before, after, "", 1, 1) == 1, "one note outside bar 1");
    EXPECT(orch::iterationCollateralNotes(before, after, "", 1, 8) == 0, "none outside bars 1-8");
    // minimal candidate persisted and reopened
    const auto plain = orch::iterateCritique(*s, opts());
    const auto k = orch::minimalCandidateRound(plain);
    EXPECT(!plain.acceptedRounds.empty() && k.has_value(), "minimal candidate");
    if (k) {
        const auto& round = plain.rounds[static_cast<std::size_t>(*k - 1)];
        EXPECT(std::abs(round.after.load - plain.final.load) < 1e-6, "minimal candidate reaches the final load");
        for (int j : plain.acceptedRounds)
            if (j < *k) EXPECT(std::abs(plain.rounds[static_cast<std::size_t>(j - 1)].after.load - plain.final.load) >= 1e-6, "earliest");
        const auto p = orch::iterationProposal(*s, plain, *k);
        EXPECT(p.request.has_value(), "proposal");
        if (p.request) {
            const std::string saved = mgl::transactionToJson(p.request->transaction).dump();
            auto loaded = mgl::loadTransactionJson(saved);
            EXPECT(loaded.ok(), "transaction loads back");
            if (loaded.ok()) {
                mgl::Project copy = s->project;
                auto tx = *loaded.transaction;
                tx.baseRevision = mgl::revisionOf(copy);
                EXPECT(mgl::applyTransaction(copy, tx).ok, "reopened transaction applies");
                EXPECT(mgl::revisionOf(copy) == round.after.revision, "reopened revision equals the round's");
            }
        }
    }
    orch::IterationResult none;
    EXPECT(!orch::minimalCandidateRound(none).has_value(), "no accepted round: none");
    auto bad = opts();
    bad.maxCollateralNotes = -5;
    EXPECT(orch::validateIterationOptions(bad).has_value(), "bound validated");
}

void ac02() {
    orch::CriticReport b, a;
    b.findings = {finding("melody.stepwise_ratio", 2, 0.5, 0.8), finding("rhythm.density_consistency", 4, 0.4, 0.7)};
    a.findings = {finding("melody.stepwise_ratio", 2, 0.1, 0.8), finding("harmony.chord_tone_ratio", 6, 0.05, 0.9)};
    auto in = pairInput(b, a);  // load 0.9 -> 0.15, findings 2 -> 2: MG-219 accepts
    EXPECT(orch::decideIterationRound(in).accepted, "MG-219 rule accepts with the policy off");
    in.newFindingSeverity = 0.5;
    const auto d = orch::decideIterationRound(in);
    EXPECT(!d.accepted, "planted new finding rejected");
    EXPECT(d.reason.find("new finding harmony.chord_tone_ratio||6|1") != std::string::npos, "reason names the finding");
    EXPECT(d.newFindings.size() == 1, "one new finding");
    in.newFindingSeverity = 0.95;
    EXPECT(orch::decideIterationRound(in).accepted, "below threshold: MG-219 rule");
    // in the loop: the field is recorded while on
    auto st = makeState();
    if (!st) return;
    auto o = opts();
    o.newFindingSeverity = 0.5;
    const auto r = orch::iterateCritique(*st->current(), o);
    EXPECT(r.ok() && orch::iterationResultToJson(r).dump().find("\"new_findings\"") != std::string::npos, "new_findings recorded");
    for (const auto& round : r.rounds)
        if (round.accepted) EXPECT(round.newFindings.empty(), "accepted rounds add no serious new finding");
}

void ac03() {
    orch::CriticReport b, a;
    b.findings = {finding("rhythm.density_consistency", 4, 0.4, 0.7)};
    a.findings = {finding("melody.stepwise_ratio", 2, 0.1, 0.8)};
    auto in = pairInput(b, a);
    const std::vector<orch::IterationObligation> obligations = {{"melody.stepwise_ratio||2|1", 1}};
    in.obligations = &obligations;
    const auto d = orch::decideIterationRound(in);
    EXPECT(!d.accepted && d.reason == "rejected, rolled back: breaks prior obligation melody.stepwise_ratio||2|1 (resolved in round 1)",
           "planted reintroduction rejected");
    in.obligations = nullptr;
    EXPECT(orch::decideIterationRound(in).accepted, "policy off: MG-219 rule");
    auto st = makeState();
    if (!st) return;
    auto o = opts();
    o.keepObligations = true;
    const auto r = orch::iterateCritique(*st->current(), o);
    EXPECT(r.obligationsRecorded, "obligations recorded");
    for (const auto& ob : r.obligations)
        EXPECT(std::find(r.acceptedRounds.begin(), r.acceptedRounds.end(), ob.round) != r.acceptedRounds.end(), "obligation from an accepted round");
    if (!r.acceptedRounds.empty()) EXPECT(!r.obligations.empty() || r.rounds[0].before.findings == r.rounds[0].after.findings, "resolved findings listed");
    EXPECT(orch::iterationResultToJson(r).dump().find("\"obligations\"") != std::string::npos, "obligations in JSON");
    // model-text independence
    CommentProvider p1("The bars sound crowded."), p2("Completely different words about nothing.");
    auto o1 = o, o2 = o;
    o1.provider = &p1;
    o2.provider = &p2;
    o1.maxProviderCalls = o2.maxProviderCalls = 8;
    o1.maxOutputTokens = o2.maxOutputTokens = 16384;
    auto s1 = makeState(), s2 = makeState();
    const auto r1 = orch::iterateCritique(*s1->current(), o1);
    const auto r2 = orch::iterateCritique(*s2->current(), o2);
    EXPECT(r1.rounds.size() == r2.rounds.size(), "same rounds");
    for (std::size_t i = 0; i < r1.rounds.size() && i < r2.rounds.size(); ++i)
        EXPECT(r1.rounds[i].accepted == r2.rounds[i].accepted && r1.rounds[i].reason == r2.rounds[i].reason, "same decisions and reasons");
    EXPECT(r1.obligations.size() == r2.obligations.size(), "same obligations");
    EXPECT(r1.final.revision == r2.final.revision, "same final revision");
}

void ac05() {
    const std::map<std::string, double> A = {{"x", 0.2}, {"y", 0.3}}, B = {{"x", 0.1}, {"y", 0.2}};
    EXPECT(!orch::paretoNonDominated(A, {A, B}), "A dominated by B");
    EXPECT(orch::paretoNonDominated(B, {A, B}), "B non-dominated");
    const std::map<std::string, double> C = {{"z", 0.0}};
    EXPECT(orch::paretoNonDominated(C, {C, A}), "no common objective: non-dominated");
    auto st = makeState();
    if (!st) return;
    auto o = opts();
    o.recordPareto = true;
    o.revision.candidatesPerFinding = 3;
    const auto r = orch::iterateCritique(*st->current(), o);
    EXPECT(r.ok() && !r.rounds.empty(), "loop runs");
    for (const auto& round : r.rounds) EXPECT(round.paretoNonDominated.has_value() && round.paretoCompared >= 1, "flag and count per round");
    const std::string json = orch::iterationResultToJson(r).dump();
    EXPECT(json.find("\"pareto_non_dominated\"") != std::string::npos, "flag in JSON");
    // defaults: no policy field in the JSON
    auto st2 = makeState();
    const std::string plain = orch::iterationResultToJson(orch::iterateCritique(*st2->current(), opts())).dump();
    for (const char* f : {"\"collateral\"", "\"new_findings\"", "\"pareto_non_dominated\"", "\"obligations\""})
        EXPECT(plain.find(f) == std::string::npos, "default JSON carries no policy field");
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2379_iteration_policies_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: mg2379_iteration_policies_check <ac01|ac02|ac03|ac05>\n");
        return 2;
    }
    const std::string ac = argv[1];
    if (ac == "ac01") ac01();
    else if (ac == "ac02") ac02();
    else if (ac == "ac03") ac03();
    else if (ac == "ac05") ac05();
    else {
        std::fprintf(stderr, "unknown case %s\n", ac.c_str());
        return 2;
    }
    if (g_failures) return 1;
    std::printf("mg2379_iteration_policies_check %s: OK\n", ac.c_str());
    return 0;
}
