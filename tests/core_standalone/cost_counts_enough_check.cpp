// MG-5240: what is booked when a request that left the computer gives no complete usage. The table of
// specs/5240-mg-5240-limits-count-enough/contracts/cost-decision.md, written here by hand, runs through the window limit, the limit of
// a song's AI verbs, the limit of a key and the request's cost record. Only stand-ins in this process answer; nothing is contacted.
//   cost_counts_enough_check endings   core.mg5240_endings   one decision for every ending (FR-001, FR-002, rulings 457 and 458)
//   cost_counts_enough_check limits    core.mg5240_limits    what the next request may do after it (SC-002, FR-011), and what is booked
//                                                            when only one count can be read (FR-004)
//   cost_counts_enough_check estimate  core.mg5240_estimate  the estimate of a request that sends thinking back (FR-007 to FR-009)
//   cost_counts_enough_check other_model  core.mg5268_other_model  MG-5268: another model answered, without a full usage. The table of
//                                                            specs/5268-mg-5268-unusable-answer-higher-price/contracts/worst-case.md
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

#include "../ai/budget/budget_mock.h"
#include "batch_send_cases.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/budget_journal.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/ai/outcome_tally.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/ai/spend_record.h"
#include "midigenesis/ai/stream.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::r6budget;
namespace fs = std::filesystem;
using K = ai::FailureKind;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::printf("cost_counts_enough_check: FAIL %s\n", what.c_str());
}
void same(std::int64_t got, std::int64_t expected, const std::string& what) {
    check(got == expected, what + ": booked " + std::to_string(got) + ", expected " + std::to_string(expected));
}

// Stands in for a real connection (a mock's cost record would be 0), still in this process.
class Answers : public ai::ModelProvider {
public:
    explicit Answers(std::vector<ai::StructuredResponse> script) : script_(std::move(script)) {}
    std::string name() const override { return "stand-in"; }
    bool isMock() const override { return false; }
    ai::ProviderCapabilities capabilities() const override { return caps(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        seen.push_back(req);
        const std::size_t at = std::min(seen.size(), script_.size()) - 1;  // the last answer repeats
        ai::StructuredResponse r = script_[at];
        r.isMock = false;
        return r;
    }
    std::vector<ai::StructuredRequest> seen;

private:
    std::vector<ai::StructuredResponse> script_;
};

std::int64_t micros(double usd) { return static_cast<std::int64_t>(std::ceil(usd * 1e6 - 1e-6)); }
std::int64_t worstOf(const ai::StructuredRequest& q) { return micros(ai::preflightEstimate(q, prices(), "mock-model").cost.amount); }

// ---------------- what each place books for one answer ----------------
struct Window {
    std::int64_t cost = 0, input = 0, output = 0;
    std::string reason;
    std::optional<ai::SpendRecord> record;  // the request's cost record
};
// `paid`: as the studio sets up a paid address, whose answers name their model.
Window windowBooks(const ai::StructuredResponse& answer, const ai::StructuredRequest& q = request("critic", 1000), bool paid = false, const ai::PriceTable& table = prices()) {
    Answers inner({answer});
    ai::BudgetLimits l;
    l.maxRateLimitRetries = 0;
    FakeClock clock;
    ai::BudgetedProvider b(inner, l, table, {}, &clock);
    b.expectNamedModel(paid);
    Window w;
    b.setSpendRecorder([&](const ai::SpendObservation& o) {
        auto r = ai::makeSpendRecord(o, {});
        if (r.ok()) w.record = std::move(r).take();
        return okStatus();
    });
    (void)b.send(q);
    const auto t = b.ledger().totals();
    w.cost = micros(t.knownCost);
    w.input = t.inputTokens;
    w.output = t.outputTokens;
    w.reason = b.ledger().attempts().back().cost.reason;
    return w;
}

// The song's own cost record, in memory.
struct Song {
    std::int64_t cost = 0, held = 0, reservedInput = 0, input = 0, output = 0;
};
Song songBooks(const ai::StructuredResponse& answer, const ai::StructuredRequest& q = request("critic", 1000), const ai::PriceTable& table = prices()) {
    Song out;
    ws::MemoryWorkspaceStore store;
    if (!ws::WorkspaceService::create(store, "counts").ok()) {
        check(false, "an in-memory song");
        return out;
    }
    ws::ProviderBudgetLedger ledger(store);
    check(ledger.openSession("s", ws::BudgetLimitValues{}).ok(), "a cost record for the song");
    ws::DirectBudgetPort port(store);
    Answers inner({answer});
    ws::PersistentBudgetProvider p(inner, port, ws::BudgetBinding{"s", "critic", "prof_test", ""}, table);
    (void)p.send(q);
    out.held = p.reservationFor(q).costMicros.value_or(-1);
    out.reservedInput = p.reservationFor(q).inputTokens;
    const auto u = ledger.usage("s");
    check(u.ok(), "the song's cost record reads back");
    if (u.ok()) {
        out.cost = u->knownCostMicros;
        out.input = u->inputTokens;
        out.output = u->outputTokens;
    }
    return out;
}

std::int64_t keyBooks(const ai::StructuredResponse& answer, const ai::StructuredRequest& q = request("critic", 1000)) {
    ai::KeyRingLedger l;
    (void)ai::addKey(l, "k1");
    l.find("k1")->terms = ai::KeyTerms{"2026-11-01", "test fixture terms", "2026-12-18T00:00:00.000Z"};
    ai::KeyRingSession session(std::move(l), [](const ai::KeyRingLedger&) { return okStatus(); }, [](const ai::RolloverRecord&) { return okStatus(); },
                               [](const ai::KeyRingNotice&) {}, [] { return std::string("2026-12-06T00:00:00.000Z"); });
    Answers inner({answer});
    ai::KeyRolloverProvider p(inner, session, prices());
    (void)p.send(q);
    const auto after = session.snapshot();
    return after.find("k1")->spentMicros + after.find("k1")->reservedMicros;
}

struct Verb {
    std::int64_t booked = 0, worst = 0;
};
Verb verbBooks(const ai::StructuredResponse& answer, const ai::PriceTable& table = prices()) {
    const fs::path d = fs::temp_directory_path() / "mg_cost_counts_enough";
    std::error_code ec;
    fs::remove_all(d, ec);
    fs::create_directories(d, ec);
    ai::apiroute::Options o;
    o.model = "mock-model";
    o.keyLabel = "studio";
    o.capMicros = 5'000'000;
    o.maxOutputTokens = 1000;
    o.folder = d;
    o.prices = table;
    auto route = ai::apiroute::ApiVerbRoute::create(std::make_shared<Answers>(std::vector{answer}), o);
    Verb v;
    if (!route.ok()) {
        check(false, "the verb route: " + route.error().message);
        return v;
    }
    auto& r = *route.value();
    check(r.grantConsent("song").ok(), "consent for the verb route");
    v.worst = r.preview("Write a bar.").value().worstMicros;
    check(r.send("song", "Write a bar.", ai::SongContent::noSong()).providerCalled, "the verb is sent");
    const auto j = ai::BudgetJournal::readTotalsNoWrite(d / "projects" / ai::apiroute::projectKey("song") / "budget-journal.jsonl");
    check(j.ok(), "the verb's cost record reads back");
    if (j.ok()) v.booked = j.value().pots.at(ai::apiroute::kPot).settled + j.value().pots.at(ai::apiroute::kPot).held;
    fs::remove_all(d, ec);
    return v;
}

ai::StructuredResponse failed(ai::ProviderFailure f) {
    ai::StructuredResponse r;
    r.usage = f.usage;
    r.failure = std::move(f);
    return r;
}
// As the client for Claude's own address gives it: every 400 from there is known to be free (docs quoted in research.md R1).
ai::ProviderFailure fromClaude(int status, K kind, const std::string& type = "error") {
    auto f = ai::makeFailure(kind, "claude." + type, "HTTP " + std::to_string(status), status);
    f.knownFree = status == 400;
    return f;
}
ai::ProviderFailure fromCompatible(int status, const std::string& message = "no", const std::string& code = "", const std::string& type = "") {
    return ai::classifyHttpError(status, type, code, message, -1, std::nullopt);
}
// An error event after the answer had started, read by the reader of the stream.
ai::ProviderFailure insideAnswer(const std::string& type) {
    ai::MessageStreamAccumulator a;
    (void)a.onEvent({"message_start", R"({"type":"message_start","message":{"id":"m","type":"message","role":"assistant","model":"mock-model","content":[],"usage":{"input_tokens":9,"output_tokens":1}}})"});
    (void)a.onEvent({"error", R"({"type":"error","error":{"type":")" + type + R"(","message":"prompt is too long: billing"}})"});
    return a.failure();
}

// A tool call that the output limit cut off, in a complete answer whose usage lacks the output count.
ai::ProviderFailure cutToolCall() {
    ai::MessageStreamAccumulator a;
    for (const auto& [event, data] : std::vector<std::pair<const char*, const char*>>{
             {"message_start", R"({"type":"message_start","message":{"id":"m","type":"message","role":"assistant","model":"mock-model","content":[],"usage":{"input_tokens":9,"output_tokens":1}}})"},
             {"content_block_start", R"({"type":"content_block_start","index":0,"content_block":{"type":"tool_use","id":"t","name":"notes","input":{}}})"},
             {"content_block_delta", R"({"type":"content_block_delta","index":0,"delta":{"type":"input_json_delta","partial_json":"{\"a\":"}})"},
             {"content_block_stop", R"({"type":"content_block_stop","index":0})"},
             {"message_delta", R"({"type":"message_delta","delta":{"stop_reason":"max_tokens","stop_sequence":null},"usage":{}})"},
             {"message_stop", R"({"type":"message_stop"})"}})
        (void)a.onEvent({event, data});
    const auto r = a.result();
    check(!r.ok && !r.usage.reported && r.failure.code == "tool.arguments_truncated", "the stand-in's tool call is cut off: " + r.failure.code);
    return r.failure;
}

struct Row {
    std::string what;
    ai::ProviderFailure failure;
    bool costs;                  // true: the worst case stays booked; false: nothing
    bool keyDiffers = false;     // exception 1 of FR-002: the key keeps the worst case all the same
};

std::vector<Row> table() {
    std::vector<Row> rows;
    // The closed list, by hand. Everything else keeps the worst case, a status that nobody knows included.
    for (const int status : {400, 401, 402, 403, 404, 413, 429})
        rows.push_back({"Claude " + std::to_string(status), fromClaude(status, ai::failureKindForHttpStatus(status)), false});
    for (const int status : {408, 409, 422, 424, 498, 499, 500, 502, 503, 504, 520, 529})
        rows.push_back({"Claude " + std::to_string(status), fromClaude(status, ai::failureKindForHttpStatus(status)), true});
    for (const int status : {401, 402, 403, 404, 413, 429}) rows.push_back({"compatible " + std::to_string(status), fromCompatible(status), false});
    for (const int status : {400, 408, 409, 422, 424, 498, 499, 500, 502, 503, 504, 520, 529})
        rows.push_back({"compatible " + std::to_string(status), fromCompatible(status), true});
    // A 400 of a compatible address that is recognised.
    rows.push_back({"compatible 400, spend limit", fromCompatible(400, "You have reached your specified usage limits."), false});
    rows.push_back({"compatible 400, context by its code", fromCompatible(400, "no", "context_length_exceeded"), false});
    rows.push_back({"compatible 400, context by its words", fromCompatible(400, "This model's maximum context length is 8192 tokens."), false});
    rows.push_back({"compatible 400, only 'too long'", fromCompatible(400, "the generated answer is too long"), true});
    rows.push_back({"compatible 400, took too long", fromCompatible(400, "the request took too long"), true});
    rows.push_back({"compatible 413, too long", fromCompatible(413, "prompt is too long"), false});
    rows.push_back({"compatible 422, context by its words", fromCompatible(422, "maximum context length exceeded"), true});
    // The kind says one thing, the status another: the worst case wins.
    rows.push_back({"rate limit with 500", fromClaude(500, K::RateLimited, "rate_limit_error"), true});
    rows.push_back({"billing with 500", fromClaude(500, K::SpendLimit, "billing_error"), true});
    rows.push_back({"billing with 409", fromClaude(409, K::SpendLimit, "billing_error"), true});
    rows.push_back({"overloaded with 400", fromClaude(400, K::Overloaded, "overloaded_error"), true});
    rows.push_back({"timed out with 400", fromClaude(400, K::Timeout, "timeout_error"), true});
    // Inside an answer that had started, whatever the error calls itself.
    for (const char* type : {"rate_limit_error", "billing_error", "authentication_error", "permission_error", "not_found_error", "invalid_request_error", "request_too_large",
                             "overloaded_error", "timeout_error", "api_error", "a_new_error"})
        rows.push_back({std::string("inside the answer: ") + type, insideAnswer(type), true});
    // No answer that can be read, and what this program stopped itself.
    rows.push_back({"connection lost", ai::makeFailure(K::Network, "net.error", "the connection was closed"), true});
    rows.push_back({"cancelled after sending", ai::makeFailure(K::Cancelled, "net.cancelled", "cancelled while the answer was read"), true});
    rows.push_back({"unreadable", ai::makeFailure(K::MalformedResponse, "response.malformed", "invalid JSON", 200), true});
    rows.push_back({"cut off", ai::makeFailure(K::MalformedResponse, "stream.incomplete", "the stream ended early"), true});
    rows.push_back({"a tool call cut off by the output limit", cutToolCall(), true});
    rows.push_back({"offline", ai::makeFailure(K::Offline, "net.offline", "network use is off"), false});
    rows.push_back({"exception 1: cancelled right before sending", ai::makeFailure(K::Cancelled, "budget.cancelled", "cancelled before request; nothing was sent"), false, true});
    rows.push_back({"exception 2: the length check of a compatible address", ai::makeFailure(K::ContextExhausted, "context.exceeds_configured", "the request does not fit"), true});
    return rows;
}

void endings() {
    const std::int64_t worst = worstOf(request("critic", 1000));
    check(worst > 15000, "the worst case holds the whole answer");
    for (const Row& row : table()) {
        const auto answer = failed(row.failure);
        const Window w = windowBooks(answer);
        same(w.cost, row.costs ? worst : 0, row.what + ", window");
        same(w.output, row.costs ? 1000 : 0, row.what + ", window's output tokens");
        same(w.input, row.costs ? ai::estimateInputTokensUpperBound(request("critic", 1000)) : 0, row.what + ", window's input tokens");
        same(keyBooks(answer), row.costs || row.keyDiffers ? worst : 0, row.what + ", key");
        check(w.record.has_value(), row.what + ": a cost record");
        if (w.record) same(w.record->bookedMicros.value_or(-1), row.costs ? worst : 0, row.what + ", the request's cost record");
        const Verb v = verbBooks(answer);
        same(v.booked, row.costs ? v.worst : 0, row.what + ", verb");
        // The words stay those of before (contracts/cost-decision.md).
        if (row.failure.httpStatus >= 400)
            check(row.costs ? w.reason.starts_with("usage not reported; worst case counted; ")
                            : w.reason == "error response (HTTP " + std::to_string(row.failure.httpStatus) + "), no usage reported; assumed not billed",
                  row.what + ", the window's words: " + w.reason);
    }
    // FR-003: the usage of a whole answer is booked as it is, also when the model declined. (An error never gives a whole usage: FR-016.)
    {
        auto answer = okReply(20, 50);
        answer.ok = false;
        answer.failure = ai::makeFailure(K::Refusal, "claude.refusal", "the model declined the request");
        const std::string what = "a declined request with its usage";
        const Window w = windowBooks(answer);
        same(w.cost, 810, what + ", window");
        same(keyBooks(answer), 810, what + ", key");
        if (w.record) same(w.record->bookedMicros.value_or(-1), 810, what + ", the request's cost record");
    }
    {  // The verb limit booked 0 after a spend refusal that did report its usage.
        auto answer = okReply(20, 50);
        answer.ok = false;
        answer.failure = fromClaude(402, K::SpendLimit, "billing_error");
        const Verb v = verbBooks(answer);
        same(v.booked, v.worst, "a spend refusal with reported usage, verb");
    }
}

// A failed request of a collected batch (FR-002): nothing at Claude's own address, elsewhere by its status.
void batchEndings() {
    namespace batch = mg::test::batch;
    const auto books = [](const ai::ProviderFailure& f) {
        batch::MockRoute route;
        ai::BudgetLedger ledger;
        ai::BatchSender sender(route, [](const std::string&) { return batch::ready(); }, batch::prices(), ai::PrivacyPolicy{}, [](const ai::BatchRecord&) { return okStatus(); }, ledger);
        const std::vector<ai::BatchItem> items{batch::item("a", "One.")};
        const auto offer = sender.offer(items);
        check(sender.accept(offer.id) && sender.send(offer.id, items).ok, "a batch is sent");
        const auto worst = sender.openWorst();
        route.answer = {true, true, {{"a", failed(f)}}, ""};
        const auto got = sender.collect("batch-1");
        check(got.ok, "the batch is collected");
        if (ai::sentButNotProcessed(f.code)) {  // MG-2354 FR-008: the tally says "not processed" and changes nothing of what is booked
            const double before = ledger.totals().knownCost;
            ai::UnitOutcome unit;
            unit.name = "a";
            unit.response = got.items.at(0).response;
            unit.sent = true;
            const auto tally = ai::tallyOutcomes({"a"}, {unit});
            check(tally.ok() && tally->heldFailures.empty() && tally->notProcessed.size() == 1 && tally->notProcessed[0].code == f.code, f.code + " is named as sent and not processed");
            check(ledger.totals().knownCost == before && sender.openWorst().outputTokens == 0, f.code + ": the booking is the same after the tally");
        }
        const auto t = ledger.totals();
        check(t.outputTokens == 0 || t.outputTokens == worst.outputTokens, "all output tokens or none");
        return t.knownCost == 0 ? 0 : std::fabs(t.knownCost - worst.knownCost) < 1e-9 ? 1 : -1;
    };
    for (const int status : {400, 401, 402, 403, 404, 408, 409, 413, 422, 424, 429, 498, 499, 500, 502, 503, 504, 520, 529}) {
        auto own = fromClaude(status, ai::failureKindForHttpStatus(status));
        own.knownFree = true;  // the service says in writing that it doesn't bill them
        check(books(own) == 0, "batch at Claude's own address, " + std::to_string(status) + ": nothing");
        own.usage.outputTokens = 7;  // FR-016: but this one names a token
        check(books(own) == 1, "batch at Claude's own address, " + std::to_string(status) + ", with a token: the worst case");
        const bool listed = (status >= 401 && status <= 404) || status == 413 || status == 429;
        check(books(fromCompatible(status)) == (listed ? 0 : 1), "batch at another address, " + std::to_string(status));
    }
    check(books(ai::makeFailure(K::Cancelled, "batch.canceled", "stopped")) == 1, "a cancelled request of a batch keeps the worst case");
    check(books(ai::makeFailure(K::Timeout, "batch.expired", "expired")) == 1, "an expired request of a batch keeps the worst case");
}

// FR-016 (ruling 462): an error whose body names tokens, one count or both. The request ran, so the worst case stays or the higher
// amount, in tokens and in money, whatever the status; a body that names no token leaves the decision to the status.
void errorsThatNameTokens() {
    const auto q = request("critic", 1000);
    const std::int64_t estimate = ai::estimateInputTokensUpperBound(q);
    for (const int status : {400, 401, 402, 413, 429, 529})
        for (const auto& [in, out] : {std::pair<std::int64_t, std::int64_t>{0, 7}, {5, 0}, {5, 7}, {0, 3'000}, {20'000, 0}, {20'000, 3'000}}) {
            const std::string what = "error " + std::to_string(status) + " with " + std::to_string(in) + "/" + std::to_string(out) + " tokens";
            auto f = fromClaude(status, ai::failureKindForHttpStatus(status));
            f.usage.inputTokens = in;
            f.usage.outputTokens = out;
            const auto answer = failed(f);
            const std::int64_t expected = std::max(estimate, in) * 3 + std::max<std::int64_t>(1000, out) * 15;
            const Window w = windowBooks(answer, q, true);
            same(w.cost, expected, what + ", window");
            same(w.input, std::max(estimate, in), what + ", window's input tokens");
            same(w.output, std::max<std::int64_t>(1000, out), what + ", window's output tokens");
            check(w.record.has_value(), what + ": a cost record");
            if (w.record) {
                same(w.record->bookedMicros.value_or(-1), expected, what + ", the request's cost record");
                same(w.record->tokens.at("input").value.value_or(-1), std::max(estimate, in), what + ", the request's cost record, input tokens");
                same(w.record->tokens.at("output").value.value_or(-1), std::max<std::int64_t>(1000, out), what + ", the request's cost record, output tokens");
            }
            same(keyBooks(answer), expected, what + ", key");
            const Song s = songBooks(answer);
            same(s.cost, expected, what + ", song");
            same(s.input, std::max(estimate, in), what + ", song's input tokens");
            same(s.output, std::max<std::int64_t>(1000, out), what + ", song's output tokens");
            const Verb v = verbBooks(answer);
            const std::int64_t verbEstimate = (v.worst - 15'000) / 3;  // its question is a longer one
            same(v.booked, std::max(verbEstimate, in) * 3 + std::max<std::int64_t>(1000, out) * 15, what + ", verb");
        }
    check(ai::keyRingCostWithoutUsage(fromClaude(401, K::Authentication)) == ai::KeyRingCost::Release, "an error that names no token: its status decides");
}

// Ruling 462: a good answer without a model's name, or of a model without a price, costs at least what was held. When its usage costs
// more, the window takes that amount, and the request's cost record takes the same.
void unknownPriceAboveTheWorstCase() {
    const std::int64_t worst = worstOf(request("critic", 1000));
    for (const char* name : {"", "a-model-without-a-price"})
        for (const auto& [in, out] : {std::pair<std::int64_t, std::int64_t>{20, 50}, {20'000, 3'000}}) {
            auto answer = okReply(in, out);
            answer.model = name;
            const std::string what = "an answer of \"" + std::string(name) + "\" with " + std::to_string(in) + "/" + std::to_string(out) + " tokens";
            const Window w = windowBooks(answer, request("critic", 1000), true);
            same(w.cost, std::max(worst, in * 3 + out * 15), what + ", window");
            check(w.record.has_value(), what + ": a cost record");
            if (w.record) same(w.record->bookedMicros.value_or(-1), std::max(worst, in * 3 + out * 15), what + ", the request's cost record");
        }
}

// MG-5239 FR-030: an answer that can't be used names its model. The window books the higher price of that model and the one asked for, so
// a cheaper model never brings the amount below what was held.
void anUnusableAnswerOfAnotherModel() {
    ai::PriceTable table;
    for (const auto& [name, in, out] : {std::tuple{"cheap", 1.0, 5.0}, std::tuple{"mock-model", 3.0, 15.0}, std::tuple{"dear", 10.0, 50.0}})
        check(table.set({name, in, out, std::nullopt, std::nullopt, "USD"}).ok(), "a price");
    auto q = request("critic", 1000);
    q.model = "mock-model";
    const std::int64_t estimate = ai::estimateInputTokensUpperBound(q);
    for (const auto& [served, in, out] : {std::tuple{"cheap", 3, 15}, std::tuple{"mock-model", 3, 15}, std::tuple{"dear", 10, 50}, std::tuple{"", 3, 15}})
        for (const int counted : {0, 3000}) {
            auto answer = failed(ai::makeFailure(K::MalformedResponse, "response.malformed", "a damaged part", 200));
            answer.model = served;
            answer.usage.outputTokens = counted;
            Answers inner({answer});
            FakeClock clock;
            ai::BudgetedProvider b(inner, {}, table, {}, &clock);
            std::optional<ai::SpendRecord> record;
            b.setSpendRecorder([&](const ai::SpendObservation& o) {
                auto r = ai::makeSpendRecord(o, {});
                if (r.ok()) record = std::move(r).take();
                return okStatus();
            });
            (void)b.send(q);
            const std::int64_t expected = estimate * in + std::max(1000, counted) * out;
            const std::string what = "an answer of \"" + std::string(served) + "\" that can't be used, " + std::to_string(counted) + " tokens of output";
            same(micros(b.ledger().totals().knownCost), expected, what + ", window");
            check(record.has_value(), what + ": a cost record");
            if (record) same(record->bookedMicros.value_or(-1), expected, what + ", the request's cost record");
        }
}

// ---------------- a usage with one good count (FR-004) ----------------
void oneGoodCount() {
    const auto q = request("critic", 1000);
    const std::int64_t estimate = ai::estimateInputTokensUpperBound(q);
    struct Case {
        const char* what;
        std::int64_t in, cacheWrite, cacheRead, out;
    };
    for (const Case& c : {Case{"no count", 0, 0, 0, 0}, Case{"input below the estimate", 1, 0, 0, 0}, Case{"output below the limit", 0, 0, 0, 999},
                          Case{"input above the estimate", 20'000, 0, 0, 0}, Case{"input from the cache above the estimate", 5'000, 0, 15'000, 0},
                          Case{"output above the limit", 0, 0, 0, 3'000}}) {
        for (const bool ok : {true, false}) {
            const std::string what = std::string(c.what) + (ok ? ", an answer" : ", a cut-off answer");
            auto answer = okReply();
            if (!ok) {
                answer.ok = false;
                answer.failure = ai::makeFailure(K::LimitExceeded, "response.truncated", "cut off", 200);
            }
            answer.usage = {};
            answer.usage.inputTokens = c.in;
            answer.usage.cacheReadInputTokens = c.cacheRead;
            answer.usage.outputTokens = c.out;
            const std::int64_t in = std::max(estimate, c.in + c.cacheRead), out = std::max<std::int64_t>(1000, c.out);
            const std::int64_t expected = in * 3 + out * 15;  // the test's prices, in millionths of a dollar
            const Window w = windowBooks(answer);
            same(w.cost, expected, what + ", window");
            same(w.input, in, what + ", window's input tokens");
            same(w.output, out, what + ", window's output tokens");
            check(w.reason.starts_with("usage not reported; worst case counted; "), what + ": the window says that the cost isn't known: " + w.reason);
            check(w.record.has_value(), what + ": a cost record");
            if (w.record) {
                same(w.record->bookedMicros.value_or(-1), expected, what + ", the request's cost record");
                same(w.record->tokens.at("input").value.value_or(-1), in, what + ", its input tokens");
                same(w.record->tokens.at("output").value.value_or(-1), out, what + ", its output tokens");
                check(w.record->tokens.at("output").origin == ai::TokenOrigin::Estimated, what + ": its tokens are an estimate");
            }
            same(keyBooks(answer), expected, what + ", key");
            const Song s = songBooks(answer);
            same(s.cost, expected, what + ", song");
            same(s.input, in, what + ", song's input tokens");
            same(s.output, out, what + ", song's output tokens");
            const Verb v = verbBooks(answer);
            const std::int64_t verbEstimate = (v.worst - 15'000) / 3;  // its question is a longer one
            same(v.booked, std::max(verbEstimate, c.in + c.cacheRead) * 3 + out * 15, what + ", verb");
        }
    }
    // The shared function by itself.
    const auto worst = ai::preflightEstimate(q, prices(), "mock-model");
    ai::TokenUsage u;
    u.inputTokens = std::numeric_limits<std::int64_t>::max();
    u.outputTokens = -5;
    const auto absurd = ai::worstCaseWith(worst, u, prices(), "mock-model");
    check(absurd.inputTokens > 1'000'000 && absurd.outputTokens == 1000 && absurd.cost.known && absurd.cost.amount > worst.cost.amount, "an absurd count never makes the amount smaller");
    u.outputTokens = 3000;
    check(!ai::worstCaseWith(ai::preflightEstimate(q, {}, "mock-model"), u, {}, "mock-model").cost.known, "without a price the cost stays unknown");
    ai::PriceTable cached;
    (void)cached.set({"mock-model", 3.0, 15.0, 3.75, 0.30, "USD"});
    auto prefix = q;
    prefix.cachePrefix = true;
    u.inputTokens = 20'000;
    u.outputTokens = 0;
    same(micros(ai::worstCaseWith(ai::preflightEstimate(prefix, cached, "mock-model"), u, cached, "mock-model").cost.amount), 90'000, "a prompt that may be written to the cache keeps the dearer price");
    u.inputTokens = 0;
    u.cacheCreationInputTokens = 20'000;
    same(micros(ai::worstCaseWith(ai::preflightEstimate(q, cached, "mock-model"), u, cached, "mock-model").cost.amount), 90'000, "a prompt that was written to the cache");
    {  // FR-006: a server without a price adds no cost, and the next request goes out.
        auto answer = okReply();
        answer.usage = {};
        answer.usage.outputTokens = 3000;
        Answers inner({answer});
        FakeClock clock;
        ai::BudgetedProvider b(inner, {}, {}, {}, &clock);
        check(b.send(q).ok && b.send(q).ok && b.ledger().totals().knownCost == 0, "without a price nothing is added and the next request goes out");
    }
    {  // An answer of Claude that broke off names its input count; it isn't read, and the worst case stays.
        ai::MessageStreamAccumulator a;
        (void)a.onEvent({"message_start", R"({"type":"message_start","message":{"id":"m","type":"message","role":"assistant","model":"mock-model","content":[],"usage":{"input_tokens":20000,"output_tokens":1}}})"});
        const auto cut = a.result();
        check(!cut.ok && cut.failure.code == "stream.incomplete", "the stand-in's answer broke off");
        same(windowBooks(cut).cost, worstOf(q), "an answer that broke off, window");
    }
    // A request of a batch (its item: at most 100 output tokens).
    for (const auto& [in, out, failedItem] : {std::tuple{20'000, 0, false}, std::tuple{0, 300, false}, std::tuple{1, 1, false},
                                              std::tuple{20'000, 0, true}, std::tuple{0, 300, true}}) {
        namespace batch = mg::test::batch;
        batch::MockRoute route;
        ai::BudgetLedger ledger;
        ai::BatchSender sender(route, [](const std::string&) { return batch::ready(); }, batch::prices(), ai::PrivacyPolicy{}, [](const ai::BatchRecord&) { return okStatus(); }, ledger);
        const std::vector<ai::BatchItem> items{batch::item("a", "One.")};
        const auto offer = sender.offer(items);
        check(sender.accept(offer.id) && sender.send(offer.id, items).ok, "a batch is sent");
        const auto held = sender.openWorst();
        auto answer = batch::answer("one", in, out);
        answer.usage.reported = false;
        if (failedItem) {  // an error that names tokens (FR-016), also at Claude's own address
            auto f = fromClaude(400, ai::failureKindForHttpStatus(400));
            f.knownFree = true;
            f.usage.inputTokens = in;
            f.usage.outputTokens = out;
            answer = failed(f);
        }
        route.answer = {true, true, {{"a", answer}}, ""};
        check(sender.collect("batch-1").ok, "the batch is collected");
        const std::int64_t wantIn = std::max<std::int64_t>(held.inputTokens, in), wantOut = std::max(100, out);
        const auto t = ledger.totals();
        const std::string what = "batch, " + std::to_string(in) + " in and " + std::to_string(out) + " out" + (failedItem ? ", a failed item" : "");
        same(t.inputTokens, wantIn, what + ", input tokens");
        same(t.outputTokens, wantOut, what + ", output tokens");
        same(micros(t.knownCost), wantIn * 3 + wantOut * 15, what);
    }
}

// ---------------- the next request ----------------
void limits() {
    const auto q = request("critic", 1000);
    const double worst = ai::preflightEstimate(q, prices(), "mock-model").cost.amount;
    for (const bool byTokens : {false, true})
        for (const auto& [status, sent] : {std::pair{529, 1}, std::pair{500, 1}, std::pair{409, 1}, std::pair{429, 2}, std::pair{413, 2}}) {
            Answers inner({failed(fromClaude(status, ai::failureKindForHttpStatus(status)))});
            ai::BudgetLimits l;
            l.maxRateLimitRetries = 0;
            if (byTokens) l.maxOutputTokens = 1500;
            else l.maxCost = worst * 1.5;  // room for one worst case, not for two
            FakeClock clock;
            ai::BudgetedProvider b(inner, l, prices(), {}, &clock);
            (void)b.send(q);
            const auto second = b.send(q);
            const std::string what = std::string(byTokens ? "token" : "cost") + " limit after " + std::to_string(status);
            check(static_cast<int>(inner.seen.size()) == sent, what + ": " + std::to_string(inner.seen.size()) + " requests left, expected " + std::to_string(sent));
            check(sent == 2 || second.failure.code == (byTokens ? "budget.output_tokens" : "budget.cost"), what + ": " + second.failure.code);
        }
    // FR-011: how often a request is repeated stays as it was: only a rate limit, twice.
    for (const auto& [status, sent] : {std::pair{429, 3}, std::pair{500, 1}, std::pair{529, 1}, std::pair{400, 1}}) {
        Answers inner({failed(fromClaude(status, ai::failureKindForHttpStatus(status)))});
        FakeClock clock;
        ai::BudgetedProvider b(inner, {}, prices(), {}, &clock);
        (void)b.send(q);
        check(static_cast<int>(inner.seen.size()) == sent, "sends after " + std::to_string(status) + ": " + std::to_string(inner.seen.size()));
    }
}

// ---------------- MG-5268: another model answered, without a full usage ----------------
struct Served {
    const char* name;
    double in, out;  // USD for a million tokens; 0: no known price
    enum Mark { None, Higher, Unknown } mark;  // expected without a usable count
};
// The models a request to `asked` (3 and 15 USD) can be answered by.
std::vector<Served> servedModels(const std::string& asked) {
    static std::string dated;
    dated = asked + "-20261201";
    return {{"", 0, 0, Served::None},          {dated.c_str(), 0, 0, Served::None},       {"cheap", 1, 5, Served::None}, {"dear", 10, 50, Served::Higher},
            {"dear-output", 1, 50, Served::Higher}, {"dear-input", 5, 5, Served::None}, {"no-price", 0, 0, Served::Unknown}};
}
// Stored input costs a quarter more than plain input.
ai::PriceTable tableWith(const std::string& asked, bool askedPriced = true) {
    ai::PriceTable t;
    if (askedPriced) check(t.set({asked, 3.0, 15.0, 3.75, 0.30, "USD"}).ok(), "a price");
    for (const Served& m : servedModels(asked))
        if (m.in > 0) check(t.set({m.name, m.in, m.out, m.in * 1.25, m.in / 10, "USD"}).ok(), "a price");
    return t;
}
// Worked out by hand: the higher of two whole sums, never a mix of two price lists.
std::int64_t higherSum(const Served& m, std::int64_t in, std::int64_t out, double stored = 1.0) {
    const auto sum = [&](double pi, double po) { return micros((static_cast<double>(in) * pi * stored + static_cast<double>(out) * po) / 1e6); };
    return std::max(sum(3, 15), m.in > 0 ? sum(m.in, m.out) : 0);
}
// A damaged answer, or a good one, that names its model and gives no full usage.
ai::StructuredResponse without(const char* model, std::int64_t in, std::int64_t out, bool ok) {
    auto r = ok ? okReply() : failed(ai::makeFailure(K::MalformedResponse, "response.malformed", "a damaged part", 200));
    r.model = model;
    r.usage = {};
    r.usage.inputTokens = in;
    r.usage.outputTokens = out;
    return r;
}
void reasonSays(const std::string& reason, const Served& m, bool higher, const std::string& what) {
    check(reason.starts_with("usage not reported; worst case counted; "), what + ": the beginning of the reason: " + reason);
    check(reason.ends_with("; another model answered, the higher price is booked") == higher, what + ": the higher price in the reason: " + reason);
    check((reason.find("cost unknown: no price for no-price, which answered; ") != std::string::npos) == (m.mark == Served::Unknown), what + ": the unknown cost in the reason: " + reason);
}

void otherModel() {
    const ai::PriceTable table = tableWith("mock-model");
    const auto q = request("critic", 1000);
    const std::int64_t estimate = ai::estimateInputTokensUpperBound(q);
    for (const Served& m : servedModels("mock-model"))
        for (const auto& [in, out] : {std::pair<std::int64_t, std::int64_t>{0, 0}, {0, 3'000}, {20'000, 0}})
            for (const bool ok : {false, true}) {
                const std::string what = std::string(ok ? "a good" : "a damaged") + " answer of \"" + m.name + "\" with " + std::to_string(in) + "/" + std::to_string(out) + " tokens";
                const auto answer = without(m.name, in, out, ok);
                const std::int64_t allIn = std::max(estimate, in), allOut = std::max<std::int64_t>(1000, out);
                const std::int64_t expected = higherSum(m, allIn, allOut);
                const bool higher = expected > allIn * 3 + allOut * 15;
                if (in + out == 0) check(higher == (m.mark == Served::Higher), what + ": the test's own table");
                const Window w = windowBooks(answer, q, false, table);
                same(w.cost, expected, what + ", session");
                same(w.input, allIn, what + ", session's input tokens");
                same(w.output, allOut, what + ", session's output tokens");
                reasonSays(w.reason, m, higher, what + ", session");
                check(w.record.has_value(), what + ": a cost record");
                if (w.record) {
                    same(w.record->bookedMicros.value_or(-1), expected, what + ", the request's cost record");
                    check(!w.record->billedMicros, what + ": the cost record gives no billed amount");
                }
                const Song s = songBooks(answer, q, table);
                same(s.cost, expected, what + ", song");
                check(s.cost >= s.held, what + ", song: never below what was held");
                same(s.input, allIn, what + ", song's input tokens");
                same(s.output, allOut, what + ", song's output tokens");
                const Verb v = verbBooks(answer, table);
                same(v.booked, higherSum(m, std::max((v.worst - 15'000) / 3, in), allOut), what + ", single AI action");
            }
    // The model asked for has no price, the one that answered has one: its price counts, the input as if it was to be stored.
    const ai::PriceTable unpriced = tableWith("mock-model", false);
    const std::int64_t known = micros((static_cast<double>(estimate) * 12.5 + 1000 * 50.0) / 1e6);
    for (const bool ok : {false, true}) {
        const Window w = windowBooks(without("dear", 0, 0, ok), q, false, unpriced);
        same(w.cost, known, "an asked model without a price, session");
        if (w.record) same(w.record->bookedMicros.value_or(-1), known, "an asked model without a price, the request's cost record");
        same(songBooks(without("dear", 0, 0, ok), q, unpriced).cost, known, "an asked model without a price, song");
    }
    same(windowBooks(without("no-price", 0, 0, false), q, false, unpriced).cost, 0, "no price for either model, session");
    same(songBooks(without("no-price", 0, 0, false), q, unpriced).cost, 0, "no price for either model, song");
    // An error on the closed list of MG-5240 counts as before, whatever model it names: nothing, and in the song's record the reservation.
    auto freeError = failed(fromCompatible(429));
    freeError.model = "dear";
    same(windowBooks(freeError, q, false, table).cost, 0, "a free error that names a dearer model, session");
    same(songBooks(freeError, q, table).cost, songBooks(failed(fromCompatible(429)), q, table).held, "a free error that names a dearer model, song");
    same(verbBooks(freeError, table).booked, 0, "a free error that names a dearer model, single AI action");
}

// The batch keeps only the tokens and the cost of its worst case (its item: at most 100 output tokens).
void otherModelInABatch() {
    namespace batch = mg::test::batch;
    const auto books = [](const ai::StructuredResponse& answer, bool stored, const ai::PriceTable& table) {
        batch::MockRoute route;
        ai::BudgetLedger ledger;
        ai::BatchSender sender(route, [](const std::string&) { return batch::ready(); }, table, ai::PrivacyPolicy{}, [](const ai::BatchRecord&) { return okStatus(); }, ledger);
        std::vector<ai::BatchItem> items{batch::item("a", "One.")};
        items[0].request.cachePrefix = stored;
        const auto offer = sender.offer(items);
        check(sender.accept(offer.id) && sender.send(offer.id, items).ok, "a batch is sent");
        const auto held = sender.openWorst();
        route.answer = {true, true, {{"a", answer}}, ""};
        check(sender.collect("batch-1").ok, "the batch is collected");
        return std::tuple{held, ledger.totals(), ledger.attempts().back().cost.reason};
    };
    const ai::PriceTable table = tableWith("m");
    for (const Served& m : servedModels("m"))
        for (const bool stored : {false, true})
            for (const auto& [in, out] : {std::pair<std::int64_t, std::int64_t>{0, 0}, {0, 300}, {20'000, 0}})
                for (const bool ok : {false, true}) {
                    const std::string what = std::string("batch, ") + (ok ? "a good" : "a damaged") + " answer of \"" + m.name + "\" with " + std::to_string(in) + "/" + std::to_string(out) +
                                             " tokens" + (stored ? ", a stored prompt" : "");
                    const auto [held, t, reason] = books(without(m.name, in, out, ok), stored, table);
                    const std::int64_t allIn = std::max<std::int64_t>(held.inputTokens, in), allOut = std::max<std::int64_t>(100, out);
                    const std::int64_t expected = higherSum(m, allIn, allOut, stored ? 1.25 : 1.0);
                    same(micros(t.knownCost), expected, what);
                    same(t.inputTokens, allIn, what + ", input tokens");
                    same(t.outputTokens, allOut, what + ", output tokens");
                    check(micros(t.knownCost) >= micros(held.knownCost), what + ": never below what was held");
                    Served plain{"m", 0, 0, Served::None};
                    reasonSays(reason, m, expected > higherSum(plain, allIn, allOut, stored ? 1.25 : 1.0), what);
                }
    auto freeError = failed(fromCompatible(429));
    freeError.model = "dear";
    check(std::get<1>(books(freeError, false, table)).knownCost == 0, "a free error that names a dearer model, batch");
}

// Room for two requests at the asked price, but not for one after a dearer model's damaged answer: the second isn't sent.
void nextRequestAfterADearerModel() {
    const ai::PriceTable table = tableWith("mock-model");
    const auto q = request("critic", 1000);
    const double worst = ai::preflightEstimate(q, table, "mock-model").cost.amount;
    for (const auto& [model, sent] : {std::pair{"dear", 1}, std::pair{"cheap", 2}}) {
        const auto answer = without(model, 0, 0, false);
        {
            Answers inner({answer});
            ai::BudgetLimits l;
            l.maxCost = worst * 2.5;
            FakeClock clock;
            ai::BudgetedProvider b(inner, l, table, {}, &clock);
            (void)b.send(q);
            const auto second = b.send(q);
            same(static_cast<int>(inner.seen.size()), sent, std::string("requests that leave after an answer of ") + model + ", session");
            check(sent == 2 || second.failure.code == "budget.cost", "the session's refusal: " + second.failure.code);
        }
        {
            ws::MemoryWorkspaceStore store;
            check(ws::WorkspaceService::create(store, "counts").ok(), "an in-memory song");
            ws::ProviderBudgetLedger ledger(store);
            ws::BudgetLimitValues l;
            l.maxCostMicros = micros(worst * 2.5);
            check(ledger.openSession("s", l).ok(), "a cost record for the song");
            ws::DirectBudgetPort port(store);
            Answers inner({answer});
            ws::PersistentBudgetProvider p(inner, port, ws::BudgetBinding{"s", "critic", "prof_test", ""}, table);
            (void)p.send(q);
            const auto second = p.send(q);
            same(static_cast<int>(inner.seen.size()), sent, std::string("requests that leave after an answer of ") + model + ", song");
            check(sent == 2 || !second.ok, "the song refuses the second request");
        }
        {
            const std::int64_t held = verbBooks(answer, table).worst;
            const fs::path d = fs::temp_directory_path() / "mg_other_model_next";
            std::error_code ec;
            fs::remove_all(d, ec);
            fs::create_directories(d, ec);
            ai::apiroute::Options o;
            o.model = "mock-model";
            o.keyLabel = "studio";
            o.capMicros = held * 5 / 2;
            o.maxOutputTokens = 1000;
            o.folder = d;
            o.prices = table;
            const auto inner = std::make_shared<Answers>(std::vector{answer});
            auto route = ai::apiroute::ApiVerbRoute::create(inner, o);
            check(route.ok(), "the verb route");
            if (!route.ok()) continue;
            check(route.value()->grantConsent("song").ok(), "consent for the verb route");
            (void)route.value()->send("song", "Write a bar.", ai::SongContent::noSong());
            const auto second = route.value()->send("song", "Write a bar.", ai::SongContent::noSong());
            same(static_cast<int>(inner->seen.size()), sent, std::string("requests that leave after an answer of ") + model + ", single AI action");
            check(second.providerCalled == (sent == 2), "the single AI action's second request: " + second.failureCode);
            fs::remove_all(d, ec);
        }
    }
}

// ---------------- the estimate holds the returned thinking (FR-007 to FR-009) ----------------
class ToolAnswers : public Answers {
public:
    using Answers::Answers;
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
};
Json parsed(const std::string& text) { return Json::parse(text).value(); }
Json thinkingBlock(const std::string& signature) { return parsed(R"({"type":"thinking","thinking":"","signature":")" + signature + "\"}"); }

// An answer that calls the tool. Its thinking is hidden: only a short signature comes back, but the service counted all of it.
ai::StructuredResponse thinkingCall(std::int64_t outputTokens, const std::string& signature = "c2ln", const std::string& id = "t1") {
    auto r = okReply(50, outputTokens);
    r.text = "Next.";
    r.stopReason = ai::StopReason::ToolUse;
    r.toolCalls = {{id, "notes", parsed(R"({"bar":1})")}};
    r.contentBlocks = {thinkingBlock(signature), parsed(R"({"type":"text","text":"Next."})"),
                       parsed(R"({"type":"tool_use","id":")" + id + R"(","name":"notes","input":{"bar":1}})")};
    return r;
}
ai::StructuredResponse lastAnswer() {
    auto r = okReply(50, 10);
    r.text = "Done.";
    r.stopReason = ai::StopReason::EndTurn;
    return r;
}
ai::ClientTool notesTool(int& staged) {
    ai::ClientTool t;
    t.definition.name = "notes";
    t.definition.description = "Stage notes.";
    t.definition.inputSchema = parsed(R"({"type":"object","properties":{"bar":{"type":"integer"}},"required":["bar"],"additionalProperties":false})");
    t.handler = [&staged](const Json&) {
        ++staged;
        return ai::ToolOutcome{true, "ok"};
    };
    return t;
}
ai::StructuredRequest withoutThinking(ai::StructuredRequest q) {
    for (auto& t : q.turns) t.contentBlocks.clear();
    return q;
}

void estimate() {
    // FR-008: requests without returned thinking, with the numbers of the code before MG-5240: half of the characters, rounded up,
    // and 16 for each turn and one more.
    same(ai::estimateInputTokensUpperBound(request("critic", 1000)), 38, "one question");
    ai::StructuredRequest full = request("critic", 1000);
    full.system = "sys";
    full.turns.push_back(ai::ChatTurn{"assistant", "Let me look.", {{"t1", "notes", parsed(R"({"bar":1})")}}, {}});
    full.turns.push_back(ai::ChatTurn{"user", "", {}, {{"t1", "ok", false}}});
    ai::ToolDefinition tool;
    tool.name = "notes";
    tool.description = "Notes.";
    tool.inputSchema = parsed(R"({"type":"object"})");
    full.tools = {tool};
    full.outputSchema = parsed(R"({"type":"object"})");
    same(ai::estimateInputTokensUpperBound(full), 116, "tool calls, a tool result, a tool and a schema");
    auto withNumber = full;
    withNumber.turns[1].answerTokens = 5000;
    same(ai::estimateInputTokensUpperBound(withNumber), 116, "without kept thinking the number alone changes nothing");

    // SC-004: one answer, then two, with the sum computed here.
    int staged = 0;
    const auto q = [] {
        auto r = request("critic", 25'000);
        r.model = "mock-model";
        return r;
    }();
    const auto secondRequest = [&](const std::vector<ai::StructuredResponse>& script) {
        ToolAnswers inner(script);
        const auto out = ai::runToolLoop(inner, q, {notesTool(staged)});
        check(out.ok, "the tool loop ends: " + out.failure.message);
        return inner.seen.back();
    };
    for (const std::int64_t tokens : {100, 20'000, 60'000}) {
        const auto next = secondRequest({thinkingCall(tokens), lastAnswer()});
        const std::string what = "an answer of " + std::to_string(tokens) + " tokens goes back";
        check(next.turns.size() == 3 && !next.turns[1].contentBlocks.empty(), what + ": its thinking is sent back");
        // The new text: the first question and the tool's result.
        const std::int64_t got = ai::estimateInputTokensUpperBound(next), newText = 38 + (4 + 2 + 2) / 2;
        check(got >= tokens + newText, what + ": the estimate " + std::to_string(got) + " holds it and the new text");
        check(got <= tokens + ai::estimateInputTokensUpperBound(withoutThinking(next)), what + ": and counts it once: " + std::to_string(got));
    }
    {
        const auto third = secondRequest({thinkingCall(20'000), thinkingCall(9'000, "c2ln", "t2"), lastAnswer()});
        const std::int64_t got = ai::estimateInputTokensUpperBound(third);
        check(third.turns.size() == 5 && got >= 29'000, "two earlier answers are both counted: " + std::to_string(got));
    }
    {  // The bytes count when they are more than the number that was given.
        const auto next = secondRequest({thinkingCall(100, std::string(8'000, 's')), lastAnswer()});
        const std::int64_t got = ai::estimateInputTokensUpperBound(next);
        check(got >= 4'000 && got <= 4'000 + 400, "a long signature counts by its size: " + std::to_string(got));
    }
    {  // A block type that this program doesn't know, and the hidden kind.
        for (const char* block : {R"({"type":"redacted_thinking","data":"")", R"({"type":"a_new_kind","data":"")"}) {
            auto turn = request("critic", 1000);
            turn.turns.push_back(ai::ChatTurn{"assistant", "", {}, {}});
            const std::int64_t before = ai::estimateInputTokensUpperBound(turn);
            std::string text = block;
            text.insert(text.size() - 1, std::string(2'000, 'd'));
            turn.turns.back().contentBlocks = {parsed(text + "}")};
            check(ai::estimateInputTokensUpperBound(turn) >= before + 1'000, std::string("the bytes of a kept block count: ") + block);
        }
    }
    {  // No usage: the answer may have used its whole output limit.
        auto silent = thinkingCall(0);
        silent.usage = {};
        const auto next = secondRequest({silent, lastAnswer()});
        check(ai::estimateInputTokensUpperBound(next) >= 25'000, "an answer without usage counts its output limit: " + std::to_string(ai::estimateInputTokensUpperBound(next)));
    }

    // FR-009, SC-009: the same input tokens in every place, for the request that sends the thinking back.
    const auto next = secondRequest({thinkingCall(20'000), lastAnswer()});
    const auto broken = failed(fromClaude(529, K::Overloaded, "overloaded_error"));
    const std::int64_t in = ai::preflightEstimate(next, prices(), "mock-model").inputTokens;
    check(in > 20'000, "the cost preview holds the thinking: " + std::to_string(in));
    const Window w = windowBooks(broken, next);
    same(w.input, in, "window's input tokens with returned thinking");
    if (w.record) same(w.record->tokens.at("input").value.value_or(-1), in, "the request's cost record with returned thinking");
    else check(false, "a cost record for the request with returned thinking");
    const Song s = songBooks(broken, next);
    same(s.reservedInput, in, "the song's reserve with returned thinking");
    same(s.input, in, "the song's input tokens with returned thinking");
    same((keyBooks(broken, next) - 25'000 * 15) / 3, in, "the key's reserve with returned thinking");

    // Scenario 2: room for the next step only without the thinking. It is stopped before it is sent; the notes stay.
    const double first = (50 * 3.0 + 20'000 * 15.0) / 1e6;
    ai::BudgetLimits l;
    l.maxCost = first + ai::preflightEstimate(withoutThinking(next), prices(), "mock-model").cost.amount + 0.03;  // 20,000 tokens cost 0.06
    ToolAnswers inner({thinkingCall(20'000), lastAnswer()});
    FakeClock clock;
    ai::BudgetedProvider limited(inner, l, prices(), {}, &clock);
    staged = 0;
    const auto out = ai::runToolLoop(limited, q, {notesTool(staged)});
    check(!out.ok && out.failure.code == "budget.cost", "the step over the limit is refused: " + out.failure.code);
    check(inner.seen.size() == 1 && staged == 1, "it was not sent, and the notes of the first step stay: " + std::to_string(inner.seen.size()) + " requests");
}
}  // namespace

MG_TEST_MAIN_ARGS(cost_counts_enough_check, int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    if (part == "endings") {
        endings();
        batchEndings();
    } else if (part == "limits") {
        limits();
        errorsThatNameTokens();
        unknownPriceAboveTheWorstCase();
        anUnusableAnswerOfAnotherModel();
        oneGoodCount();
    } else if (part == "estimate") {
        estimate();
    } else if (part == "other_model") {
        otherModel();
        otherModelInABatch();
        nextRequestAfterADearerModel();
    } else {
        std::printf("usage: cost_counts_enough_check endings|limits|estimate|other_model\n");
        return 2;
    }
    if (failures == 0) std::printf("cost_counts_enough_check: OK %s\n", part.c_str());
    return failures == 0 ? 0 : 1;
}
