// MG-1375 (CAP-0089) spend guards, Qt-free, scripted mock providers and planted ledgers only: no network, no spend.
//   growth   (AC-1) the tool loop's input-growth multiple stops a loop before the send that would pass N x the first
//            turn's input (reported input plus cache tokens, or the request's estimate when not reported), before the
//            journal or the provider, with tool.input_growth_exceeded; off by default; the MG-1101 final turn and replayed
//            turns are counted too; a role configuration carries it (0 or 1..64). No single turn passes the limit here, so a
//            guard that looks at each turn alone sends all eight and fails "three sends".
//   overruns (AC-3) the estimate overrun report equals hand values for input and output apart; empty gives frequency
//            none; reading the ledger writes nothing. The mean of the input sizes (416) is not their median (200), so a report
//            that gives the mean fails.
// Usage: spend_guards_check growth|overruns. Prints "spend_guards_check: OK".
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/consent_policy.h"
#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/orchestration/role_configuration.h"
#include "midigenesis/workspace/estimate_overrun.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/store.h"

using namespace mg;

namespace {
int g_fail = 0;
#define EXPECT(cond, what)                                                                                  \
    do {                                                                                                    \
        if (!(cond)) {                                                                                      \
            std::printf("spend_guards_check: FAIL %s: %s (line %d)\n", #cond, std::string(what).c_str(), __LINE__); \
            ++g_fail;                                                                                       \
        }                                                                                                   \
    } while (0)

Json parse(const std::string& s) {
    auto j = Json::parse(s);
    return j ? j.value() : Json::object();
}

// Always asks for the tool again; reports the scripted input per turn (no entry or -1: usage not reported).
class Asking : public ai::ModelProvider {
public:
    explicit Asking(std::vector<long long> inputs) : inputs_(std::move(inputs)) {}
    std::string name() const override { return "asking-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        requests.push_back(req);
        ai::StructuredResponse r;
        r.ok = true;
        r.toolCalls = {{"toolu_" + std::to_string(requests.size()), "get_key", parse("{}")}};
        r.stopReason = ai::StopReason::ToolUse;
        r.stopReasonRaw = "tool_use";
        const std::size_t i = requests.size() - 1;
        const long long in = i < inputs_.size() ? inputs_[i] : -1;
        if (in >= 0) {
            r.usage.inputTokens = in;
            r.usage.outputTokens = 20;
            r.usage.reported = true;
        }
        return r;
    }
    std::vector<ai::StructuredRequest> requests;

private:
    std::vector<long long> inputs_;
};

std::vector<ai::ClientTool> tools() {
    ai::ClientTool key;
    key.definition = {"get_key", "Current key of the song", parse(R"({"type":"object","properties":{},"additionalProperties":false})"), true};
    key.handler = [](const Json&) { return ai::ToolOutcome{true, "C minor"}; };
    return {key};
}
ai::StructuredRequest base() {
    ai::StructuredRequest r;
    r.system = "You help with harmony.";
    r.turns = {{"user", "What key is the song in?"}};
    r.maxTokens = 256;
    return r;
}

void growth() {
    const std::vector<long long> grow = {1000, 1100, 1200, 1300, 1400, 1500, 1600, 1700};
    {  // multiple 4 (limit 4000): 1000 + 1100 + 1200 are sent; the fourth would add at least 1200 + 20 to 3300.
        Asking p(grow);
        ai::ToolLoopOptions o;
        o.maxIterations = 8;
        o.maxInputMultiple = 4;
        const auto r = ai::runToolLoop(p, base(), tools(), o);
        std::printf("growth x4: %d sends, sent %lld, failure %s: %s\n", r.providerCalls, static_cast<long long>(r.inputSentTokens), r.failure.code.c_str(), r.failure.message.c_str());
        EXPECT(!r.ok && r.failure.code == ai::kInputGrowthCode && r.failure.kind == ai::FailureKind::LimitExceeded && !r.failure.retryable,
               "stopped with the growth code: " + r.failure.code);
        EXPECT(r.providerCalls == 3 && p.requests.size() == 3, "three sends, then the stop");
        EXPECT(r.inputSentTokens == 3300, "the counted input is reported input");
        EXPECT(r.failure.message.find("input limit of 4000 tokens, 4 times the first request (used 3300, the next request about 12") != std::string::npos &&
                   r.failure.message.find("nothing more was sent") != std::string::npos,
               "the message names the limit: " + r.failure.message);
    }
    {  // off: byte-identical, the iteration limit ends it
        Asking p(grow);
        ai::ToolLoopOptions o;
        o.maxIterations = 8;
        const auto r = ai::runToolLoop(p, base(), tools(), o);
        EXPECT(r.failure.code == "tool.loop_limit" && r.providerCalls == 8 && r.inputSentTokens == 0, "off: the old route: " + r.failure.code);
    }
    {  // the next input is the last turn's report plus what was added, not the high estimate of a long request (about 20,000 here)
        Asking p({8000, 8100, 8200, 8300});
        auto long_ = base();
        long_.system = std::string(40000, 'x');
        ai::ToolLoopOptions o;
        o.maxInputMultiple = 3;
        const auto r = ai::runToolLoop(p, long_, tools(), o);
        EXPECT(r.providerCalls == 2 && r.failure.code == ai::kInputGrowthCode, "two sends within 24000: " + std::to_string(r.providerCalls));
    }
    {  // a turn replayed from a record counts as when it was sent, and is never refused
        struct Replay : ai::ToolLoopJournal {
            std::optional<ai::StructuredResponse> savedResponse(int iteration) override {
                if (iteration > 2) return std::nullopt;
                ai::StructuredResponse r;
                r.ok = true;
                r.toolCalls = {{"saved_" + std::to_string(iteration), "get_key", parse("{}")}};
                r.stopReason = ai::StopReason::ToolUse;
                r.stopReasonRaw = "tool_use";
                r.usage.inputTokens = 1000;
                r.usage.outputTokens = 20;
                r.usage.reported = true;
                return r;
            }
            std::optional<ai::ProviderFailure> beforeSend(int, const ai::StructuredRequest&) override { ++booked; return std::nullopt; }
            std::optional<ai::ProviderFailure> afterResponse(int, const ai::StructuredResponse&) override { return std::nullopt; }
            std::optional<ai::ToolOutcome> savedToolResult(int, const ai::ToolCall&) override { return std::nullopt; }
            std::optional<ai::ProviderFailure> beforeTool(int, const ai::ToolCall&) override { return std::nullopt; }
            std::optional<ai::ProviderFailure> afterTool(int, const ai::ToolCall&, const ai::ToolOutcome&) override { return std::nullopt; }
            int booked = 0;
        } journal;
        Asking p(grow);
        ai::ToolLoopOptions o;
        o.maxInputMultiple = 2;
        o.journal = &journal;
        const auto r = ai::runToolLoop(p, base(), tools(), o);
        EXPECT(r.replayedTurns == 2 && r.providerCalls == 0 && journal.booked == 0 && r.failure.code == ai::kInputGrowthCode,
               "the resumed loop goes on counting and books nothing");
    }
    {  // multiple 1: one request only
        Asking p(grow);
        ai::ToolLoopOptions o;
        o.maxInputMultiple = 1;
        const auto r = ai::runToolLoop(p, base(), tools(), o);
        EXPECT(r.providerCalls == 1 && r.failure.code == ai::kInputGrowthCode, "multiple 1 sends one request");
    }
    {  // usage not reported: each turn counts at its request's estimate
        Asking p({});
        ai::ToolLoopOptions o;
        o.maxInputMultiple = 2;
        const auto r = ai::runToolLoop(p, base(), tools(), o);
        const long long first = p.requests.empty() ? 0 : ai::estimateInputTokensUpperBound(p.requests[0]);
        EXPECT(first > 0 && r.inputSentTokens >= first && r.failure.code == ai::kInputGrowthCode, "unreported usage counts at the estimate");
        long long counted = 0;
        for (const auto& q : p.requests) counted += ai::estimateInputTokensUpperBound(q);
        EXPECT(r.inputSentTokens == counted, "the counted input equals the estimates of the sent requests");
    }
    {  // the MG-1101 final turn goes through the same check
        Asking p(grow);
        ai::ToolLoopOptions o;
        o.maxIterations = 2;
        o.finalTurnWithoutTools = true;
        o.maxInputMultiple = 3;
        const auto r = ai::runToolLoop(p, base(), tools(), o);
        EXPECT(r.providerCalls == 2 && r.finalTurn == ai::FinalTurn::Refused && r.finalTurnReason == ai::kInputGrowthCode,
               "the final turn is refused before the send: " + r.finalTurnReason);
    }
    {  // role configuration: absent key round-trips byte for byte; 65 is refused; the budget carries it
        orch::RoleConfiguration c = orch::defaultRoleConfiguration("arranger");
        const std::string text = orch::roleConfigurationToJson(c).dump();
        auto back = orch::roleConfigurationFromJson(parse(text));
        EXPECT(back.ok() && orch::roleConfigurationToJson(back.value()).dump() == text && text.find("maxLoopInputMultiple") == std::string::npos,
               "without the key: byte-identical");
        c.budget.maxLoopInputMultiple = 65;
        const ai::ProviderProfileRegistry registry;
        const auto pv = orch::previewRoleConfiguration(c, std::nullopt, registry, ai::ConsentPolicy{});
        bool refused = false;
        for (const auto& pr : pv.problems) refused = refused || pr.message.find("input limit of the role's tool loop") != std::string::npos;
        EXPECT(refused, "65 is refused: " + pv.text());
        c.budget.maxLoopInputMultiple = 4;
        const std::string withKey = orch::roleConfigurationToJson(c).dump();
        auto back4 = orch::roleConfigurationFromJson(parse(withKey));
        EXPECT(back4.ok() && back4->budget.maxLoopInputMultiple == 4 && orch::roleProviderBudget(back4.value()).maxLoopInputMultiple == 4,
               "the multiple is read back and carried to the provider budget");
        c.budget.maxLoopInputMultiple = 65;
        EXPECT(!orch::roleConfigurationFromJson(orch::roleConfigurationToJson(c)).ok(), "a stored value out of range is not read as a limit");
    }
}

ws::ProviderAttemptRecord row(ws::AttemptState st, bool dispatched, bool known, long long resIn, long long resOut, long long in, long long out) {
    ws::ProviderAttemptRecord a;
    a.state = st;
    a.dispatched = dispatched;
    a.reservedInputTokens = resIn;
    a.reservedOutputTokens = resOut;
    a.usageKnown = known;
    if (known) {
        a.inputTokens = in;
        a.outputTokens = out;
    }
    return a;
}

void overruns() {
    using S = ws::AttemptState;
    std::vector<ws::ProviderAttemptRecord> rows;
    // 10 comparable: input excesses 50, 200, 1000; output excesses 5 and 30; the rest at or under the estimate.
    rows.push_back(row(S::Completed, true, true, 1000, 500, 1050, 400));
    rows.push_back(row(S::Completed, true, true, 1000, 500, 1200, 505));
    rows.push_back(row(S::FailedSent, true, true, 1000, 500, 2000, 530));
    for (int i = 0; i < 7; ++i) rows.push_back(row(S::Completed, true, true, 1000, 500, 900, 500));
    // not comparable: open, uncertain, refused before sending, settled without usage
    rows.push_back(row(S::Reserved, false, false, 1000, 500, 0, 0));
    rows.push_back(row(S::Uncertain, true, false, 1000, 500, 0, 0));
    rows.push_back(row(S::FailedUnsent, false, false, 1000, 500, 0, 0));
    rows.push_back(row(S::Completed, true, false, 1000, 500, 0, 0));
    const ws::OverrunReport r = ws::estimateOverruns(rows);
    EXPECT(r.input.comparable == 10 && r.output.comparable == 10 && r.notComparable == 4, "10 comparable, 4 not");
    EXPECT(r.input.overruns == 3 && (r.input.sizes == std::vector<std::int64_t>{50, 200, 1000}), "input sizes 50, 200, 1000");
    EXPECT(r.input.largest == 1000 && r.input.median == 200 && r.input.p95 == 1000, "input largest 1000, median 200, p95 1000");
    EXPECT(r.output.overruns == 2 && (r.output.sizes == std::vector<std::int64_t>{5, 30}) && r.output.median == 5 && r.output.p95 == 30,
           "output sizes 5, 30: median 5, p95 30");
    const Json j = ws::overrunReportJson(r);
    EXPECT(j["schema"].asString() == "mg.budget.overruns/1" && j["input"]["frequency"]["percent"].asDouble() == 30.0, "JSON frequency 30%: " + j.dump());
    EXPECT(ws::estimateOverruns({row(S::Completed, true, true, 1000, 500, 1050, 1), row(S::Completed, true, true, 1000, 500, 1200, 1)}).input.median == 50,
           "with two sizes the median is the lower one");
    auto kept = row(S::Completed, true, true, 1000, 500, 1250, 1);
    kept.retainedContextTokens = 200;
    EXPECT(ws::estimateOverruns({kept}).input.sizes == std::vector<std::int64_t>{50}, "retained context belongs to what was reserved");
    // MG-4017: the words of one call and of the period, as the studio window shows them.
    const auto words = [](const ws::ProviderAttemptRecord& a) { return ws::callEstimateText(ws::callEstimate(a)); };
    EXPECT(words(rows[0]) == "input: 1050 instead of 1000 tokens (50 more, 5%)", "input over: " + words(rows[0]));
    EXPECT(words(rows[2]) == "input: 2000 instead of 1000 tokens (1000 more, 100%); output: 530 instead of 500 tokens (30 more, 6%)", "both over: " + words(rows[2]));
    EXPECT(words(rows[3]) == "no", "within the estimate: " + words(rows[3]));
    for (std::size_t i = 10; i < rows.size(); ++i) EXPECT(words(rows[i]) == "not known", "not comparable: " + words(rows[i]));
    EXPECT(words(kept) == "input: 1250 instead of 1200 tokens (50 more, 4%)", "kept context belongs to the estimate: " + words(kept));
    EXPECT(words(row(S::Completed, true, true, 0, 500, 7, 1)) == "input: 7 instead of 0 tokens (7 more)", "no percentage of nothing");
    EXPECT(ws::overrunText(r) == "Input was higher than estimated in 3 of 10 calls: at most 1000 tokens more, half of them at most 200, 95% of them at most 1000. "
                                 "Output was higher than estimated in 2 of 10 calls: at most 30 tokens more, half of them at most 5, 95% of them at most 30. "
                                 "4 calls can't be compared: they are still open, were never sent, or their tokens were not reported.",
           "the period: " + ws::overrunText(r));
    EXPECT(ws::overrunText(ws::estimateOverruns({kept, row(S::Completed, true, true, 1000, 500, 900, 1)})) ==
               "Input was higher than estimated in 1 of 2 calls, by 50 tokens. Output was higher than estimated in 0 of 2 calls.",
           "one call over, none left out");
    EXPECT(ws::overrunText(ws::OverrunReport{}) == "No call of this period can be compared with its estimate.", "an empty period gives no percentage");
    // Empty: frequency none.
    const Json e = ws::overrunReportJson(ws::estimateOverruns(std::vector<ws::ProviderAttemptRecord>{}));
    EXPECT(e["input"]["frequency"]["percent"].isNull() && e["input"]["median"].isNull() && e["output"]["comparable"].asInt() == 0, "empty: none");
    // From the ledger: reads only; an unknown session is refused.
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    ws::ProviderBudgetLedger ledger(store, ids);
    ws::BudgetLimitValues limits;
    limits.maxRequests = 10;
    EXPECT(ledger.openSession("song", limits).ok(), "open session");
    ws::ReservationRequest q;
    q.sessionLabel = "song";
    q.role = "melody";
    q.providerProfile = "pp_00112233aabbccdd";
    q.model = "mock-model";
    q.inputTokens = 100;
    q.outputTokens = 200;
    auto a = ledger.reserve(q);
    EXPECT(a.ok() && ledger.markDispatched(a->id).ok(), "reserve");
    if (a.ok()) EXPECT(ledger.settle(a->id, ws::Settlement{ws::SettleOutcome::Completed, true, 150, 180, std::nullopt, ""}).ok(), "settle");
    const std::string before = [&] {
        std::string s;
        for (const auto& x : ledger.attempts("song").value()) s += x.id.str() + std::to_string(static_cast<int>(x.state)) + std::to_string(x.updatedAt.ms);
        return s;
    }();
    auto lr = ws::estimateOverruns(ledger, "song");
    EXPECT(lr.ok() && lr->input.overruns == 1 && lr->input.sizes == std::vector<std::int64_t>{50} && lr->output.overruns == 0, "ledger report");
    std::string after;
    for (const auto& x : ledger.attempts("song").value()) after += x.id.str() + std::to_string(static_cast<int>(x.state)) + std::to_string(x.updatedAt.ms);
    EXPECT(before == after, "reading leaves the rows as they were");
    auto none = ws::estimateOverruns(ledger, "nosuch");
    EXPECT(!none.ok() && none.error().code == "ws.budget.no_session", "unknown session refused");
}

}  // namespace

MG_TEST_MAIN_ARGS(spend_guards_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "growth") growth();
    else if (which == "overruns") overruns();
    else {
        std::printf("usage: spend_guards_check growth|overruns\n");
        return 2;
    }
    if (g_fail) {
        std::printf("spend_guards_check: %d failure(s)\n", g_fail);
        return 1;
    }
    std::printf("spend_guards_check: OK\n");
    return 0;
}
