// MG-633 provider batch campaigns (Qt-free, memory store). Every provider here is a deterministic mock (isMock true,
// names "mock-claude" / "mock-qwen") behind the core persistent budget layer: nothing is sent over any network and no
// number here is a real model's cost or behaviour.
// Usage: batch_campaign_check ; prints "batch_campaign_check: OK" on success.
// Covers (spec FR / SC): an uninterrupted 4-brief run with the default stage table (FR-001..005, SC-001); lane routing
// and offline stages without providers (FR-002); interruption before the send, after the send (dispatched and settled
// reservations) and after the result, then resume with provider calls and ledger charges compared with the
// uninterrupted oracle (FR-006, SC-002, SC-003); generic recovery first (never-sent hold); person-only resolution with
// the duplicate-charge acknowledgement (FR-007); provider failure held and never resent (FR-008); guard repair and
// brief failure (FR-009); budget refusal stops before the send (FR-003); the read-only view equals the ledger
// (FR-010, SC-004); privacy of the stored records (FR-011); mock labels (FR-012); the song is unchanged (FR-016);
// negative inputs; resume twice is idempotent; the run time of the 4-brief campaign (SC-005).
#include "mg_test_main.h"
#include <chrono>
#include <functional>
#include <cstdio>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/orchestration/batch_campaign.h"

using namespace mg;
using namespace mg::orch;

#define BC_CHECK(x) do { if (!(x)) { std::printf("batch_campaign_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

struct StepClock {
    std::int64_t ms = 1700000000000;
    ws::UtcTime operator()() { ms += 1000; return ws::UtcTime{ms}; }
};

// Counting mock: answers "reply:<user text>" with reported usage; may fail for configured user texts.
class CountingMock final : public ai::ModelProvider {
public:
    CountingMock(std::string name, ai::ProviderCapabilities caps) : name_(std::move(name)), caps_(caps) {}
    std::string name() const override { return name_; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return caps_; }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        const std::string text = req.turns.empty() ? std::string() : req.turns.front().text;
        ++calls;
        ++perText[text];
        if (onSend) onSend(text);
        ai::StructuredResponse r;
        r.providerName = name_;
        r.providerKind = caps_.kind;
        r.isMock = true;
        r.model = req.model;
        r.usage.inputTokens = 100;
        r.usage.outputTokens = 50;
        r.usage.reported = true;
        for (const auto& f : failOn)
            if (text.find(f) != std::string::npos) {
                r.ok = false;
                r.failure = ai::makeFailure(ai::FailureKind::ServerError, "http.500", "mock server error", 500);
                return r;
            }
        r.ok = true;
        r.stopReason = ai::StopReason::EndTurn;
        r.text = "reply:" + text;
        return r;
    }
    int calls = 0;
    std::map<std::string, int> perText;
    std::set<std::string> failOn;  // substrings of the user text
    std::function<void(const std::string&)> onSend;

private:
    std::string name_;
    ai::ProviderCapabilities caps_;
};

// Direct ledger port whose settle can be refused (the state a crash during the send leaves: dispatched). With
// `readOnlyAfterReserve` the song store turns read-only right after a reservation (the campaign's next event write
// fails) while the ledger itself stays writable for settlements (`ledgerWritable`).
class TestPort final : public ws::ProviderBudgetPort {
public:
    explicit TestPort(ws::MemoryWorkspaceStore& store, ws::IdGenerator& ids) : store_(&store), inner_(store, ids) {}
    Result<ws::ProviderAttemptRecord> reserve(const ws::ReservationRequest& r) override {
        auto res = inner_.reserve(r);
        if (readOnlyAfterReserve && res.ok()) store_->setReadOnly(true);
        return res;
    }
    Result<ws::ProviderAttemptRecord> markDispatched(const ws::ProviderAttemptId& id) override { return inner_.markDispatched(id); }
    Result<ws::ProviderAttemptRecord> settle(const ws::ProviderAttemptId& id, const ws::Settlement& s) override {
        if (refuseSettle) return Result<ws::ProviderAttemptRecord>::fail("ws.store.io", "settle refused by the test port");
        const bool ro = store_->readOnly();
        if (ro && ledgerWritable) store_->setReadOnly(false);
        auto res = inner_.settle(id, s);
        if (ro && ledgerWritable) store_->setReadOnly(true);
        return res;
    }
    bool refuseSettle = false;
    bool readOnlyAfterReserve = false;
    bool ledgerWritable = false;

private:
    ws::MemoryWorkspaceStore* store_;
    ws::DirectBudgetPort inner_;
};

ai::PriceTable pricesFor(const std::string& model, double in, double out) {
    ai::PriceTable t;
    ai::ModelPrice p;
    p.model = model;
    p.inputPerMTok = in;
    p.outputPerMTok = out;
    (void)t.set(p);
    return t;
}

// One test world: song workspace, ledger port, two mock lanes behind persistent budget layers.
struct World {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    StepClock clock;
    std::unique_ptr<ws::WorkspaceService> song;
    std::unique_ptr<TestPort> port;
    CountingMock claude{"mock-claude", ai::claudeCapabilities()};
    CountingMock qwen{"mock-qwen", ai::localCompatibleCapabilities(false)};
    std::unique_ptr<ws::PersistentBudgetProvider> claudeLayer, qwenLayer;
    CampaignLanes lanes;
    std::string budget;

    explicit World(const std::string& label, const std::string& budgetLabel = {}) {
        song = std::make_unique<ws::WorkspaceService>(ws::WorkspaceService::create(store, "campaign-song", ids).take());
        port = std::make_unique<TestPort>(store, ids);
        budget = budgetLabel.empty() ? std::string(kCampaignBudgetPrefix) + label : budgetLabel;
        restartLayers();
    }
    // A new process builds its budget layers again: nothing the old ones remembered is left.
    void restartLayers() {
        claudeLayer = std::make_unique<ws::PersistentBudgetProvider>(
            claude, *port, ws::BudgetBinding{budget, "claude", "mock-claude-profile", "mock-claude-model"},
            pricesFor("mock-claude-model", 5.0, 25.0));
        qwenLayer = std::make_unique<ws::PersistentBudgetProvider>(
            qwen, *port, ws::BudgetBinding{budget, "qwen", "mock-qwen-profile", "mock-qwen-model"}, pricesFor("mock-qwen-model", 0.0, 0.0));
        lanes.claude = laneFromBudgetLayer(*claudeLayer, *claudeLayer);
        lanes.qwen = laneFromBudgetLayer(*qwenLayer, *qwenLayer);
    }
    BatchCampaign campaign() { return BatchCampaign(*song, *port, ids, [this] { return clock(); }); }
    std::size_t events() {
        auto rd = std::move(store.read()).take();
        return rd->events(1000000).value().size();
    }
    std::string allPayloads() {
        auto rd = std::move(store.read()).take();
        std::string all;
        for (const auto& e : rd->events(1000000).value()) all += e.payload;
        return all;
    }
    ws::BudgetUsage usage(const std::string& label) { return ws::ProviderBudgetLedger(store, ids).usage(std::string(kCampaignBudgetPrefix) + label).value(); }
};

struct Handler {
    std::set<std::string> refuse;        // "brief/stage" refused on every turn
    std::set<std::string> refuseFirst;   // "brief/stage" refused on turn 1 only
    CampaignStageHandler make() {
        CampaignStageHandler h;
        h.request = [](const CampaignStepContext& c) {
            ai::StructuredRequest r;
            r.system = "campaign stage " + c.stage.key;
            r.turns.push_back(ai::ChatTurn{"user", "brief=" + c.brief.id + " stage=" + c.stage.key + " turn=" + std::to_string(c.turn) +
                                                       " prior=" + std::to_string(c.outputs.size()) +
                                                       " reasons=" + std::to_string(c.repairReasons.size()),
                                           {}, {}});
            r.maxTokens = c.stage.maxOutputTokens;
            return r;
        };
        h.check = [this](const CampaignStepContext& c, std::string_view reply) {
            StageCheck s;
            const std::string k = c.brief.id + "/" + c.stage.key;
            if (refuse.count(k) || (refuseFirst.count(k) && c.turn == 1)) {
                s.ok = false;
                s.reasons = {"guard.fit: strong-beat chord tones below 0.9"};
                return s;
            }
            s.ok = true;
            s.output = "out:" + std::string(reply);
            return s;
        };
        h.offline = [](const CampaignStepContext& c) -> Result<std::string> { return "offline:" + c.stage.key + ":" + c.brief.id; };
        return h;
    }
};

CampaignSpec spec4(const std::string& label) {
    CampaignSpec s;
    s.label = label;
    for (int i = 1; i <= 4; ++i) s.briefs.push_back(CampaignBrief{"b" + std::to_string(i), "Brief " + std::to_string(i) + ": a calm lofi song in A minor"});
    s.limits.maxCostMicros = 10'000'000;  // 10 USD of mock money
    return s;
}

int countLane(const std::vector<CampaignStage>& st, CampaignLane l) {
    int n = 0;
    for (const auto& s : st) n += s.lane == l ? 1 : 0;
    return n;
}

void printUsage(const char* what, const ws::BudgetUsage& u) {
    std::printf("  %-34s requests=%lld in=%lld out=%lld cost_micros=%lld open=%d uncertain=%d\n", what, static_cast<long long>(u.requests),
                static_cast<long long>(u.inputTokens), static_cast<long long>(u.outputTokens), static_cast<long long>(u.knownCostMicros),
                u.openAttempts, u.uncertainAttempts);
}

const CampaignPendingDecision* findPending(const std::vector<CampaignPendingDecision>& p, const std::string& step) {
    for (const auto& d : p)
        if (d.step == step) return &d;
    return nullptr;
}

const CampaignBriefView* findBrief(const CampaignView& v, const std::string& id) {
    for (const auto& b : v.briefs)
        if (b.id == id) return &b;
    return nullptr;
}

}  // namespace

MG_TEST_MAIN(batch_campaign_check) {
    // ---------------- default stage table ----------------
    const auto stages = defaultSongStages();
    BC_CHECK(stages.size() == 11);
    BC_CHECK(countLane(stages, CampaignLane::Claude) == 3);
    BC_CHECK(countLane(stages, CampaignLane::Qwen) == 3);
    BC_CHECK(countLane(stages, CampaignLane::Offline) == 5);
    BC_CHECK(stages.front().key == "S0" && stages.front().lane == CampaignLane::Claude);
    BC_CHECK(campaignLaneName(CampaignLane::Qwen) == "qwen");
    BC_CHECK(campaignLaneFromName("claude") == CampaignLane::Claude);

    // ---------------- spec validation (negative inputs) ----------------
    {
        auto s = spec4("neg");
        BC_CHECK(validateCampaignSpec(s).ok());
        auto e = s; e.briefs.clear();
        BC_CHECK(validateCampaignSpec(e).error().code == "orch.campaign.spec");
        e = s; e.briefs[1].id = "b1";
        BC_CHECK(!validateCampaignSpec(e).ok());
        e = s; e.briefs[0].text = std::string(kMaxCampaignBriefBytes + 1, 'x');
        BC_CHECK(!validateCampaignSpec(e).ok());
        e = s; e.briefs[0].text.clear();
        BC_CHECK(!validateCampaignSpec(e).ok());
        e = s; e.label = "Bad Label";
        BC_CHECK(!validateCampaignSpec(e).ok());
        e = s; e.stages[0].repairTurns = 2;
        BC_CHECK(!validateCampaignSpec(e).ok());
        e = s; e.stages[1].key = e.stages[0].key;
        BC_CHECK(!validateCampaignSpec(e).ok());
        e = s; e.stages[0].maxOutputTokens = 0;
        BC_CHECK(!validateCampaignSpec(e).ok());
        e = s; e.briefs.resize(kMaxCampaignBriefs + 1, CampaignBrief{"x", "y"});
        BC_CHECK(!validateCampaignSpec(e).ok());
    }

    // ---------------- US1: uninterrupted 4-brief run (the oracle) ----------------
    ws::BudgetUsage oracle;
    {
        World w("ep");
        Handler h;
        auto hd = h.make();
        auto before = w.song->snapshot("main").take();
        auto c = w.campaign();
        auto id = c.create(spec4("ep"));
        BC_CHECK(id.ok());
        BC_CHECK(c.create(spec4("ep")).error().code == "orch.campaign.exists");
        const auto t0 = std::chrono::steady_clock::now();
        auto rep = c.run(id.value(), w.lanes, hd);
        const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        BC_CHECK(rep.ok());
        BC_CHECK(rep.value().stop == "completed");
        BC_CHECK(rep.value().briefsDone == 4);
        BC_CHECK(rep.value().sent == 24);
        BC_CHECK(rep.value().offlineSteps == 20);
        BC_CHECK(w.claude.calls == 12 && w.qwen.calls == 12);
        for (const auto& [t, n] : w.claude.perText) BC_CHECK(n == 1 && t.find("stage=S") != std::string::npos);
        for (const auto& [t, n] : w.qwen.perText) BC_CHECK(n == 1);
        // Claude-lane stages reached only Claude.
        for (const auto& [t, n] : w.claude.perText) BC_CHECK(t.find("stage=S0 ") != std::string::npos || t.find("stage=S1 ") != std::string::npos ||
                                                              t.find("stage=S5b ") != std::string::npos);
        for (const auto& [t, n] : w.qwen.perText) BC_CHECK(t.find("stage=S2 ") != std::string::npos || t.find("stage=S5a ") != std::string::npos ||
                                                            t.find("stage=S7 ") != std::string::npos);
        // Earlier outputs reach later stages (prior counts grow).
        BC_CHECK(w.claude.perText.count("brief=b1 stage=S0 turn=1 prior=0 reasons=0") == 1);
        BC_CHECK(w.claude.perText.count("brief=b1 stage=S5b turn=1 prior=7 reasons=0") == 1);
        oracle = w.usage("ep");
        BC_CHECK(oracle.requests == 24 && oracle.openAttempts == 0 && oracle.uncertainAttempts == 0);
        BC_CHECK(oracle.knownCostMicros > 0);
        // View: every reservation, totals equal the ledger, read-only and repeatable.
        const std::size_t ev = w.events();
        auto v1 = c.view(id.value());
        auto v2 = c.view(id.value());
        BC_CHECK(v1.ok() && v2.ok());
        BC_CHECK(w.events() == ev);
        BC_CHECK(v1.value().toJson().dump() == v2.value().toJson().dump());
        BC_CHECK(v1.value().reservations.size() == 24);
        for (const auto& r : v1.value().reservations) BC_CHECK(r.state == "completed" && r.dispatched && !r.request.empty() && r.charged.requests == 1);
        BC_CHECK(v1.value().session.requests == oracle.requests && v1.value().session.knownCostMicros == oracle.knownCostMicros);
        BC_CHECK(v1.value().claude.requests == 12 && v1.value().qwen.requests == 12);
        BC_CHECK(v1.value().qwen.knownCostMicros == 0);
        BC_CHECK(v1.value().mock);
        BC_CHECK(v1.value().toJson().dump().find("mockStatement") != std::string::npos);
        for (const auto& b : v1.value().briefs) BC_CHECK(b.state == "done" && b.steps.size() == 11);
        BC_CHECK(v1.value().pending.empty());
        // Resume after completion: nothing sent, nothing written.
        auto again = w.campaign().run(id.value(), w.lanes, hd);
        BC_CHECK(again.ok() && again.value().sent == 0 && again.value().stop == "completed");
        BC_CHECK(w.events() == ev && w.claude.calls == 12);
        // Privacy and labels: no raw reply text, URLs or key-shaped text in events; mock labelled.
        const std::string all = w.allPayloads();
        BC_CHECK(all.find("reply:") == std::string::npos);
        BC_CHECK(all.find("http") == std::string::npos);
        BC_CHECK(all.find("sk-ant") == std::string::npos);
        BC_CHECK(all.find("\"mock\":true") != std::string::npos);
        // The song is unchanged.
        auto after = w.song->snapshot("main").take();
        BC_CHECK(after.revision.id == before.revision.id);
        BC_CHECK(secs < 10.0);
        std::printf("batch_campaign_check: uninterrupted 4 briefs x 11 stages in %.3f s (mock providers)\n", secs);
        printUsage("oracle ledger (uninterrupted)", oracle);
        std::printf("  view: %zu reservations, claude requests=%lld qwen requests=%lld\n", v1.value().reservations.size(),
                    static_cast<long long>(v1.value().claude.requests), static_cast<long long>(v1.value().qwen.requests));
    }

    // ---------------- US2: interruption before the send ----------------
    {
        World w("ep");
        Handler h;
        auto hd = h.make();
        auto c = w.campaign();
        auto id = c.create(spec4("ep")).take();
        auto rep = c.run(id, w.lanes, hd, [](CampaignPoint p, std::string_view k) { return p == CampaignPoint::BeforeSend && k == "b2/S1/1"; });
        BC_CHECK(rep.ok() && rep.value().stop == "interrupted");
        const int claudeBefore = w.claude.calls;
        auto mid = w.usage("ep");
        BC_CHECK(mid.openAttempts == 1);
        auto view = c.view(id).take();
        bool sawReserved = false;
        for (const auto& r : view.reservations) sawReserved |= (r.state == "reserved" && !r.dispatched && r.stage == "S1" && r.brief == "b2");
        BC_CHECK(sawReserved);
        auto resumed = w.campaign().run(id, w.lanes, hd);  // a new campaign object: the reopened application
        BC_CHECK(resumed.ok() && resumed.value().stop == "completed");
        BC_CHECK(resumed.value().released == 1 && resumed.value().briefsDone == 4);
        BC_CHECK(w.claude.calls == 12 && w.qwen.calls == 12);
        for (const auto& [t, n] : w.claude.perText) BC_CHECK(n == 1);
        auto u = w.usage("ep");
        BC_CHECK(u.requests == oracle.requests && u.knownCostMicros == oracle.knownCostMicros && u.inputTokens == oracle.inputTokens &&
                 u.outputTokens == oracle.outputTokens);
        auto v = c.view(id).take();
        int released = 0;
        for (const auto& r : v.reservations) released += r.state == "released" ? 1 : 0;
        BC_CHECK(released == 1 && v.reservations.size() == 25);
        std::printf("batch_campaign_check: before_send at b2/S1/1: claude calls %d -> %d after resume (oracle 12)\n", claudeBefore, w.claude.calls);
        printUsage("ledger before resume", mid);
        printUsage("ledger after resume", u);
    }

    // ---------------- US2: interruption after the send, reservation left dispatched ----------------
    {
        World w("ep");
        Handler h;
        auto hd = h.make();
        auto c = w.campaign();
        auto id = c.create(spec4("ep")).take();
        auto rep = c.run(id, w.lanes, hd, [&w](CampaignPoint p, std::string_view k) {
            if (p == CampaignPoint::BeforeSend) w.port->refuseSettle = (k == "b2/S1/1");
            return p == CampaignPoint::AfterSend && k == "b2/S1/1";
        });
        BC_CHECK(rep.ok() && rep.value().stop == "interrupted");
        w.port->refuseSettle = false;
        w.restartLayers();
        const std::string sent = "brief=b2 stage=S1 turn=1 prior=1 reasons=0";
        BC_CHECK(w.claude.perText[sent] == 1);
        auto mid = w.usage("ep");
        auto resumed = w.campaign().run(id, w.lanes, hd);
        BC_CHECK(resumed.ok() && resumed.value().stop == "completed");
        BC_CHECK(resumed.value().uncertain == 1 && resumed.value().briefsHeld == 1 && resumed.value().briefsDone == 3);
        BC_CHECK(w.claude.perText[sent] == 1);  // never resent
        // Resume twice: idempotent (nothing sent, nothing written).
        const std::size_t ev = w.events();
        auto twice = w.campaign().run(id, w.lanes, hd);
        BC_CHECK(twice.ok() && twice.value().sent == 0 && w.events() == ev);
        auto pend = c.pending(id).take();
        BC_CHECK(pend.size() == 1);
        const auto* p = findPending(pend, "b2/S1/1");
        BC_CHECK(p && p->reason == "uncertain" && p->dispatched && p->billable && p->acknowledgementRequired && p->choices.size() == 2);
        BC_CHECK(p->explanation.find("charge") != std::string::npos);
        auto v = c.view(id).take();
        BC_CHECK(findBrief(v, "b2")->state == "held");
        bool sawDispatched = false;
        for (const auto& r : v.reservations) sawDispatched |= (r.state == "dispatched" && r.brief == "b2" && r.stage == "S1");
        BC_CHECK(sawDispatched);
        // Startup recovery of the ledger (the application's): dispatched -> uncertain, still held, still not resent.
        BC_CHECK(ws::ProviderBudgetLedger(w.store, w.ids).recoverInterrupted().value() == 1);
        auto r3 = w.campaign().run(id, w.lanes, hd);
        BC_CHECK(r3.ok() && r3.value().sent == 0 && w.claude.perText[sent] == 1);
        // Only the person resolves; a billable dispatched retry needs the acknowledgement.
        BC_CHECK(c.resolve(id, p->request, CampaignChoice::Retry, ws::Actor::agent("lead")).error().code == "orch.campaign.not_permitted");
        BC_CHECK(c.resolve(id, p->request, CampaignChoice::Retry, ws::Actor::system()).error().code == "orch.campaign.not_permitted");
        BC_CHECK(c.resolve(id, p->request, CampaignChoice::Retry, ws::Actor::user()).error().code == "orch.campaign.confirmation");
        BC_CHECK(c.resolve(id, "evt_unknown", CampaignChoice::Retry, ws::Actor::user(), true).error().code == "orch.campaign.not_pending");
        BC_CHECK(c.resolve(id, p->request, CampaignChoice::Retry, ws::Actor::user(), true).ok());
        BC_CHECK(c.resolve(id, p->request, CampaignChoice::Retry, ws::Actor::user(), true).error().code == "orch.campaign.not_pending");
        auto r4 = w.campaign().run(id, w.lanes, hd);
        BC_CHECK(r4.ok() && r4.value().stop == "completed" && r4.value().briefsDone == 4);
        BC_CHECK(w.claude.perText[sent] == 2);  // exactly one explicit retry
        BC_CHECK(w.claude.calls == 13 && w.qwen.calls == 12);
        auto u = w.usage("ep");
        BC_CHECK(u.requests == oracle.requests + 1);  // the person's retry; the uncertain attempt stays charged at its reservation
        std::printf("batch_campaign_check: after_send (dispatched) at b2/S1/1: held, 0 automatic resends; person retry -> claude calls 13\n");
        printUsage("ledger before resume", mid);
        printUsage("ledger after person retry", u);
    }

    // ---------------- US2: interruption after the send, reservation settled (result not stored) -> abandon ----------------
    {
        World w("ep");
        Handler h;
        auto hd = h.make();
        auto c = w.campaign();
        auto id = c.create(spec4("ep")).take();
        auto rep = c.run(id, w.lanes, hd, [](CampaignPoint p, std::string_view k) { return p == CampaignPoint::AfterSend && k == "b3/S2/1"; });
        BC_CHECK(rep.ok() && rep.value().stop == "interrupted");
        auto resumed = w.campaign().run(id, w.lanes, hd);
        BC_CHECK(resumed.ok() && resumed.value().uncertain == 1 && resumed.value().briefsDone == 3);
        auto pend = c.pending(id).take();
        const auto* p = findPending(pend, "b3/S2/1");
        BC_CHECK(p && p->reason == "uncertain" && p->dispatched);
        BC_CHECK(!p->billable && !p->acknowledgementRequired);  // the local lane is priced at zero
        const int qwenBefore = w.qwen.calls;
        BC_CHECK(c.resolve(id, p->request, CampaignChoice::Abandon, ws::Actor::user()).ok());
        auto r2 = w.campaign().run(id, w.lanes, hd);
        BC_CHECK(r2.ok() && r2.value().sent == 0 && r2.value().briefsAbandoned == 1 && w.qwen.calls == qwenBefore);
        auto v = c.view(id).take();
        BC_CHECK(findBrief(v, "b3")->state == "abandoned");
        BC_CHECK(v.pending.empty());
        std::printf("batch_campaign_check: after_send (settled, no result) at b3/S2/1: held, person abandoned, 0 resends\n");
    }

    // ---------------- US2: interruption after the result, before the decision ----------------
    {
        World w("ep");
        Handler h;
        auto hd = h.make();
        auto c = w.campaign();
        auto id = c.create(spec4("ep")).take();
        auto rep = c.run(id, w.lanes, hd, [](CampaignPoint p, std::string_view k) { return p == CampaignPoint::AfterResult && k == "b3/S5b/1"; });
        BC_CHECK(rep.ok() && rep.value().stop == "interrupted");
        auto mid = w.usage("ep");
        auto resumed = w.campaign().run(id, w.lanes, hd);
        BC_CHECK(resumed.ok() && resumed.value().stop == "completed" && resumed.value().finishedFromStored == 1 && resumed.value().briefsDone == 4);
        BC_CHECK(w.claude.calls == 12 && w.qwen.calls == 12);
        auto u = w.usage("ep");
        BC_CHECK(u.requests == oracle.requests && u.knownCostMicros == oracle.knownCostMicros);
        std::printf("batch_campaign_check: after_result at b3/S5b/1: stored result used, claude calls 12 (oracle 12)\n");
        printUsage("ledger before resume", mid);
        printUsage("ledger after resume", u);
    }

    // ---------------- generic recovery ran first: a never-sent reservation is held, retry needs no acknowledgement ----------------
    {
        World w("ep");
        Handler h;
        auto hd = h.make();
        auto c = w.campaign();
        auto id = c.create(spec4("ep")).take();
        auto rep = c.run(id, w.lanes, hd, [](CampaignPoint p, std::string_view k) { return p == CampaignPoint::BeforeSend && k == "b1/S0/1"; });
        BC_CHECK(rep.ok() && rep.value().stop == "interrupted");
        BC_CHECK(ws::ProviderBudgetLedger(w.store, w.ids).recoverInterrupted().value() == 1);
        auto resumed = w.campaign().run(id, w.lanes, hd);
        BC_CHECK(resumed.ok() && resumed.value().uncertain == 1 && w.claude.perText.count("brief=b1 stage=S0 turn=1 prior=0 reasons=0") == 0);
        auto pend = c.pending(id).take();
        const auto* p = findPending(pend, "b1/S0/1");
        BC_CHECK(p && !p->dispatched && !p->acknowledgementRequired);
        BC_CHECK(p->explanation.find("never sent") != std::string::npos);
        BC_CHECK(c.resolve(id, p->request, CampaignChoice::Retry, ws::Actor::user()).ok());
        auto r2 = w.campaign().run(id, w.lanes, hd);
        BC_CHECK(r2.ok() && r2.value().briefsDone == 4 && w.claude.calls == 12);
    }

    // ---------------- FR-008: provider failure held, never resent; person retry ----------------
    {
        World w("ep");
        Handler h;
        auto hd = h.make();
        w.claude.failOn.insert("brief=b1 stage=S0 turn=1");
        auto c = w.campaign();
        auto id = c.create(spec4("ep")).take();
        auto rep = c.run(id, w.lanes, hd);
        BC_CHECK(rep.ok() && rep.value().briefsHeld == 1 && rep.value().briefsDone == 3);
        auto r2 = w.campaign().run(id, w.lanes, hd);
        BC_CHECK(r2.ok() && r2.value().sent == 0);
        BC_CHECK(w.claude.perText["brief=b1 stage=S0 turn=1 prior=0 reasons=0"] == 1);
        auto pend = c.pending(id).take();
        const auto* p = findPending(pend, "b1/S0/1");
        BC_CHECK(p && p->reason == "provider_failed" && !p->acknowledgementRequired);
        w.claude.failOn.clear();
        BC_CHECK(c.resolve(id, p->request, CampaignChoice::Retry, ws::Actor::user()).ok());
        auto r3 = w.campaign().run(id, w.lanes, hd);
        BC_CHECK(r3.ok() && r3.value().briefsDone == 4 && w.claude.perText["brief=b1 stage=S0 turn=1 prior=0 reasons=0"] == 2);
    }

    // ---------------- FR-009: guard repair once, then brief failure; other briefs continue ----------------
    {
        World w("ep");
        Handler h;
        h.refuseFirst.insert("b1/S1");  // S1 has one repair turn
        h.refuse.insert("b2/S1");
        h.refuse.insert("b3/S2");       // S2 has no repair turn
        auto hd = h.make();
        auto c = w.campaign();
        auto id = c.create(spec4("ep")).take();
        auto rep = c.run(id, w.lanes, hd);
        BC_CHECK(rep.ok() && rep.value().stop == "completed");
        BC_CHECK(rep.value().repairs == 2 && rep.value().briefsDone == 2 && rep.value().briefsFailed == 2);
        BC_CHECK(w.claude.perText.count("brief=b1 stage=S1 turn=2 prior=1 reasons=1") == 1);
        BC_CHECK(w.claude.perText.count("brief=b2 stage=S1 turn=2 prior=1 reasons=1") == 1);
        BC_CHECK(w.claude.perText.count("brief=b2 stage=S1 turn=3 prior=1 reasons=1") == 0);
        BC_CHECK(w.qwen.perText.count("brief=b3 stage=S2 turn=2 prior=3 reasons=1") == 0);
        auto v = c.view(id).take();
        BC_CHECK(findBrief(v, "b2")->state == "failed" && findBrief(v, "b1")->state == "done");
    }

    // ---------------- FR-003: budget refusal stops before the send ----------------
    {
        World w("tight");
        Handler h;
        auto hd = h.make();
        auto c = w.campaign();
        auto s = spec4("tight");
        s.limits.maxRequests = 5;
        auto id = c.create(s).take();
        auto rep = c.run(id, w.lanes, hd);
        BC_CHECK(rep.ok() && rep.value().stop == "budget");
        BC_CHECK(rep.value().stopDetail.find("budget") != std::string::npos);
        BC_CHECK(rep.value().sent == 5 && w.claude.calls + w.qwen.calls == 5);
        auto u = w.usage("tight");
        BC_CHECK(u.requests == 5 && u.openAttempts == 0);
        auto again = w.campaign().run(id, w.lanes, hd);
        BC_CHECK(again.ok() && again.value().stop == "budget" && w.claude.calls + w.qwen.calls == 5);
        // Role budget limit on the Claude lane.
        World w2("role");
        auto c2 = w2.campaign();
        auto s2 = spec4("role");
        ws::BudgetLimitValues claudeOnly;
        claudeOnly.maxRequests = 2;
        s2.claudeLimits = claudeOnly;
        auto id2 = c2.create(s2).take();
        auto rep2 = c2.run(id2, w2.lanes, hd);
        BC_CHECK(rep2.ok() && rep2.value().stop == "budget" && w2.claude.calls == 2);
    }

    // ---------------- lanes, bindings, unknown campaign, read-only ----------------
    {
        World w("ep");
        Handler h;
        auto hd = h.make();
        auto c = w.campaign();
        auto id = c.create(spec4("ep")).take();
        const std::size_t ev = w.events();
        CampaignLanes noClaude;
        noClaude.qwen = w.lanes.qwen;
        BC_CHECK(c.run(id, noClaude, hd).error().code == "orch.campaign.lane_missing");
        BC_CHECK(w.events() == ev && w.qwen.calls == 0);
        CampaignStageHandler noOffline = hd;
        noOffline.offline = nullptr;
        BC_CHECK(c.run(id, w.lanes, noOffline).error().code == "orch.campaign.handler");
        BC_CHECK(c.run("evt_nope", w.lanes, hd).error().code == "orch.campaign.unknown");
        BC_CHECK(c.view("evt_nope").error().code == "orch.campaign.unknown");
        // Swapped lanes: the Qwen chain bound to the Claude lane names role qwen -> refused, nothing sent or reserved.
        CampaignLanes swapped;
        swapped.claude = w.lanes.qwen;
        swapped.qwen = w.lanes.claude;
        auto r = c.run(id, swapped, hd);
        BC_CHECK(!r.ok() && r.error().code == "orch.campaign.binding");
        BC_CHECK(w.claude.calls == 0 && w.qwen.calls == 0 && w.usage("ep").attempts == 0);
        // A chain bound to another budget.
        World other("ep", "campaign:elsewhere");
        auto oc = other.campaign();
        auto oid = oc.create(spec4("ep")).take();
        BC_CHECK(oc.run(oid, other.lanes, hd).error().code == "orch.campaign.binding");
        BC_CHECK(other.claude.calls == 0);
        // Read-only workspace.
        w.store.setReadOnly(true);
        BC_CHECK(c.run(id, w.lanes, hd).error().code == "ws.service.read_only");
        BC_CHECK(c.create(spec4("ro")).error().code == "ws.service.read_only");
        BC_CHECK(c.view(id).ok());
        w.store.setReadOnly(false);
    }

    // ---------------- persistence faults (T019) ----------------
    {
        // The request event cannot be written after the reservation: released at no charge, nothing sent.
        World w("ep");
        Handler h;
        auto hd = h.make();
        auto c = w.campaign();
        auto id = c.create(spec4("ep")).take();
        w.port->readOnlyAfterReserve = true;
        w.port->ledgerWritable = true;
        auto r = c.run(id, w.lanes, hd);
        BC_CHECK(!r.ok() && r.error().code == "ws.service.read_only");
        w.port->readOnlyAfterReserve = false;
        w.store.setReadOnly(false);
        BC_CHECK(w.claude.calls == 0);
        auto u = w.usage("ep");
        BC_CHECK(u.attempts == 1 && u.requests == 0 && u.openAttempts == 0 && u.knownCostMicros == 0);
        auto r2 = w.campaign().run(id, w.lanes, hd);
        BC_CHECK(r2.ok() && r2.value().briefsDone == 4 && w.claude.calls == 12 && w.qwen.calls == 12);
        BC_CHECK(w.usage("ep").requests == oracle.requests && w.usage("ep").knownCostMicros == oracle.knownCostMicros);
    }
    {
        // The result cannot be stored after the send: the run stops, and on resume the step is uncertain, never resent.
        World w("ep");
        Handler h;
        auto hd = h.make();
        auto c = w.campaign();
        auto id = c.create(spec4("ep")).take();
        const std::string target = "brief=b1 stage=S1 turn=1 prior=1 reasons=0";
        w.claude.onSend = [&w, target](const std::string& text) {
            if (text == target) w.store.setReadOnly(true);
        };
        auto r = c.run(id, w.lanes, hd);
        BC_CHECK(r.ok() && r.value().stop == "persistence");
        w.claude.onSend = nullptr;
        w.store.setReadOnly(false);
        auto r2 = w.campaign().run(id, w.lanes, hd);
        BC_CHECK(r2.ok() && r2.value().uncertain == 1 && r2.value().briefsHeld == 1 && r2.value().briefsDone == 3);
        BC_CHECK(w.claude.perText[target] == 1);
        auto pend = c.pending(id).take();
        BC_CHECK(findPending(pend, "b1/S1/1") != nullptr && findPending(pend, "b1/S1/1")->acknowledgementRequired);
        std::printf("batch_campaign_check: persistence faults: request-event failure released the reservation; result-event failure held as uncertain\n");
    }

    {
        // MG-1134 FR-030: the answer arrived but its cost cannot be recorded: the result is kept and the run stops.
        World w("ep");
        Handler h;
        auto hd = h.make();
        auto c = w.campaign();
        auto id = c.create(spec4("ep")).take();
        const std::string target = "brief=b1 stage=S1 turn=1 prior=1 reasons=0";
        w.claude.onSend = [&w, target](const std::string& text) {
            if (text == target) w.port->refuseSettle = true;
        };
        auto r = c.run(id, w.lanes, hd);
        BC_CHECK(r.ok() && r.value().stop == "persistence" && r.value().sent == 2);
        BC_CHECK(w.claudeLayer->unsettledAttempt().has_value());
        const std::string attempt = w.claudeLayer->unsettledAttempt()->id.str();
        BC_CHECK(r.value().stopDetail.rfind("budget.persistent_unsettled: ", 0) == 0 && r.value().stopDetail.find(attempt) != std::string::npos);
        BC_CHECK(w.usage("ep").openAttempts == 1);
        // Still failing: nothing is sent or reserved on either lane, and the kept result is not asked for again.
        auto r2 = w.campaign().run(id, w.lanes, hd);
        BC_CHECK(r2.ok() && r2.value().stop == "persistence" && r2.value().sent == 0);
        BC_CHECK(w.claude.perText[target] == 1 && w.claude.calls == 2 && w.qwen.calls == 0 && w.usage("ep").attempts == 2);
        w.claude.onSend = nullptr;
        w.port->refuseSettle = false;
        auto r3 = w.campaign().run(id, w.lanes, hd);
        BC_CHECK(r3.ok() && r3.value().stop == "completed" && r3.value().briefsDone == 4);
        BC_CHECK(w.claude.calls == 12 && w.qwen.calls == 12 && w.claude.perText[target] == 1);
        auto u = w.usage("ep");
        BC_CHECK(u.openAttempts == 0 && u.requests == oracle.requests && u.knownCostMicros == oracle.knownCostMicros);
        std::printf("batch_campaign_check: unrecorded cost at b1/S1/1: run stopped, answer kept, 0 resends\n");
    }

    // ---------------- crash between the reservation and the request event (T020) ----------------
    {
        World w("ep");
        Handler h;
        auto hd = h.make();
        auto c = w.campaign();
        auto id = c.create(spec4("ep")).take();
        ai::StructuredRequest probe;
        probe.turns.push_back(ai::ChatTurn{"user", "orphan", {}, {}});
        probe.maxTokens = 2048;
        auto orphan = w.port->reserve(w.claudeLayer->reservationFor(probe));
        BC_CHECK(orphan.ok());
        BC_CHECK(w.usage("ep").openAttempts == 1);
        auto r = w.campaign().run(id, w.lanes, hd);
        BC_CHECK(r.ok() && r.value().released == 1 && r.value().briefsDone == 4);
        auto u = w.usage("ep");
        BC_CHECK(u.openAttempts == 0 && u.requests == oracle.requests && u.knownCostMicros == oracle.knownCostMicros);
        auto v = c.view(id).take();
        bool sawOrphan = false;
        for (const auto& res : v.reservations) sawOrphan |= (res.providerAttempt == orphan.value().id.str() && res.state == "released" && res.request.empty());
        BC_CHECK(sawOrphan);
        auto again = w.campaign().run(id, w.lanes, hd);
        BC_CHECK(again.ok() && again.value().released == 0 && again.value().sent == 0);
        std::printf("batch_campaign_check: unreferenced reservation (crash before the request event) released on resume at no charge\n");
    }

    std::printf("batch_campaign_check: OK\n");
    return 0;
}
