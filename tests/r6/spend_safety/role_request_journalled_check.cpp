// MG-833 (R6-257): core.r6_role_request_journalled (RP-178 F5-06). A single-request role call (no tools) through the
// workspace provider ledger layer: the record of the request exists, names the calling role and is marked dispatched at
// the moment the scripted provider receives it; afterwards it is completed with the reported tokens and the cost from
// the prices. A planted save failure before sending sends nothing (budget.persistent_unavailable); a save failure after
// sending leaves the record open, and recovery on reopen marks it uncertain, charged at its reservation, never resent.
// Plus the stricter-limits rule used by the studio chains. Scripted providers only: Qt-free, no network, 0 USD.
#include "mg_test_main.h"

#include <atomic>
#include <cstdio>
#include <memory>
#include <string>

#include "midigenesis/ai/budget.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::orch;

#define RJ_CHECK(x) do { if (!(x)) { std::printf("r6_role_request_journalled_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
constexpr const char* kLabel = "studio 2026-12-04 00:00:00Z";
constexpr const char* kModel = "priced-model";

ai::ProviderCapabilities caps() {
    auto c = ai::claudeCapabilities();
    c.kind = ai::ProviderKind::Mock;
    c.remote = false;
    c.requiresConsent = false;
    c.requiresCredential = false;
    c.toolUse = false;
    return c;
}
ai::StructuredResponse okAnswer() {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = R"({"commentary":"Symbolic findings summarized."})";
    r.model = kModel;
    r.stopReason = ai::StopReason::EndTurn;
    r.usage.reported = true;
    r.usage.inputTokens = 1000;
    r.usage.outputTokens = 200;
    return r;
}
ai::PriceTable prices() {
    ai::PriceTable t;
    ai::ModelPrice p;
    p.model = kModel;
    p.inputPerMTok = 3.0;
    p.outputPerMTok = 15.0;
    (void)t.set(p);
    return t;
}
ai::StructuredRequest request() {
    ai::StructuredRequest r;
    r.model = kModel;
    r.system = "You are the lead composer. Answer with one JSON object.";
    r.turns = {{"user", "Plan the song.", {}, {}}};
    r.maxTokens = 400;
    return r;
}

// Looks into the ledger at the moment the request reaches the provider.
class ProbeProvider : public ai::ModelProvider {
public:
    ProbeProvider(ai::ModelProvider& inner, std::shared_ptr<ws::MemoryWorkspaceStore> store) : inner_(inner), store_(std::move(store)) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        auto atts = ws::ProviderBudgetLedger(*store_).attempts(kLabel);
        if (atts.ok() && atts.value().size() == 1) {
            seenState = std::string(ws::attemptStateName(atts.value().front().state));
            seenRole = atts.value().front().role;
            seenDispatched = atts.value().front().dispatched;
        }
        ++sends;
        return inner_.send(r);
    }
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }
    int sends = 0;
    std::string seenState, seenRole;
    bool seenDispatched = false;

private:
    ai::ModelProvider& inner_;
    std::shared_ptr<ws::MemoryWorkspaceStore> store_;
};

std::shared_ptr<ws::MemoryWorkspaceStore> newSong() {
    auto mem = std::make_shared<ws::MemoryWorkspaceStore>();
    if (!ws::WorkspaceService::create(*mem, "spend safety").ok()) return nullptr;
    return mem;
}
// Opens the song for every ledger call; from call number `failFrom` on (1-based) the save fails.
ws::OpenOnUseBudgetPort::StoreOpener opener(std::shared_ptr<ws::MemoryWorkspaceStore> mem, std::shared_ptr<std::atomic<int>> calls, int failFrom) {
    return [mem, calls, failFrom]() -> Result<std::shared_ptr<ws::WorkspaceStore>> {
        const int n = ++*calls;
        if (failFrom > 0 && n >= failFrom) return Error{"ws.store.io", "planted save failure"};
        return std::shared_ptr<ws::WorkspaceStore>(mem);
    };
}
ws::BudgetBinding binding() { return ws::BudgetBinding{kLabel, "composer_session", "claude", kModel}; }
}  // namespace

MG_TEST_MAIN(r6_role_request_journalled_check) {
    ProviderBudget budget;
    budget.maxCalls = 1;
    budget.maxOutputTokens = 400;

    // US3 scenarios 1-2: recorded before sending with the calling role; closed with tokens and cost afterwards.
    {
        auto mem = newSong();
        RJ_CHECK(mem);
        ai::ScriptedModelProvider mock("scripted", caps(), {okAnswer()});
        ProbeProvider probe(mock, mem);
        ws::OpenOnUseBudgetPort port(opener(mem, std::make_shared<std::atomic<int>>(0), 0), kLabel);
        ws::PersistentBudgetProvider recorded(probe, port, binding(), prices());
        Provenance prov;
        prov.role = "lead_composer";
        const ProviderAnswer ans = askProvider(recorded, request(), budget, prov);
        RJ_CHECK(ans.ok);
        RJ_CHECK(probe.sends == 1);
        RJ_CHECK(probe.seenDispatched);
        RJ_CHECK(probe.seenState == "dispatched");
        RJ_CHECK(probe.seenRole == "lead_composer");
        auto atts = ws::ProviderBudgetLedger(*mem).attempts(kLabel);
        RJ_CHECK(atts.ok() && atts.value().size() == 1);
        const auto& a = atts.value().front();
        RJ_CHECK(a.state == ws::AttemptState::Completed);
        RJ_CHECK(a.usageKnown && a.inputTokens == 1000 && a.outputTokens == 200);
        // 1000 x 3 / 1e6 + 200 x 15 / 1e6 = 0.006 USD = 6000 micro-units
        RJ_CHECK(a.costMicros && *a.costMicros == 6000);
        RJ_CHECK(a.providerProfile == "claude" && a.model == kModel);
    }

    // US3 scenario 3: the record cannot be saved before sending -> nothing is sent.
    {
        auto mem = newSong();
        RJ_CHECK(mem);
        ai::ScriptedModelProvider mock("scripted", caps(), {okAnswer()});
        ProbeProvider probe(mock, mem);
        ws::OpenOnUseBudgetPort port(opener(mem, std::make_shared<std::atomic<int>>(0), 1), kLabel);
        ws::PersistentBudgetProvider recorded(probe, port, binding(), prices());
        Provenance prov;
        prov.role = "lead_composer";
        const ProviderAnswer ans = askProvider(recorded, request(), budget, prov);
        RJ_CHECK(!ans.ok);
        RJ_CHECK(probe.sends == 0);
        RJ_CHECK(mock.calls() == 0);
        RJ_CHECK(ans.failure.find("budget.persistent_unavailable") != std::string::npos);
    }

    // US3 scenario 4: saved before sending, the answer cannot be recorded -> uncertain after recovery, never resent.
    {
        auto mem = newSong();
        RJ_CHECK(mem);
        ai::ScriptedModelProvider mock("scripted", caps(), {okAnswer()});
        ProbeProvider probe(mock, mem);
        // calls: 1 reserve, 2 mark dispatched, 3 settle (fails)
        ws::OpenOnUseBudgetPort port(opener(mem, std::make_shared<std::atomic<int>>(0), 3), kLabel);
        ws::PersistentBudgetProvider recorded(probe, port, binding(), prices());
        Provenance prov;
        prov.role = "lead_composer";
        const ProviderAnswer ans = askProvider(recorded, request(), budget, prov);
        RJ_CHECK(ans.ok);  // the answer itself is kept; only its record is missing
        RJ_CHECK(probe.sends == 1);
        RJ_CHECK(probe.seenRole == "lead_composer");
        ws::ProviderBudgetLedger reopened(*mem);
        auto before = reopened.attempts(kLabel);
        RJ_CHECK(before.ok() && before.value().size() == 1 && before.value().front().state == ws::AttemptState::Dispatched);
        // An attempt of another period (e.g. reserved for a request-journal intent, MG-494) is left to its own recovery.
        RJ_CHECK(reopened.openSession("journal-linked", {}).ok());
        ws::ReservationRequest other;
        other.sessionLabel = "journal-linked";
        other.role = "harmony_specialist";
        other.providerProfile = "claude";
        other.model = kModel;
        other.inputTokens = 10;
        other.outputTokens = 10;
        other.costMicros = 1;
        RJ_CHECK(reopened.reserve(other).ok());
        auto rec = reopened.recoverInterrupted(kLabel);  // the studio's reopen recovery of its own period
        RJ_CHECK(rec.ok() && rec.value() == 1);
        auto untouched = reopened.attempts("journal-linked");
        RJ_CHECK(untouched.ok() && untouched.value().size() == 1 && untouched.value().front().state == ws::AttemptState::Reserved);
        auto after = reopened.attempts(kLabel);
        RJ_CHECK(after.ok() && after.value().front().state == ws::AttemptState::Uncertain);
        RJ_CHECK(after.value().front().reservedCostMicros.has_value() && *after.value().front().reservedCostMicros > 0);
        auto usage = reopened.usage(kLabel);
        RJ_CHECK(usage.ok() && usage.value().uncertainAttempts == 1 && usage.value().requests == 1);
        RJ_CHECK(mock.calls() == 1);  // recovery sends nothing
    }

    // The stricter-limits rule of the studio chains (FR-002): 0 = unlimited.
    {
        ai::BudgetLimits a, b;
        a.maxRequests = 0;
        b.maxRequests = 5;
        a.maxCost = 2.0;
        b.maxCost = 0.5;
        a.maxTotalTokens = 1000;
        b.maxTotalTokens = 0;
        a.maxRateLimitRetries = 0;
        b.maxRateLimitRetries = 2;
        const auto s = ai::stricterLimits(a, b);
        RJ_CHECK(s.maxRequests == 5);
        RJ_CHECK(s.maxCost == 0.5);
        RJ_CHECK(s.maxTotalTokens == 1000);
        RJ_CHECK(s.maxOutputTokens == 0);
        RJ_CHECK(s.maxRateLimitRetries == 0);
    }
    std::printf("r6_role_request_journalled_check: OK\n");
    return 0;
}
