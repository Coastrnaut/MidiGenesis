// MG-4842: the price rules that every cost record shares (stand-in provider, no network, 0 USD).
//   haiku   Claude Haiku 5.5: a cost up to 100,000 prompt tokens, none above; cached input counts; dated name; other models
//           unchanged; before a send such a request is refused with its reason, or goes with the person's approval.
//   served  an answer under the dated name of the chosen model costs 0.08 USD in the song's record, the session's counter, the
//           audit export and the cost review; a price of its own wins; another model without a price stays unknown.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/audit_cost.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace {
using namespace mg;
using namespace mg::ai;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
bool near(double a, double b) { return std::abs(a - b) < 1e-9; }

// Ruling 610: the long-prompt limit is part of the configured price row, as the person's table for Haiku 5.5 carries it.
PriceTable priced(const std::string& model, double in, double out, std::int64_t maxPromptTokens = 0) {
    PriceTable t;
    ModelPrice p;
    p.model = model;
    p.maxPromptTokens = maxPromptTokens;
    p.inputPerMTok = in;
    p.outputPerMTok = out;
    p.cacheWritePerMTok = in;
    p.cacheReadPerMTok = in;
    (void)t.set(p);
    return t;
}
TokenUsage use(std::int64_t in, std::int64_t out, std::int64_t write = 0, std::int64_t read = 0) {
    TokenUsage u;
    u.inputTokens = in;
    u.outputTokens = out;
    u.cacheCreationInputTokens = write;
    u.cacheReadInputTokens = read;
    u.reported = true;
    return u;
}

class Answers : public ModelProvider {
public:
    std::string served;
    TokenUsage used = use(10000, 2000);
    int sends = 0;
    std::string name() const override { return "stand-in"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override {
        ProviderCapabilities c;
        c.kind = ProviderKind::Claude;
        return c;
    }
    StructuredResponse send(const StructuredRequest&) override {
        ++sends;
        StructuredResponse r;
        r.ok = true;
        r.text = "ok";
        r.model = served;
        r.usage = used;
        r.isMock = true;
        return r;
    }
};
StructuredRequest request(const std::string& model, const std::string& text) {
    StructuredRequest r;
    r.model = model;
    r.maxTokens = 8192;
    r.content = SongContent::noSong();
    r.turns.push_back(ChatTurn{"user", text, {}, {}, {}});
    return r;
}

void haiku() {
    const std::string model = "claude-haiku-5-5", dated = model + "-20261001";
    const PriceTable t = priced(model, 0.1, 0.5, kHaikuPromptLimit);
    const CostEstimate at = estimateCost(use(100000, 1000), t, model);
    check(at.known && near(at.amount, 0.0105), "100,000 prompt tokens are priced as entered");
    for (const TokenUsage& u : {use(100001, 1000), use(1, 1000, 100000, 0), use(1, 1000, 0, 100000)}) {
        const CostEstimate c = estimateCost(u, t, model);
        check(!c.known && c.reason == kLongPromptReason, "100,001 prompt tokens, cached or not, have no known cost");
    }
    check(!estimateCost(use(100001, 1), priced(dated, 0.1, 0.5, kHaikuPromptLimit), dated).known, "the dated name's row has the same limit");
    for (const std::string other : {"claude-test-model", "claude-haiku-5-5-large"})
        check(estimateCost(use(100001, 1), priced(other, 0.1, 0.5), other).known, other + " has no such limit in its row");

    const std::string text(260000, 'a');  // about 130,000 tokens in the estimate
    for (const bool approved : {false, true}) {
        Answers p;
        p.served = model;
        BudgetedProvider b(p, {}, t);
        b.setUnpricedAdmission({true, approved});
        const auto r = b.send(request(model, text));
        check(p.sends == (approved ? 1 : 0), "a long request goes only with the person's approval");
        if (!approved)
            check(r.failure.code == kPriceMissingCode && r.failure.message.find("above 100,000 prompt tokens") != std::string::npos,
                  "the refusal gives the reason: " + r.failure.message);
    }

    // The estimate was below the limit and the answer's count is above it: never less is booked than the counts cost at the higher price
    // (five times the stored one), in the window's count and in the song's record; what was held stays when it is more.
    Answers longer;
    longer.served = model;
    longer.used = use(100001, 1);
    BudgetedProvider b(longer, {}, t);
    const StructuredRequest shorter = request(model, "hello");
    check(b.send(shorter).ok, "a short request goes");
    const CostEstimate held = preflightEstimate(shorter, t, model).cost, counted = b.ledger().attempts().back().cost;
    const double cost = 5 * (100001 * 0.1 + 1 * 0.5) / 1e6;
    check(held.known && held.amount < cost && counted.known && near(counted.amount, cost) && counted.reason.find(kLongPromptReason) != std::string::npos,
          "an unexpectedly long prompt is booked at the higher price: " + counted.reason);
    check(near(bookedCostOf(use(100000, 1000), t, model).amount, 0.0105) && !bookedCostOf(use(100001, 1), t, "claude-other").known, "nothing else changes");
    for (const bool dear : {false, true}) {  // dear: the output price makes the held amount the higher one
        const PriceTable prices = dear ? priced(model, 0.1, 50, kHaikuPromptLimit) : t;
        ws::MemoryWorkspaceStore store;
        check(ws::WorkspaceService::create(store, "costs").ok(), "workspace");
        ws::ProviderBudgetLedger ledger(store);
        check(ledger.openSession("s", {}).ok(), "session");
        ws::DirectBudgetPort port(store);
        ws::PersistentBudgetProvider song(longer, port, ws::BudgetBinding{"s", "melody", "prof_test", model}, prices);
        check(song.send(shorter).ok, "the stand-in answers");
        const auto rows = ledger.attempts("s");
        check(rows.ok() && rows->size() == 1, "one entry");
        if (!rows.ok() || rows->size() != 1) return;
        const auto booked = rows->front().costMicros;
        check(dear ? !booked : booked == static_cast<std::int64_t>(std::ceil(cost * 1e6 - 1e-6)), "the song's record holds the higher price");
    }
}

void served() {
    const std::string asked = "claude-test-5", dated = asked + "-20260115";
    const PriceTable t = priced(asked, 4, 20);
    struct Case {
        std::string served;
        PriceTable prices;
        double usd;  // < 0: unknown
        bool pricedAs;
    };
    PriceTable both = t;
    ModelPrice own;
    own.model = dated;
    own.inputPerMTok = 1.0;
    own.outputPerMTok = 5.0;
    (void)both.set(own);
    for (const Case& c : {Case{asked, t, 0.08, false}, Case{dated, t, 0.08, true}, Case{dated, both, 0.02, false}, Case{"claude-other-9", t, -1, false}}) {
        const std::string at = " (" + c.served + (c.usd == 0.02 ? ", own price)" : ")");
        // The song's record.
        ws::MemoryWorkspaceStore store;
        check(ws::WorkspaceService::create(store, "costs").ok(), "workspace");
        ws::ProviderBudgetLedger ledger(store);
        check(ledger.openSession("s", {}).ok(), "session");
        ws::DirectBudgetPort port(store);
        Answers p;
        p.served = c.served;
        ws::PersistentBudgetProvider song(p, port, ws::BudgetBinding{"s", "melody", "prof_test", asked}, c.prices);
        check(song.send(request(asked, "hello")).ok, "the stand-in answers");
        const auto rows = ledger.attempts("s");
        check(rows.ok() && rows->size() == 1, "one entry");
        if (!rows.ok() || rows->size() != 1) return;
        const auto cost = rows->front().costMicros;
        check(c.usd < 0 ? !cost.has_value() : cost.value_or(-1) == std::llround(c.usd * 1e6), "the song's record" + at);
        // The session's counter; for a clearly different model it keeps at least what was held (MG-4969).
        BudgetedProvider session(p, {}, c.prices);
        (void)session.send(request(asked, "hello"));
        const CostEstimate counted = session.ledger().attempts().back().cost;
        check(counted.known && (c.usd < 0 ? counted.amount >= 0.08 : near(counted.amount, c.usd)), "the session's counter" + at);
        // The exported audit and its cost review.
        SessionAudit a;
        a.appVersion = "test";
        AuditRecord r;
        r.seq = 1;
        r.provider = "stand-in";
        r.providerKind = "claude";
        r.providerClass = "claude_api";
        r.model = c.served;
        if (c.served != asked) r.requestedModel = asked;
        r.usage = use(10000, 2000);
        a.records.push_back(r);
        const AuditExport e = exportAudit(a, c.prices);
        const Json& line = e.calls.asArray().front();
        check(c.usd < 0 ? line["usd"].isNull() : line["usd"].isNumber() && near(line["usd"].asDouble(), c.usd), "the audit export" + at);
        check(c.pricedAs ? line["priced_as"].asString() == asked : !line.contains("priced_as"), "priced_as" + at);
        const AuditCostReview review = auditCostReview(a, c.prices, {});
        const auto& cell = review.calls.front().usd;
        check(c.usd < 0 ? !cell.has_value() : cell && near(*cell, c.usd), "the cost review" + at);
    }
}
}  // namespace

MG_TEST_MAIN_ARGS(mg4842_true_costs_check, int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    if (part == "haiku") haiku();
    else if (part == "served") served();
    else {
        std::printf("usage: mg4842_true_costs_check haiku|served\n");
        return 2;
    }
    if (failures) return 1;
    std::printf("mg4842_true_costs_check %s: OK\n", part.c_str());
    return 0;
}
