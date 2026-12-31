// MG-1314 backlog.cap_0028.ac01_show_billed_spend_apart_booked_reser (mg_core only, memory store, scripted ledger rows;
// nothing is sent). The musician's spend displays show what was billed from reported usage apart from what is only booked
// at its worst-case reservation: the spend split of the ledger, the cost view's totals text and the AI activity cost each
// equal an independent sum over the planted rows (an oracle written here without the ledger's helpers); every attempt is
// in exactly one of billed, booked or released; unknown costs mark only their own group a lower bound; the combined figure
// appears only as "together" beside the two amounts; reading writes nothing. A planted display with one combined spent
// figure is rejected by the same separation check.
// Usage: spend_split_check. Prints "spend_split_check: OK".
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/orchestration/ai_activity.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/cost_token_view.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/spend_split.h"

using namespace mg;
using namespace mg::ws;

namespace {

int g_failures = 0;
#define SS_CHECK(x, what)                                                                       \
    do {                                                                                        \
        if (!(x)) {                                                                             \
            ++g_failures;                                                                       \
            std::printf("spend_split_check: FAIL %s: %s (line %d)\n", #x, std::string(what).c_str(), __LINE__); \
        }                                                                                       \
    } while (0)

struct StepClock {
    std::int64_t ms = 1700000000000;
    UtcTime operator()() {
        ms += 1000;
        return UtcTime{ms};
    }
};

constexpr const char* kProfile = "pp_00112233aabbccdd";

ReservationRequest req(const std::string& label, std::optional<std::int64_t> cost) {
    ReservationRequest r;
    r.sessionLabel = label;
    r.role = "melody";
    r.providerProfile = kProfile;
    r.model = "mock-model";
    r.inputTokens = 100;
    r.outputTokens = 200;
    r.costMicros = cost;
    return r;
}

// Independent oracle, written from the spec's table (data-model.md ChargeBasis) without the ledger's helpers.
struct Group {
    int attempts = 0;
    std::int64_t known = 0;
    int unknown = 0;
};
struct Expected {
    Group billed, booked;
    int released = 0;
};
Expected oracle(const std::vector<ProviderAttemptRecord>& rows) {
    Expected e;
    for (const auto& a : rows) {
        if (a.state == AttemptState::FailedUnsent || (a.state == AttemptState::Cancelled && !a.dispatched)) {
            ++e.released;
            continue;
        }
        const bool held = a.state == AttemptState::Reserved || a.state == AttemptState::Dispatched || a.state == AttemptState::Uncertain ||
                          a.state == AttemptState::Cancelled;
        std::optional<std::int64_t> cost;
        bool billed = false;
        if (held) {
            cost = a.reservedCostMicros;
        } else if (!a.usageKnown) {
            cost = a.costMicros ? a.costMicros : a.reservedCostMicros;  // booked; the amount is the ledger's charge (MG-485)
        } else if (a.costMicros) {
            billed = true;
            cost = a.costMicros;
        } else if (a.reservedCostMicros) {
            cost = a.reservedCostMicros;
        } else {
            billed = a.usageKnown;
        }
        Group& g = billed ? e.billed : e.booked;
        ++g.attempts;
        if (cost) g.known += *cost;
        else ++g.unknown;
    }
    return e;
}

bool has(const std::string& s, const std::string& w) { return s.find(w) != std::string::npos; }

// The acceptance check on a shown text: the billed and the booked amounts each stand with their words and their attempt
// counts, and the sum, when shown, is only "together" beside them.
std::string separationDefect(const std::string& text, const Expected& e, const std::string& currency) {
    const auto n = [](int k) { return std::to_string(k) + (k == 1 ? " request" : " requests"); };
    const std::string billed = "answered: about " + formatCostMicros(e.billed.known, currency) + " by your prices (" + n(e.billed.attempts) + ")";
    const std::string booked = "set aside for requests without a known cost: up to " + formatCostMicros(e.booked.known, currency) + " (" + n(e.booked.attempts) + ")";
    if (!has(text, billed)) return "no '" + billed + "' in: " + text;
    if (!has(text, booked)) return "no '" + booked + "' in: " + text;
    if (has(text, "; cost ")) return "a combined spent figure stands alone: " + text;
    return "";
}

std::vector<ProviderAttemptRecord> rowsOf(WorkspaceStore& store, const std::string& label) {
    auto rd = std::move(store.read()).take();
    auto sb = rd->sessionBudget(label).value();
    if (!sb) return {};
    return rd->providerAttempts(sb->id).value();
}

std::size_t writes(WorkspaceStore& store) { return store.read().value()->events(100000).value().size(); }

}  // namespace

MG_TEST_MAIN(spend_split_check) {
    MemoryWorkspaceStore store;
    IdGenerator ids;
    auto song = WorkspaceService::create(store, "spend", ids).take();
    orch::SessionService sessions(store, ids, StepClock{});
    ProviderBudgetLedger ledger(store, ids);
    BudgetLimitValues limits;
    limits.maxRequests = 50;
    limits.currency = "USD";
    SS_CHECK(ledger.openSession("song", limits).ok(), "open session");

    // US1 scenario 1: two completed with reported cost 0.30 and 0.20 USD, one open reservation of 1.00 USD.
    for (std::int64_t c : {300000, 200000}) {
        auto a = ledger.reserve(req("song", 900000));
        SS_CHECK(a.ok() && ledger.markDispatched(a->id).ok(), "reserve completed");
        SS_CHECK(ledger.settle(a->id, Settlement{SettleOutcome::Completed, true, 70, 80, c, ""}).ok(), "settle completed");
    }
    auto open = ledger.reserve(req("song", 1000000));
    SS_CHECK(open.ok(), "open reservation");
    {
        const auto rows = rowsOf(store, "song");
        const SpendSplit s = spendSplit(rows);
        SS_CHECK(s.billed.attempts == 2 && s.billed.knownCostMicros == 500000, "billed 0.50 USD in 2 attempts");
        SS_CHECK(s.booked.attempts == 1 && s.booked.knownCostMicros == 1000000, "booked 1.00 USD in 1 attempt");
    }
    SS_CHECK(ledger.settle(open->id, Settlement{SettleOutcome::Cancelled, false, 0, 0, std::nullopt, ""}).ok(), "cancel the open reservation before dispatch (released)");
    // US1 scenario 2: an uncertain attempt at 0.80 USD and a completed attempt without reported usage at 0.40 USD.
    auto unc = ledger.reserve(req("song", 800000));
    SS_CHECK(unc.ok() && ledger.markDispatched(unc->id).ok(), "uncertain reserve");
    SS_CHECK(ledger.recoverInterrupted().ok(), "uncertain after restart");
    auto nousage = ledger.reserve(req("song", 400000));
    SS_CHECK(nousage.ok() && ledger.markDispatched(nousage->id).ok(), "no usage reserve");
    SS_CHECK(ledger.settle(nousage->id, Settlement{SettleOutcome::Completed, false, 0, 0, std::nullopt, ""}).ok(), "settle without usage");
    // Edge cases: failed before sending (released); cancelled after sending (booked); failed after sending with reported
    // usage (billed); reported tokens with no reported cost while a reservation cost exists (booked).
    auto unsent = ledger.reserve(req("song", 100000));
    SS_CHECK(unsent.ok() && ledger.settle(unsent->id, Settlement{SettleOutcome::FailedUnsent, false, 0, 0, std::nullopt, "net.refused"}).ok(), "unsent");
    auto cancelSent = ledger.reserve(req("song", 250000));
    SS_CHECK(cancelSent.ok() && ledger.markDispatched(cancelSent->id).ok() && ledger.settle(cancelSent->id, Settlement{SettleOutcome::Cancelled, false, 0, 0, std::nullopt, ""}).ok(), "cancel after send");
    auto failSent = ledger.reserve(req("song", 600000));
    SS_CHECK(failSent.ok() && ledger.markDispatched(failSent->id).ok(), "fail sent reserve");
    SS_CHECK(ledger.settle(failSent->id, Settlement{SettleOutcome::FailedSent, true, 10, 20, 50000, "http.500"}).ok(), "fail sent with usage");
    auto tokensOnly = ledger.reserve(req("song", 700000));
    SS_CHECK(tokensOnly.ok() && ledger.markDispatched(tokensOnly->id).ok(), "tokens only reserve");
    SS_CHECK(ledger.settle(tokensOnly->id, Settlement{SettleOutcome::Completed, true, 10, 20, std::nullopt, ""}).ok(), "tokens, no cost");
    // US2: reported tokens with no price and no reservation cost (billed, unknown); an open reservation of unknown cost.
    auto noPrice = ledger.reserve(req("song", std::nullopt));
    SS_CHECK(noPrice.ok() && ledger.markDispatched(noPrice->id).ok(), "no price reserve");
    SS_CHECK(ledger.settle(noPrice->id, Settlement{SettleOutcome::Completed, true, 10, 20, std::nullopt, ""}).ok(), "no price settle");

    const auto rows = rowsOf(store, "song");
    const Expected e = oracle(rows);
    const SpendSplit s = spendSplit(rows);
    const BudgetUsage u = sumUsage(rows);
    // FR-001..FR-003: one group each, equal to the oracle, adding up to the combined figures.
    SS_CHECK(s.billed.attempts == e.billed.attempts && s.billed.knownCostMicros == e.billed.known && s.billed.unknownCostAttempts == e.billed.unknown,
             "billed equals the oracle");
    SS_CHECK(s.booked.attempts == e.booked.attempts && s.booked.knownCostMicros == e.booked.known && s.booked.unknownCostAttempts == e.booked.unknown,
             "booked equals the oracle");
    SS_CHECK(s.released == e.released, "released equals the oracle");
    SS_CHECK(s.billed.attempts + s.booked.attempts + s.released == static_cast<int>(rows.size()), "every attempt in exactly one group");
    SS_CHECK(s.billed.knownCostMicros + s.booked.knownCostMicros == u.knownCostMicros, "billed + booked == combined known cost");
    SS_CHECK(s.billed.unknownCostAttempts + s.booked.unknownCostAttempts == u.unknownCostAttempts, "unknown counts add up");
    // The planted numbers: billed 0.30 + 0.20 + 0.05 (+1 unknown); booked 0.80 + 0.40 + 0.25 + 0.70.
    SS_CHECK(e.billed.known == 550000 && e.billed.attempts == 4 && e.billed.unknown == 1, "planted billed sum");
    SS_CHECK(e.booked.known == 2150000 && e.booked.attempts == 4 && e.booked.unknown == 0, "planted booked sum");
    SS_CHECK(e.released == 2, "planted released");

    // FR-004: the cost view's totals text, and the planted combined-only text is rejected.
    const std::size_t before = writes(store);
    auto v = costTokenView(store, "song");
    SS_CHECK(v.ok(), "cost view");
    if (v.ok()) {
        const std::string t = totalsText(v.value());
        std::printf("totals: %s\n", t.c_str());
        const std::string defect = separationDefect(t, e, "USD");
        SS_CHECK(defect.empty(), defect);
        SS_CHECK(has(t, "together " + formatCostMicros(u.knownCostMicros, "USD") + " for this song in this budget period"), "the sum: " + t);
        SS_CHECK(has(totalsText(v.value(), true), " for this song since this window opened") && !has(t, "since this window opened"),
                 "the window's own period is named as such, another one isn't");
        SS_CHECK(has(t, "answered: about 0.55 USD by your prices (4 requests) (a lower bound: 1 attempt has an unknown cost)"),
                 "billed is a lower bound: " + t);
        SS_CHECK(!has(t, "up to 2.15 USD (4 requests) (a lower bound"), "booked is not a lower bound: " + t);
        SS_CHECK(has(t, "The provider's bill is not known here."), "the bill note stays");
        const std::string planted = std::to_string(u.attempts) + " recorded attempts; cost " + formatCostMicros(u.knownCostMicros, "USD") +
                                    " estimate from your prices. The provider's bill is not known here.";
        SS_CHECK(!separationDefect(planted, e, "USD").empty(), "planted: one combined spent figure is rejected");
        SS_CHECK(v.value().split.billed.knownCostMicros == e.billed.known && v.value().split.booked.knownCostMicros == e.booked.known,
                 "the view's split equals the oracle");
    }
    // FR-006: the AI activity cost carries both amounts and counts beside its combined figure.
    auto act = orch::buildAiActivity(song, sessions, {"song"});
    SS_CHECK(act.ok() && act->cost, "activity cost");
    if (act.ok() && act->cost) {
        const auto& c = *act->cost;
        SS_CHECK(c.billedAttempts == e.billed.attempts && c.billedCostMicros == e.billed.known && c.billedUnknown == e.billed.unknown,
                 "activity billed equals the oracle");
        SS_CHECK(c.bookedAttempts == e.booked.attempts && c.bookedCostMicros == e.booked.known && c.bookedUnknown == e.booked.unknown,
                 "activity booked equals the oracle");
        SS_CHECK(c.knownCostMicros == u.knownCostMicros, "activity combined figure unchanged");
        const std::string defect = separationDefect(c.text(), e, "USD");
        SS_CHECK(defect.empty(), "activity text: " + defect);
    }
    // FR-007: reading the displays wrote nothing.
    SS_CHECK(writes(store) == before && rowsOf(store, "song").size() == rows.size(), "reading writes nothing");

    // US2 scenario 2 and the empty session: an open reservation of unknown cost marks only booked; no attempts, no note.
    {
        SS_CHECK(ledger.openSession("other", limits).ok(), "open other");
        auto vo = costTokenView(store, "other");
        SS_CHECK(vo.ok() && !has(totalsText(vo.value()), "lower bound") &&
                     has(totalsText(vo.value()), "answered: about 0.00 USD by your prices (0 requests); set aside for requests without a known cost: up to 0.00 USD (0 requests)"),
                 "empty session: zero and zero, no lower bound");
        auto unknownOpen = ledger.reserve(req("other", std::nullopt));
        SS_CHECK(unknownOpen.ok(), "unknown open reservation");
        auto vu = costTokenView(store, "other");
        SS_CHECK(vu.ok(), "view other");
        if (vu.ok()) {
            const std::string t = totalsText(vu.value());
            SS_CHECK(has(t, "up to 0.00 USD (1 request) (a lower bound: 1 attempt has an unknown cost)") &&
                         !has(t, "by your prices (0 requests) (a lower bound"),
                     "only booked is a lower bound: " + t);
        }
    }
    // Requests to a local or compatible model server without a price are named apart and are no gap in the amounts; with a price
    // they count like any other.
    {
        SS_CHECK(ledger.openSession("local", limits).ok(), "open local");
        const auto ask = [&](std::optional<std::int64_t> cost, bool answered) {
            ReservationRequest r = req("local", cost);
            r.providerProfile = "local-compatible:pp_44556677aabbccdd";
            auto a = ledger.reserve(r);
            SS_CHECK(a.ok() && ledger.markDispatched(a->id).ok(), "local reserve");
            if (answered) SS_CHECK(ledger.settle(a->id, Settlement{SettleOutcome::Completed, true, 10, 20, cost, ""}).ok(), "local settle");
        };
        ask(std::nullopt, true);
        ask(std::nullopt, false);
        ask(120000, true);
        auto vl = costTokenView(store, "local");
        SS_CHECK(vl.ok(), "view local");
        const std::string t = vl.ok() ? totalsText(vl.value()) : std::string();
        SS_CHECK(has(t, "answered: about 0.12 USD by your prices (1 request); set aside for requests without a known cost: up to 0.00 USD (0 requests); "
                        "2 requests to a local or compatible model server with no price set; together 0.12 USD"),
                 "local requests without a price are named apart: " + t);
        SS_CHECK(!has(t, "lower bound"), "and are no gap: " + t);
    }
    // Edge (data-model.md ChargeBasis "completed / failed_sent, usage not known: booked"): a settled row with a cost but no
    // reported usage. The ledger never writes one (settle keeps a cost only with reported usage); a row that holds one (an
    // older store) is booked, never billed, at the ledger's own charge, so billed + booked still equals the combined figure.
    {
        SS_CHECK(ledger.openSession("edge", limits).ok(), "open edge");
        auto a = ledger.reserve(req("edge", 400000));
        SS_CHECK(a.ok() && ledger.markDispatched(a->id).ok(), "edge reserve");
        auto settled = a.ok() ? ledger.settle(a->id, Settlement{SettleOutcome::Completed, false, 0, 0, 90000, ""})
                              : Result<ProviderAttemptRecord>::fail("edge", "no reservation");
        SS_CHECK(settled.ok() && !settled->costMicros && !settled->usageKnown, "the ledger keeps no cost without reported usage");
        if (settled.ok()) {
            ProviderAttemptRecord row = settled.value();
            row.costMicros = 90000;  // as a row of an older store might hold it
            SS_CHECK(chargeBasis(row) == ChargeBasis::Booked, "a settled row with a cost but no reported usage is booked");
            const SpendSplit es = spendSplit({row});
            const BudgetUsage eu = sumUsage({row});
            const Expected ee = oracle({row});
            SS_CHECK(es.billed.attempts == 0 && es.booked.attempts == 1 && ee.booked.attempts == 1, "booked, not billed");
            SS_CHECK(es.booked.knownCostMicros == ee.booked.known && es.billed.knownCostMicros + es.booked.knownCostMicros == eu.knownCostMicros,
                     "the booked amount is the ledger's charge; billed + booked == combined");
        }
    }
    if (g_failures) {
        std::printf("spend_split_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("spend_split_check: OK\n");
    return 0;
}
