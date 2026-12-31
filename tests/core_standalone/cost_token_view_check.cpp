// MG-463 cost and token view (Qt-free, memory store). Every attempt row and every cap equals an independent oracle
// recomputed here from the stored ledger rows (MG-485 data-model rules); unknown costs read "unknown" and are never
// shown as zero; totals with unknowns are lower bounds; an attempt at another provider profile in the same period adds
// up instead of resetting; a renewal opens a new period and leaves the old one unchanged; the view writes nothing.
// Scripted ledger rows only: no provider is called.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/workspace/cost_token_view.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::ws;

#define CT_CHECK(x) do { if (!(x)) { std::printf("cost_token_view_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr const char* kA = "pp_00112233aabbccdd";
constexpr const char* kB = "pp_1111222233334444";
constexpr const char* kC = "pp_aaaabbbbccccdddd";

// Independent oracle (MG-485 data-model.md "Charge of one attempt"), written without the ledger's helper.
struct Oracle {
    std::int64_t requests = 0, in = 0, out = 0;
    std::optional<std::int64_t> cost;
    bool released = false, reported = false;
};
Oracle oracle(const ProviderAttemptRecord& a) {
    Oracle o;
    if (a.state == AttemptState::FailedUnsent || (a.state == AttemptState::Cancelled && !a.dispatched)) {
        o.released = true;
        o.cost = 0;
        return o;
    }
    const bool settledWithUsage = (a.state == AttemptState::Completed || a.state == AttemptState::FailedSent ||
                                   (a.state == AttemptState::Cancelled && a.dispatched)) && a.usageKnown;
    const bool open = a.state == AttemptState::Reserved || a.state == AttemptState::Dispatched || a.state == AttemptState::Uncertain;
    o.requests = 1;
    o.reported = settledWithUsage && !open;
    o.in = o.reported && a.inputTokens ? *a.inputTokens : a.reservedInputTokens;
    o.out = o.reported && a.outputTokens ? *a.outputTokens : a.reservedOutputTokens;
    if (!open && a.costMicros) o.cost = a.costMicros;
    else o.cost = a.reservedCostMicros;
    return o;
}

ReservationRequest req(const std::string& label, const std::string& role, const std::string& profile, std::optional<std::int64_t> cost,
                       std::int64_t in = 100, std::int64_t out = 200) {
    ReservationRequest r;
    r.sessionLabel = label;
    r.role = role;
    r.providerProfile = profile;
    r.model = "model-label";
    r.inputTokens = in;
    r.outputTokens = out;
    r.costMicros = cost;
    return r;
}

std::size_t writes(WorkspaceStore& s) {
    auto rd = std::move(s.read()).take();
    std::size_t n = rd->events(100000).value().size();
    for (const auto& b : {std::string("song-a"), std::string("song-b")}) {
        auto sb = rd->sessionBudget(b).value();
        if (sb) n += rd->providerAttempts(sb->id).value().size() * 1000;
    }
    return n;
}

bool clean(const std::string& s) {
    return s.find("sk-ant") == std::string::npos && s.find('@') == std::string::npos && s.find(":\\") == std::string::npos;
}

const CapRow* cap(const CostTokenView& v, const std::string& scope, CapDimension d) {
    for (const auto& c : v.caps)
        if (c.scope == scope && c.dimension == d) return &c;
    return nullptr;
}

}  // namespace

MG_TEST_MAIN(cost_token_view_check) {
    // ---- formatting table (FR-003) ----
    CT_CHECK(formatCostMicros(std::nullopt, "USD") == "unknown");
    CT_CHECK(formatCostMicros(0, "USD") == "0.00 USD");
    CT_CHECK(formatCostMicros(123, "USD") == "0.000123 USD");
    CT_CHECK(formatCostMicros(2500, "EUR") == "0.0025 EUR");
    CT_CHECK(formatCostMicros(1500000, "USD") == "1.50 USD");
    CT_CHECK(formatCostMicros(12345678901, "USD") == "12345.678901 USD");
    CT_CHECK(tokenSourceName(TokenSource::ReservedEstimate) == "reserved_estimate" && costSourceName(CostSource::Unknown) == "unknown");
    CT_CHECK(capDimensionName(CapDimension::OutputTokens) == "output_tokens");

    MemoryWorkspaceStore store;
    IdGenerator ids;
    auto song = WorkspaceService::create(store, "costs", ids).take();
    (void)song;
    ProviderBudgetLedger ledger(store, ids);

    // Empty state: no budget recorded.
    {
        auto none = costTokenView(store, "song-a");
        CT_CHECK(none.ok() && !none->budgetExists && none->attempts.empty() && none->caps.empty());
        auto bad = costTokenView(store, "");
        CT_CHECK(!bad.ok() && bad.error().code == "ws.budget.label");
    }

    BudgetLimitValues limits;
    limits.maxRequests = 10;
    limits.maxInputTokens = 5000;
    limits.maxOutputTokens = 5000;
    limits.currency = "USD";
    CT_CHECK(ledger.openSession("song-a", limits).ok());
    BudgetLimitValues roleLimits;
    roleLimits.maxRequests = 5;
    CT_CHECK(ledger.setRoleBudget("song-a", "melody", roleLimits).ok());

    // a4: uncertain (dispatched, then the process died) - before any other open attempt exists.
    auto a4 = ledger.reserve(req("song-a", "melody", kA, 600));
    CT_CHECK(a4.ok() && ledger.markDispatched(a4->id).ok());
    CT_CHECK(ledger.recoverInterrupted().ok());
    // a1: completed, usage reported, priced.
    auto a1 = ledger.reserve(req("song-a", "melody", kA, 500));
    CT_CHECK(a1.ok() && ledger.markDispatched(a1->id).ok());
    CT_CHECK(ledger.settle(a1->id, Settlement{SettleOutcome::Completed, true, 70, 80, 300, ""}).ok());
    // a2: completed, usage reported, no price.
    auto a2 = ledger.reserve(req("song-a", "melody", kA, std::nullopt));
    CT_CHECK(a2.ok() && ledger.markDispatched(a2->id).ok());
    CT_CHECK(ledger.settle(a2->id, Settlement{SettleOutcome::Completed, true, 50, 60, std::nullopt, ""}).ok());
    // a3: sent, failed, no usage reported: charged at its (priced) reservation.
    auto a3 = ledger.reserve(req("song-a", "harmony", kB, 400));
    CT_CHECK(a3.ok() && ledger.markDispatched(a3->id).ok());
    CT_CHECK(ledger.settle(a3->id, Settlement{SettleOutcome::FailedSent, false, 0, 0, std::nullopt, "http.500"}).ok());
    // a5: cancelled before dispatch; a6: failed before sending. Both count nothing.
    auto a5 = ledger.reserve(req("song-a", "melody", kA, 100));
    CT_CHECK(a5.ok() && ledger.settle(a5->id, Settlement{SettleOutcome::Cancelled, false, 0, 0, std::nullopt, ""}).ok());
    auto a6 = ledger.reserve(req("song-a", "melody", kA, 100));
    CT_CHECK(a6.ok() && ledger.settle(a6->id, Settlement{SettleOutcome::FailedUnsent, false, 0, 0, std::nullopt, "consent"}).ok());
    // a7: still reserved (held), no price, another profile.
    auto a7 = ledger.reserve(req("song-a", "harmony", kB, std::nullopt, 300, 400));
    CT_CHECK(a7.ok());

    // ---- US1: rows equal the oracle ----
    const auto before = writes(store);
    auto view = costTokenView(store, "song-a");
    CT_CHECK(view.ok());
    CT_CHECK(writes(store) == before);  // read-only (FR-008, SC-004)
    const auto& v = view.value();
    CT_CHECK(v.budgetExists && v.currency == "USD" && v.attempts.size() == 7);
    std::int64_t nReq = 0, in = 0, out = 0, known = 0, heldReq = 0, heldIn = 0, heldOut = 0;
    int unknown = 0;
    for (const auto& r : v.attempts) {
        const Oracle o = oracle(r.record);
        CT_CHECK(r.charge.requests == o.requests && r.charge.inputTokens == o.in && r.charge.outputTokens == o.out);
        CT_CHECK(r.charge.costMicros == o.cost);
        CT_CHECK(r.tokenSource == (o.released ? TokenSource::None : o.reported ? TokenSource::Reported : TokenSource::ReservedEstimate));
        if (o.released) CT_CHECK(r.costSource == CostSource::None);
        else if (!o.cost) CT_CHECK(r.costSource == CostSource::Unknown);
        else CT_CHECK(r.costSource == (r.record.costMicros && o.reported ? CostSource::Estimate : CostSource::ReservedEstimate));
        CT_CHECK(r.open == (r.record.state == AttemptState::Reserved || r.record.state == AttemptState::Dispatched));
        nReq += o.requests;
        in += o.in;
        out += o.out;
        if (o.cost) known += *o.cost;
        else ++unknown;
        if (r.open) {
            heldReq += o.requests;
            heldIn += o.in;
            heldOut += o.out;
        }
    }
    CT_CHECK(nReq == 5 && unknown == 2);  // a1, a2, a3, a4, a7 count; a2 and a7 have no cost
    CT_CHECK(v.totals.requests == nReq && v.totals.inputTokens == in && v.totals.outputTokens == out);
    CT_CHECK(v.totals.knownCostMicros == known && v.totals.unknownCostAttempts == unknown);
    // Specific rows.
    auto row = [&](const ProviderAttemptId& id) -> const CostAttemptRow* {
        for (const auto& r : v.attempts)
            if (r.record.id == id) return &r;
        return nullptr;
    };
    CT_CHECK(row(a1->id)->tokenSource == TokenSource::Reported && row(a1->id)->charge.inputTokens == 70 && row(a1->id)->costSource == CostSource::Estimate);
    CT_CHECK(row(a2->id)->costSource == CostSource::Unknown);
    CT_CHECK(row(a3->id)->tokenSource == TokenSource::ReservedEstimate && row(a3->id)->costSource == CostSource::ReservedEstimate);
    CT_CHECK(row(a4->id)->record.state == AttemptState::Uncertain && row(a4->id)->tokenSource == TokenSource::ReservedEstimate);
    CT_CHECK(row(a5->id)->tokenSource == TokenSource::None && row(a6->id)->charge.requests == 0);
    CT_CHECK(row(a7->id)->open && row(a7->id)->costSource == CostSource::Unknown);

    // Unknown is never zero (SC-001).
    const std::string totals = totalsText(v);
    CT_CHECK(totals.find("(a lower bound: 1 attempt has an unknown cost); set aside") != std::string::npos &&
             totals.rfind("(a lower bound: 1 attempt has an unknown cost)") > totals.find("set aside"));  // MG-1314: a2 and a7, each in its group
    CT_CHECK(totals.find("by your prices") != std::string::npos && totals.find("USD") != std::string::npos);
    CT_CHECK(formatCostMicros(row(a2->id)->charge.costMicros, v.currency) == "unknown");

    // ---- US2: caps ----
    const auto* sReq = cap(v, "session", CapDimension::Requests);
    const auto* sIn = cap(v, "session", CapDimension::InputTokens);
    const auto* sOut = cap(v, "session", CapDimension::OutputTokens);
    const auto* sCost = cap(v, "session", CapDimension::Cost);
    CT_CHECK(sReq && sIn && sOut && sCost);
    CT_CHECK(sReq->limited && sReq->limit == 10 && sReq->held == heldReq && sReq->settled == nReq - heldReq && sReq->remaining == 10 - nReq);
    CT_CHECK(sIn->held == heldIn && sIn->remaining == std::max<std::int64_t>(0, 5000 - in));
    CT_CHECK(sOut->held == heldOut && sOut->remaining == std::max<std::int64_t>(0, 5000 - out));
    CT_CHECK(!sCost->limited && !sCost->remaining);
    const std::string reqText = capText(*sReq, v.currency);
    CT_CHECK(reqText.find("of 10") != std::string::npos && reqText.find(std::to_string(10 - nReq) + " left") != std::string::npos);
    const std::string costText = capText(*sCost, v.currency, unknown);
    CT_CHECK(costText.find("no limit") != std::string::npos && costText.find("unknown") != std::string::npos);
    CT_CHECK(costText.find(" 0 left") == std::string::npos);
    // Role budget "melody": a1, a2, a4 count (a5, a6 released).
    const auto* mReq = cap(v, "melody", CapDimension::Requests);
    CT_CHECK(mReq && mReq->limited && mReq->limit == 5 && mReq->remaining == 2 && mReq->held == 0);
    const auto* mIn = cap(v, "melody", CapDimension::InputTokens);
    CT_CHECK(mIn && !mIn->limited && !mIn->remaining && capText(*mIn, v.currency).find("no limit") != std::string::npos);
    CT_CHECK(!cap(v, "harmony", CapDimension::Requests));  // no role budget for harmony

    // Cost limit: remaining is exact (all charges known) and not an upper bound.
    BudgetLimitValues costLimits;
    costLimits.maxCostMicros = 10000;
    costLimits.currency = "EUR";
    CT_CHECK(ledger.openSession("song-b", costLimits).ok());
    auto b1 = ledger.reserve(req("song-b", "melody", kA, 3000));
    CT_CHECK(b1.ok() && ledger.markDispatched(b1->id).ok());
    CT_CHECK(ledger.settle(b1->id, Settlement{SettleOutcome::Completed, true, 10, 10, 2500, ""}).ok());
    {
        auto vb = costTokenView(store, "song-b");
        CT_CHECK(vb.ok());
        const auto* c = cap(vb.value(), "session", CapDimension::Cost);
        CT_CHECK(c && c->limited && c->settled == 2500 && c->remaining == 7500 && !c->upperBound);
        CT_CHECK(capText(*c, "EUR").find("0.0075 EUR") != std::string::npos);
        CT_CHECK(totalsText(vb.value()).find("lower bound") == std::string::npos);
    }

    // ---- US3: provider shares; a switch adds up ----
    {
        std::map<std::string, int> counts;
        for (const auto& s : v.shares) counts[s.providerProfile] = s.attempts;
        CT_CHECK(v.shares.size() == 2 && counts[kA] == 5 && counts[kB] == 2);
        CT_CHECK(std::is_sorted(v.shares.begin(), v.shares.end(), [](const ProviderShare& x, const ProviderShare& y) { return x.providerProfile < y.providerProfile; }));
        std::int64_t sum = 0;
        for (const auto& s : v.shares) sum += s.requests;
        CT_CHECK(sum == v.totals.requests);
    }
    auto c1 = ledger.reserve(req("song-a", "melody", kC, 200));
    CT_CHECK(c1.ok() && ledger.markDispatched(c1->id).ok());
    CT_CHECK(ledger.settle(c1->id, Settlement{SettleOutcome::Completed, true, 20, 30, 150, ""}).ok());
    {
        auto after = costTokenView(store, "song-a");
        CT_CHECK(after.ok());
        CT_CHECK(after->totals.requests == v.totals.requests + 1);
        CT_CHECK(cap(after.value(), "session", CapDimension::Requests)->remaining == *sReq->remaining - 1);
        CT_CHECK(after->shares.size() == 3);
    }

    // ---- US3: periods (audit, renewal, configured) and renewal keeps the old period ----
    {
        ProviderAuditRecord e;
        e.sessionLabel = "song-audit";
        e.role = "melody";
        e.providerProfile = kA;
        e.providerName = "mock";
        e.providerKind = "claude";
        e.mock = true;
        e.model = "m";
        e.schemaHash = e.requestHash = std::string(64, 'a');
        e.outcome = AuditOutcome::Failed;
        e.createdAt = utcNow();
        CT_CHECK(ProviderAuditLog(store).append(e).ok());
    }
    auto oldView = costTokenView(store, "song-a");
    CT_CHECK(oldView.ok());
    CT_CHECK(ledger.renewSession("song-a", "song-a-2", limits, Actor::user()).ok());
    auto periods = budgetPeriods(store, {"song-b", "song-configured"});
    CT_CHECK(periods.ok());
    std::map<std::string, BudgetPeriod> byLabel;
    for (const auto& p : periods.value()) byLabel[p.label] = p;
    CT_CHECK(byLabel.size() == 5);
    CT_CHECK(byLabel["song-a"].exists && byLabel["song-a"].source == "renewal");
    CT_CHECK(byLabel["song-a-2"].exists && byLabel["song-a-2"].source == "renewal");
    CT_CHECK(!byLabel["song-audit"].exists && byLabel["song-audit"].source == "audit");
    CT_CHECK(byLabel["song-b"].exists && byLabel["song-b"].source == "stored");  // MG-466: stored periods are listed without a label
    CT_CHECK(!byLabel["song-configured"].exists);
    {
        auto again = costTokenView(store, "song-a");
        CT_CHECK(again.ok() && again->totals.requests == oldView->totals.requests && again->attempts.size() == oldView->attempts.size());
        auto renewed = costTokenView(store, "song-a-2");
        CT_CHECK(renewed.ok() && renewed->budgetExists && renewed->attempts.empty() && renewed->totals.requests == 0);
        CT_CHECK(cap(renewed.value(), "melody", CapDimension::Requests) != nullptr);  // role budgets copied
    }

    // ---- FR-010: texts hold labels, ids, codes and numbers only ----
    for (const auto& c : v.caps) CT_CHECK(clean(capText(c, v.currency, unknown)));
    CT_CHECK(clean(totals));

    std::printf("cost_token_view_check: OK (attempts 7 vs oracle, unknown 2 never zero, caps session+role, switch adds up, periods 5)\n");
    return 0;
}
