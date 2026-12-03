// MG-631 two-order pairwise LLM judge (Qt-free, memory store). Every judge here is a deterministic mock
// (makeMockJudge / ai::ScriptedModelProvider, isMock true) or a recorded synthetic verdict file labelled mock: nothing
// is sent over any network and no number here is a real model's flip rate.
// Usage: pairwise_judge_check <tests/fixtures/judge> ; prints "pairwise_judge_check: OK" on success.
// Covers: fixed-set validation; fresh deterministic labels; the K7 request; the verdict contract (valid and every
// invalid code); the full decision table under both policies; mock judges on the fixed set through the durable judge
// (first/second-position bias -> tie on every pair and flip rate 1, consistent -> 0, mixed -> 0.5, malformed -> all
// invalid and flip rate unknown, escalate policy -> escalations naming the owner); the flip report; recorded verdicts;
// write-ahead request events before each send and the result before return; provider failure stops the pair;
// uncertain attempts are refused, never resent, and only abandoned by the person; read-only refusal; the song is
// never changed; raw replies are not stored; a 500-pair set stays fast.
#include "mg_test_main.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/orchestration/pairwise_judge.h"

using namespace mg;
using namespace mg::orch;

#define PJ_CHECK(x) do { if (!(x)) { std::printf("pairwise_judge_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

struct StepClock {
    std::int64_t ms = 1700000000000;
    ws::UtcTime operator()() { ms += 1000; return ws::UtcTime{ms}; }
};

std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::size_t countEvents(ws::WorkspaceStore& store, const std::string& kind) {
    auto rd = std::move(store.read()).take();
    std::size_t n = 0;
    for (const auto& e : rd->events(100000).value())
        if (e.kind == kind) ++n;
    return n;
}

std::string allPayloads(ws::WorkspaceStore& store) {
    auto rd = std::move(store.read()).take();
    std::string all;
    for (const auto& e : rd->events(100000).value()) all += e.payload;
    return all;
}

// Records how many judge events were durable at each send and forwards to an inner provider.
class SpyProvider final : public ai::ModelProvider {
public:
    SpyProvider(ai::ModelProvider& inner, ws::WorkspaceStore& store) : inner_(&inner), store_(&store) {}
    std::string name() const override { return inner_->name(); }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return inner_->capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        requestsAtSend.push_back(countEvents(*store_, kJudgeRequestEvent));
        resultsAtSend.push_back(countEvents(*store_, kJudgeResultEvent));
        return inner_->send(req);
    }
    std::vector<std::size_t> requestsAtSend, resultsAtSend;

private:
    ai::ModelProvider* inner_;
    ws::WorkspaceStore* store_;
};

std::string verdictJson(const JudgeLabels& l, const std::string& verdict, const std::string& confidence = "medium") {
    Json ev = Json::object();
    Json e1 = Json::array();
    e1.push(Json("hook repeats in every chorus"));
    Json e2 = Json::array();
    e2.push(Json("lead range 9 semitones"));
    ev[l.first] = e1;
    ev[l.second] = e2;
    Json j = Json::object();
    j["schema"] = Json(kJudgeVerdictSchema);
    j["evidence"] = ev;
    j["verdict"] = Json(verdict);
    j["confidence"] = Json(confidence);
    j["decisive_fact"] = Json("hook repeats exactly");
    return j.dump();
}

OrderVerdict ov(JudgeOrder o, JudgePick p) {
    OrderVerdict v;
    v.order = o;
    v.labels = judgeLabels("px", o);
    v.pick = p;
    if (p == JudgePick::Invalid) v.invalidCode = "orch.judge.reply.not_json";
    else v.confidence = "medium";
    v.pickedFirstShown = (p == JudgePick::A && o == JudgeOrder::AFirst) || (p == JudgePick::B && o == JudgeOrder::BFirst);
    return v;
}

bool near(std::optional<double> v, double want) { return v && std::fabs(*v - want) < 1e-9; }

const FlipStats* row(const std::vector<FlipStats>& s, const std::string& provider) {
    for (const auto& r : s)
        if (r.provider == provider) return &r;
    return nullptr;
}

bool labelShape(const std::string& l) { return l.size() == 2 && l[0] >= 'C' && l[0] <= 'Z' && l[1] >= '1' && l[1] <= '9'; }

}  // namespace

MG_TEST_MAIN_ARGS(pairwise_judge_check, int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: pairwise_judge_check <tests/fixtures/judge>\n"); return 2; }
    const std::string dir = argv[1];
    int scenarios = 0;

    // ---- fixed set ----
    auto setR = parseJudgeSet(readFile(dir + "/fixed-set.json"));
    PJ_CHECK(setR.ok());
    const JudgeSet set = setR.value();
    PJ_CHECK(set.synthetic && set.pairs.size() == 8 && set.pairs[0].id == "p01");
    {
        auto code = [](std::string_view text) { auto r = parseJudgeSet(text); return r.ok() ? std::string("ok") : r.error().code; };
        PJ_CHECK(code("{not json") == "orch.judge.set.parse");
        PJ_CHECK(code(R"({"schema":"other","name":"x","synthetic":true,"pairs":[]})") == "orch.judge.set.schema");
        PJ_CHECK(code(R"({"schema":"mg.judge.set/1","name":"x","synthetic":true,"pairs":[]})") == "orch.judge.set.empty");
        const std::string p1 = R"({"id":"p1","brief":"b","a":{"id":"x","facts":"f"},"b":{"id":"y","facts":"g"}})";
        PJ_CHECK(code(R"({"schema":"mg.judge.set/1","name":"x","synthetic":true,"pairs":[)" + p1 + "," + p1 + "]}") == "orch.judge.set.duplicate_pair");
        PJ_CHECK(code(R"({"schema":"mg.judge.set/1","name":"x","synthetic":true,"pairs":[{"id":"p1","brief":"b","a":{"id":"x","facts":"f"},"b":{"id":"x","facts":"g"}}]})") ==
                 "orch.judge.set.same_candidate");
        PJ_CHECK(code(R"({"schema":"mg.judge.set/1","name":"x","synthetic":true,"pairs":[{"id":"p1","brief":"b","a":{"id":"x","facts":""},"b":{"id":"y","facts":"g"}}]})") ==
                 "orch.judge.set.field");
        PJ_CHECK(code(R"({"schema":"mg.judge.set/1","name":"x","pairs":[)" + p1 + "]}") == "orch.judge.set.field");  // synthetic flag required
        PJ_CHECK(code(R"({"schema":"mg.judge.set/1","name":"x","synthetic":true,"pairs":[{"id":"bad id!","brief":"b","a":{"id":"x","facts":"f"},"b":{"id":"y","facts":"g"}}]})") ==
                 "orch.judge.set.field");
        const std::string big(kMaxJudgeFactsBytes + 1, 'f');
        PJ_CHECK(code(R"({"schema":"mg.judge.set/1","name":"x","synthetic":true,"pairs":[{"id":"p1","brief":"b","a":{"id":"x","facts":")" + big +
                      R"("},"b":{"id":"y","facts":"g"}}]})") == "orch.judge.set.field");
        std::string many = R"({"schema":"mg.judge.set/1","name":"x","synthetic":true,"pairs":[)";
        for (std::size_t i = 0; i <= kMaxJudgePairs; ++i)
            many += (i ? "," : "") + std::string(R"({"id":"p)") + std::to_string(i) + R"(","brief":"b","a":{"id":"x","facts":"f"},"b":{"id":"y","facts":"g"}})";
        many += "]}";
        PJ_CHECK(code(many) == "orch.judge.set.too_many");
        ++scenarios;
    }

    // ---- labels ----
    for (const auto& p : set.pairs) {
        const auto a = judgeLabels(p.id, JudgeOrder::AFirst);
        const auto b = judgeLabels(p.id, JudgeOrder::BFirst);
        PJ_CHECK(labelShape(a.first) && labelShape(a.second) && labelShape(b.first) && labelShape(b.second));
        PJ_CHECK(a.first != a.second && b.first != b.second);
        PJ_CHECK(b.first != a.first && b.first != a.second && b.second != a.first && b.second != a.second);
        PJ_CHECK(a == judgeLabels(p.id, JudgeOrder::AFirst));  // deterministic
    }
    {
        bool seedMatters = false;
        for (const auto& p : set.pairs)
            if (!(judgeLabels(p.id, JudgeOrder::AFirst, 7) == judgeLabels(p.id, JudgeOrder::AFirst, 0))) seedMatters = true;
        PJ_CHECK(seedMatters);
        PJ_CHECK(judgeOrderName(JudgeOrder::AFirst) == "a_first" && judgeOrderName(JudgeOrder::BFirst) == "b_first");
        PJ_CHECK(judgeOrderFromName("b_first") == JudgeOrder::BFirst && !judgeOrderFromName("x"));
        ++scenarios;
    }

    // ---- request ----
    {
        const JudgePair& p = set.pairs[0];
        const auto la = judgeLabels(p.id, JudgeOrder::AFirst);
        const auto lb = judgeLabels(p.id, JudgeOrder::BFirst);
        auto ra = judgeRequest(p, JudgeOrder::AFirst, la, "m", 500);
        auto rb = judgeRequest(p, JudgeOrder::BFirst, lb);
        PJ_CHECK(ra.model == "m" && ra.maxTokens == 500 && rb.maxTokens == kDefaultJudgeMaxTokens);
        PJ_CHECK(ra.turns.size() == 1 && ra.turns[0].role == "user" && ra.tools.empty());
        PJ_CHECK(ra.system.find("have not heard") != std::string::npos);
        PJ_CHECK(ra.system.find("order means nothing") != std::string::npos);
        PJ_CHECK(ra.system.find(kJudgeVerdictSchema) != std::string::npos);
        const std::string& ua = ra.turns[0].text;
        const std::string& ub = rb.turns[0].text;
        PJ_CHECK(ua.find("Brief: " + p.brief) != std::string::npos);
        PJ_CHECK(ua.find("Version " + la.first + ":") < ua.find("Version " + la.second + ":"));
        PJ_CHECK(ua.find(p.a.facts) < ua.find(p.b.facts));  // A shown first
        PJ_CHECK(ub.find(p.b.facts) < ub.find(p.a.facts));  // B shown first
        PJ_CHECK(ua.find(p.a.id) == std::string::npos && ua.find(p.b.id) == std::string::npos);  // candidate ids hidden
        PJ_CHECK(llmPlanRequestDigest(ra) != llmPlanRequestDigest(rb));
        ++scenarios;
    }

    // ---- verdict contract ----
    {
        const auto la = judgeLabels("p01", JudgeOrder::AFirst);
        const auto lb = judgeLabels("p01", JudgeOrder::BFirst);
        auto v = checkJudgeReply(verdictJson(la, la.first), JudgeOrder::AFirst, la);
        PJ_CHECK(v.pick == JudgePick::A && v.pickedFirstShown && v.confidence == "medium" && v.invalidCode.empty() && v.replyHash.size() == 64);
        v = checkJudgeReply(verdictJson(lb, lb.first), JudgeOrder::BFirst, lb);
        PJ_CHECK(v.pick == JudgePick::B && v.pickedFirstShown);
        v = checkJudgeReply(verdictJson(lb, lb.second), JudgeOrder::BFirst, lb);
        PJ_CHECK(v.pick == JudgePick::A && !v.pickedFirstShown);
        v = checkJudgeReply(verdictJson(la, "tie", "low"), JudgeOrder::AFirst, la);
        PJ_CHECK(v.pick == JudgePick::Tie && !v.pickedFirstShown && v.confidence == "low");
        v = checkJudgeReply("```json\n" + verdictJson(la, la.second) + "\n```", JudgeOrder::AFirst, la);
        PJ_CHECK(v.pick == JudgePick::B);
        auto code = [&](const std::string& reply) { return checkJudgeReply(reply, JudgeOrder::AFirst, la).invalidCode; };
        PJ_CHECK(code("") == "orch.judge.reply.empty");
        PJ_CHECK(code(std::string(kMaxJudgeReplyBytes + 1, ' ')) == "orch.judge.reply.too_large");
        PJ_CHECK(code("The first one sounds better.") == "orch.judge.reply.not_json");
        PJ_CHECK(code("[1,2]") == "orch.judge.reply.schema");
        std::string wrongSchema = verdictJson(la, la.first);
        wrongSchema.replace(wrongSchema.find(kJudgeVerdictSchema), std::string(kJudgeVerdictSchema).size(), "mg.lab.judge/9");
        PJ_CHECK(code(wrongSchema) == "orch.judge.reply.schema");
        PJ_CHECK(code(verdictJson(la, "A")) == "orch.judge.reply.verdict");
        PJ_CHECK(code(verdictJson(la, lb.first)) == "orch.judge.reply.verdict");  // a label of the other order
        PJ_CHECK(code(verdictJson(la, la.first, "certain")) == "orch.judge.reply.confidence");
        {
            auto j = Json::parse(verdictJson(la, la.first)).take();
            j["evidence"] = Json::object();
            PJ_CHECK(code(j.dump()) == "orch.judge.reply.evidence");
            Json six = Json::array();
            for (int i = 0; i < 6; ++i) six.push(Json("x"));
            Json ev = Json::object();
            ev[la.first] = six;
            ev[la.second] = six;
            j["evidence"] = ev;
            PJ_CHECK(code(j.dump()) == "orch.judge.reply.evidence");
            Json longOne = Json::array();
            longOne.push(Json(std::string(kMaxJudgeStringBytes + 1, 'x')));
            ev[la.first] = longOne;
            Json ok1 = Json::array();
            ok1.push(Json("y"));
            ev[la.second] = ok1;
            j["evidence"] = ev;
            PJ_CHECK(code(j.dump()) == "orch.judge.reply.evidence");
            auto k = Json::parse(verdictJson(la, la.first)).take();
            k["decisive_fact"] = Json(std::string(kMaxJudgeStringBytes + 1, 'x'));
            PJ_CHECK(code(k.dump()) == "orch.judge.reply.decisive_fact");
        }
        PJ_CHECK(checkJudgeReply("x", JudgeOrder::AFirst, la).pick == JudgePick::Invalid);
        ++scenarios;
    }

    // ---- decision table ----
    {
        const JudgePick picks[] = {JudgePick::A, JudgePick::B, JudgePick::Tie, JudgePick::Invalid};
        for (auto pol : {DisagreementPolicy::Tie, DisagreementPolicy::Escalate}) {
            JudgePolicy policy;
            policy.onDisagreement = pol;
            policy.escalateTo = "claude";
            const PairOutcome other = pol == DisagreementPolicy::Tie ? PairOutcome::Tie : PairOutcome::Escalate;
            for (auto p1 : picks)
                for (auto p2 : picks) {
                    auto d = decidePair("px", ov(JudgeOrder::AFirst, p1), ov(JudgeOrder::BFirst, p2), policy);
                    PJ_CHECK(d.pair == "px" && d.verdicts.size() == 2);
                    const bool anyInvalid = p1 == JudgePick::Invalid || p2 == JudgePick::Invalid;
                    PJ_CHECK(d.invalid == anyInvalid);
                    if (anyInvalid) {
                        PJ_CHECK(!d.flipped && !d.consistent && d.outcome == other);
                    } else if (p1 == p2) {
                        PJ_CHECK(d.consistent && !d.flipped);
                        PJ_CHECK(d.outcome == (p1 == JudgePick::A ? PairOutcome::WinnerA : p1 == JudgePick::B ? PairOutcome::WinnerB : PairOutcome::Tie));
                    } else {
                        PJ_CHECK(d.flipped && !d.consistent && d.outcome == other);
                    }
                    PJ_CHECK(d.escalateTo == (d.outcome == PairOutcome::Escalate ? "claude" : ""));
                }
        }
        PJ_CHECK(pairOutcomeName(PairOutcome::WinnerA) == "winner_a" && pairOutcomeName(PairOutcome::ProviderFailed) == "provider_failed");
        PJ_CHECK(pairOutcomeFromName("escalate") == PairOutcome::Escalate && !pairOutcomeFromName("nope"));
        PJ_CHECK(disagreementPolicyName(DisagreementPolicy::Escalate) == "escalate");
        ++scenarios;
    }

    // ---- mock judges on the fixed set through the durable judge ----
    {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "judge", ids).take();
        const std::string headBefore = song.snapshot("main").take().token.str();
        PairwiseJudge judge(song, ids, StepClock{});
        std::vector<PairDecision> all;
        for (auto kind : allMockJudgeKinds()) {
            auto mock = makeMockJudge(kind);
            PJ_CHECK(mock && mock->isMock());
            PJ_CHECK(mock->name() == "mock-judge-" + std::string(mockJudgeKindName(kind)));
            auto r = judge.runSet(*mock, set, JudgePolicy{});
            PJ_CHECK(r.ok());
            for (const auto& d : r.value()) {
                PJ_CHECK(d.who.mock && d.verdicts.size() == 2 && !d.attempt.empty());
                all.push_back(d);
            }
        }
        PJ_CHECK(allMockJudgeKinds().size() == 5);
        auto stats = flipStatsByProvider(all);
        PJ_CHECK(stats.size() == 5);
        const FlipStats* fp = row(stats, "mock-judge-first_position");
        const FlipStats* sp = row(stats, "mock-judge-second_position");
        const FlipStats* co = row(stats, "mock-judge-consistent");
        const FlipStats* mx = row(stats, "mock-judge-mixed");
        const FlipStats* mf = row(stats, "mock-judge-malformed");
        PJ_CHECK(fp && sp && co && mx && mf);
        // Acceptance: a position-biased mock judge gets a tie on every pair (disagreement -> tie), flip rate 1.
        PJ_CHECK(fp->mock && fp->pairs == 8 && fp->valid == 8 && fp->flips == 8 && fp->ties == 8 && fp->winners == 0 && near(fp->flipRate, 1.0));
        PJ_CHECK(near(fp->firstPositionRate, 1.0) && !fp->usable);
        PJ_CHECK(sp->flips == 8 && sp->ties == 8 && near(sp->flipRate, 1.0) && near(sp->firstPositionRate, 0.0) && !sp->usable);
        PJ_CHECK(co->flips == 0 && co->consistent == 8 && co->winners == 8 && co->ties == 0 && near(co->flipRate, 0.0) && co->usable);
        PJ_CHECK(near(co->firstPositionRate, 0.5));
        PJ_CHECK(mx->flips == 4 && mx->winners == 4 && mx->ties == 4 && near(mx->flipRate, 0.5) && !mx->usable);
        PJ_CHECK(mf->invalid == 8 && mf->valid == 0 && !mf->flipRate && !mf->firstPositionRate && !mf->usable && mf->ties == 8);
        // usable threshold is configurable
        auto loose = flipStatsByProvider(all, 0.5);
        PJ_CHECK(row(loose, "mock-judge-mixed")->usable && !row(loose, "mock-judge-first_position")->usable);
        // report
        auto rep = flipReportJson(set, stats, all, kDefaultFlipThreshold, JudgePolicy{});
        PJ_CHECK(rep["schema"].asString() == kJudgeFlipSchema && rep["set"].asString() == set.name && rep["synthetic_set"].asBool());
        PJ_CHECK(rep["policy"].asString() == "tie" && rep["providers"].size() == 5 && rep["decisions"].size() == 40);
        PJ_CHECK(rep["note"].asString().find("mock") != std::string::npos);
        for (const auto& p : rep["providers"].asArray()) {
            PJ_CHECK(p["mock"].asBool() && !p["nondeterministic"].asBool());
            if (p["provider"].asString() == "mock-judge-malformed") PJ_CHECK(p["flip_rate"].isNull());
            if (p["provider"].asString() == "mock-judge-first_position") PJ_CHECK(p["flip_rate"].asDouble() == 1.0 && p["ties"].asInt() == 8);
        }
        // events: 2 requests and 1 result per pair; the song itself unchanged; no raw replies stored
        PJ_CHECK(countEvents(store, kJudgeRequestEvent) == 80 && countEvents(store, kJudgeResultEvent) == 40);
        PJ_CHECK(song.snapshot("main").take().token.str() == headBefore);
        const std::string payloads = allPayloads(store);
        PJ_CHECK(payloads.find("mock evidence") == std::string::npos && payloads.find("\"evidence\"") == std::string::npos);  // raw replies not stored
        PJ_CHECK(payloads.find(set.pairs[0].a.facts.substr(0, 40)) == std::string::npos);  // prompts are hashed, not stored
        auto h = judge.history();
        PJ_CHECK(h.ok() && h.value().size() == 40);
        for (const auto& a : h.value()) PJ_CHECK(a.requests == 2 && a.decision && a.requestDigests.size() == 2 && a.requestDigests[0].size() == 64);
        PJ_CHECK(h.value()[0].decision->outcome == all[0].outcome && h.value()[0].pair == "p01");
        ++scenarios;
    }

    // ---- escalate policy: names the target, sends nothing more ----
    {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "judge-esc", ids).take();
        PairwiseJudge judge(song, ids, StepClock{});
        auto inner = makeMockJudge(MockJudgeKind::FirstPosition);
        SpyProvider spy(*inner, store);
        JudgePolicy policy;
        policy.onDisagreement = DisagreementPolicy::Escalate;
        auto r = judge.runSet(spy, set, policy);
        PJ_CHECK(r.ok() && r.value().size() == 8);
        for (const auto& d : r.value()) PJ_CHECK(d.outcome == PairOutcome::Escalate && d.escalateTo == "owner" && d.flipped);
        PJ_CHECK(spy.requestsAtSend.size() == 16);  // exactly two requests per pair, none to the escalation target
        auto stats = flipStatsByProvider(r.value());
        PJ_CHECK(stats.size() == 1 && stats[0].escalations == 8 && stats[0].ties == 0 && near(stats[0].flipRate, 1.0));
        ++scenarios;
    }

    // ---- write-ahead ordering, provider failure, uncertain, abandon, read-only ----
    {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "judge-durable", ids).take();
        PairwiseJudge judge(song, ids, StepClock{});
        auto inner = makeMockJudge(MockJudgeKind::Consistent);
        SpyProvider spy(*inner, store);
        auto d = judge.run(spy, set.pairs[0], JudgePolicy{});
        PJ_CHECK(d.ok());
        PJ_CHECK(spy.requestsAtSend == (std::vector<std::size_t>{1, 2}));  // each request durable before its send
        PJ_CHECK(spy.resultsAtSend == (std::vector<std::size_t>{0, 0}));
        PJ_CHECK(countEvents(store, kJudgeResultEvent) == 1);              // the result is durable before return

        // provider failure on the first order: one send, stored provider_failed, nothing retried
        ai::StructuredResponse fail;
        fail.failure = ai::makeFailure(ai::FailureKind::RateLimited, "http.429", "scripted failure", 429);
        fail.failure.retryable = true;
        ai::ScriptedModelProvider failing("scripted-judge", ai::claudeCapabilities(), {fail});
        auto f = judge.run(failing, set.pairs[1], JudgePolicy{});
        PJ_CHECK(f.ok() && f.value().outcome == PairOutcome::ProviderFailed && f.value().failureKind == "rate_limited");
        PJ_CHECK(failing.calls() == 1 && f.value().verdicts.empty());
        PJ_CHECK(flipStatsByProvider({f.value()})[0].providerFailed == 1 && !flipStatsByProvider({f.value()})[0].flipRate);

        // provider failure on the second order: two sends, provider_failed, first verdict kept
        {
            const auto la = judgeLabels(set.pairs[2].id, JudgeOrder::AFirst);
            ai::StructuredResponse okr;
            okr.ok = true;
            okr.text = verdictJson(la, la.first);
            okr.stopReason = ai::StopReason::EndTurn;
            ai::ScriptedModelProvider seq("scripted-judge", ai::claudeCapabilities(), {okr, fail});
            auto g = judge.run(seq, set.pairs[2], JudgePolicy{});
            PJ_CHECK(g.ok() && g.value().outcome == PairOutcome::ProviderFailed && g.value().verdicts.size() == 1 && seq.calls() == 2);
        }

        // uncertain: a request recorded, no result (crash between send and result)
        auto ask = judge.begin(set.pairs[3], JudgeOrder::AFirst, labelOf(*inner), JudgePolicy{});
        PJ_CHECK(ask.ok() && ask.value().digest.size() == 64 && ask.value().labels == judgeLabels(set.pairs[3].id, JudgeOrder::AFirst));
        auto h = judge.history();
        PJ_CHECK(h.ok());
        const JudgeAttemptView* unc = nullptr;
        for (const auto& a : h.value())
            if (a.attempt == ask.value().attempt) unc = &a;
        PJ_CHECK(unc && !unc->decision && unc->requests == 1 && unc->pair == set.pairs[3].id);
        // reopening sends nothing and the pair is refused until the person abandons it
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        PairwiseJudge judge2(reopened, ids, StepClock{});
        SpyProvider spy2(*inner, store);
        auto refused = judge2.run(spy2, set.pairs[3], JudgePolicy{});
        PJ_CHECK(!refused.ok() && refused.error().code == "orch.judge.uncertain" && spy2.requestsAtSend.empty());
        PJ_CHECK(judge2.abandon("no-such-attempt").error().code == "orch.judge.unknown");
        PJ_CHECK(judge2.abandon(d.value().attempt).error().code == "orch.judge.not_uncertain");
        PJ_CHECK(judge2.abandon(ask.value().attempt).ok());
        auto h2 = judge2.history();
        for (const auto& a : h2.value())
            if (a.attempt == ask.value().attempt) PJ_CHECK(a.decision && a.decision->outcome == PairOutcome::Abandoned);
        auto again = judge2.run(spy2, set.pairs[3], JudgePolicy{});
        PJ_CHECK(again.ok() && spy2.requestsAtSend.size() == 2 && again.value().attempt != ask.value().attempt);
        // abandoned attempts are not counted as uncertain judgements in statistics
        PJ_CHECK(flipStatsByProvider({again.value()})[0].pairs == 1);

        // read-only: refused before any request, history still readable
        store.setReadOnly(true);
        {
            auto ro = ws::WorkspaceService::open(store, ids).take();
            PairwiseJudge roJudge(ro, ids, StepClock{});
            PJ_CHECK(roJudge.history().ok());
            SpyProvider spy3(*inner, store);
            auto r = roJudge.run(spy3, set.pairs[4], JudgePolicy{});
            PJ_CHECK(!r.ok() && r.error().code == "ws.service.read_only" && spy3.requestsAtSend.empty());
        }
        store.setReadOnly(false);
        ++scenarios;
    }

    // ---- recorded verdicts (synthetic, labelled mock) ----
    {
        auto recs = parseRecordedVerdicts(readFile(dir + "/recorded-verdicts.jsonl"));
        PJ_CHECK(recs.ok() && recs.value().size() == 32);
        auto ds = decisionsFromRecorded(set, recs.value(), JudgePolicy{});
        PJ_CHECK(ds.ok() && ds.value().size() == 16);
        auto stats = flipStatsByProvider(ds.value());
        const FlipStats* steady = row(stats, "recorded-fixture-steady");
        const FlipStats* wobbly = row(stats, "recorded-fixture-wobbly");
        PJ_CHECK(steady && wobbly && steady->mock && wobbly->mock);
        PJ_CHECK(steady->winners == 8 && steady->flips == 0 && near(steady->flipRate, 0.0) && steady->usable);
        PJ_CHECK(wobbly->valid == 7 && wobbly->flips == 2 && wobbly->invalid == 1 && wobbly->winners == 5 && near(wobbly->flipRate, 2.0 / 7.0) && wobbly->usable);
        for (const auto& d : ds.value())
            if (d.who.provider == "recorded-fixture-steady") PJ_CHECK(d.outcome == PairOutcome::WinnerA);
        // negatives
        auto code = [](std::string_view text) { auto r = parseRecordedVerdicts(text); return r.ok() ? std::string("ok") : r.error().code; };
        PJ_CHECK(code("{bad") == "orch.judge.verdicts.parse");
        PJ_CHECK(code(R"({"schema":"x","provider":"p","mock":true,"pair":"p01","order":"a_first","labels":["Q7","M2"],"reply":"r"})") == "orch.judge.verdicts.schema");
        PJ_CHECK(code(R"({"schema":"mg.judge.verdicts/1","provider":"p","pair":"p01","order":"a_first","labels":["Q7","M2"],"reply":"r"})") == "orch.judge.verdicts.field");
        PJ_CHECK(code(R"({"schema":"mg.judge.verdicts/1","provider":"p","mock":true,"pair":"p01","order":"sideways","labels":["Q7","M2"],"reply":"r"})") == "orch.judge.verdicts.field");
        PJ_CHECK(code(R"({"schema":"mg.judge.verdicts/1","provider":"p","mock":true,"pair":"p01","order":"a_first","labels":["Q7","Q7"],"reply":"r"})") == "orch.judge.verdicts.field");
        PJ_CHECK(code("\n\n") == "ok");
        const std::string line = R"({"schema":"mg.judge.verdicts/1","provider":"p","mock":true,"pair":"p01","order":"a_first","labels":["Q7","M2"],"reply":"r"})";
        auto one = parseRecordedVerdicts(line).take();
        auto unc = decisionsFromRecorded(set, one, JudgePolicy{});
        PJ_CHECK(unc.ok() && unc.value().size() == 1 && unc.value()[0].outcome == PairOutcome::Uncertain);
        PJ_CHECK(flipStatsByProvider(unc.value())[0].uncertain == 1);
        auto dup = parseRecordedVerdicts(line + "\n" + line).take();
        PJ_CHECK(decisionsFromRecorded(set, dup, JudgePolicy{}).error().code == "orch.judge.verdicts.duplicate");
        auto unknownPair = parseRecordedVerdicts(R"({"schema":"mg.judge.verdicts/1","provider":"p","mock":false,"pair":"zz","order":"a_first","labels":["Q7","M2"],"reply":"r"})").take();
        PJ_CHECK(decisionsFromRecorded(set, unknownPair, JudgePolicy{}).error().code == "orch.judge.verdicts.unknown_pair");
        // a non-mock recorded provider is reported as nondeterministic provider output, never as mock
        auto realLike = parseRecordedVerdicts(R"({"schema":"mg.judge.verdicts/1","provider":"p","mock":false,"pair":"p01","order":"a_first","labels":["Q7","M2"],"reply":"r"})").take();
        auto rl = decisionsFromRecorded(set, realLike, JudgePolicy{}).take();
        auto rep = flipReportJson(set, flipStatsByProvider(rl), rl, kDefaultFlipThreshold, JudgePolicy{});
        PJ_CHECK(!rep["providers"].asArray()[0]["mock"].asBool() && rep["providers"].asArray()[0]["nondeterministic"].asBool());
        ++scenarios;
    }

    // ---- empty statistics and scale ----
    {
        PJ_CHECK(flipStatsByProvider({}).empty());
        JudgeSet big;
        big.name = "generated";
        big.synthetic = true;
        for (int i = 0; i < 500; ++i) {
            JudgePair p;
            p.id = "g" + std::to_string(i);
            p.brief = "generated pair";
            p.a = {"x", "gate: pass\nlead: stepwise 0." + std::to_string(40 + i % 30)};
            p.b = {"y", "gate: pass\nlead: stepwise 0." + std::to_string(41 + i % 37)};
            big.pairs.push_back(p);
        }
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "judge-scale", ids).take();
        PairwiseJudge judge(song, ids, StepClock{});
        auto mock = makeMockJudge(MockJudgeKind::Consistent);
        const auto t0 = std::chrono::steady_clock::now();
        auto r = judge.runSet(*mock, big, JudgePolicy{});
        const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        PJ_CHECK(r.ok() && r.value().size() == 500);
        std::printf("pairwise_judge_check: 500 pairs (1000 mock requests, durable) in %.3f s\n", secs);
        PJ_CHECK(secs < 10.0);  // plan goal < 2 s; generous bound for loaded hosts
        ++scenarios;
    }

    std::printf("pairwise_judge_check: %d scenarios\n", scenarios);
    std::printf("pairwise_judge_check: OK\n");
    return 0;
}
