// MG-1079 budget limit checks (Qt-free). One program, cases chosen by argv[1]:
//   deadline                     checkDeadline at the campaign end boundaries (end - 1 ms, end, a timeout that fits
//                                exactly, one that ends 1 ms late, a negative timeout)
//   provider_budget_concurrency  100 trials of two threads, each with its own ProviderBudgetLedger handle on one store,
//                                racing for room of exactly one worst case: exactly one reservation admitted each trial
//                                and the durable total never over the cost limit
//   provider_budget_crash        a reservation (and a dispatched one) left open by a "crash" (the ledger handle is
//                                dropped without settling) is recovered by a new handle as uncertain, stays charged at its
//                                worst case and is never settled again
//   profile_parse                MG-1079b: a good budget profile, and each malformed class of FR-001 refused with
//                                budget.profile_invalid naming its field (FR-013 case 17)
//   share_open                   MG-1079b: owner-only share closed, opened by a ledger line for this profile's sha,
//                                closed again for another sha or share; malformed ledger lines; the key-ring hard stop
//                                taken from a profile end (setHardStop)
//   rate_limit_arm_wait          MG-1363 (backlog.cap_0077.ac02_rate_limit_arm_wait): an arm with no automatic resend and
//                                the hold option gets 429 retry-after 1500 ms through the key ring: one request seen, the
//                                attempt kept as sent with arm_wait 1500, the next send waits 1500 ms on the fake clock,
//                                no key rollover; without the option nothing changes; no header records 0; a cancel
//                                during the hold sends nothing
//   song_span <case>             MG-4650 (backlog.mg_4650.core_<case>): the person's limits against what the song used in all its
//                                studio periods since the newest renewal, per way; cases listed in songSpanCase below
// All values are fake. Nothing is read from disk and nothing is sent.
#include "mg_test_main.h"

#include <atomic>
#include <chrono>
#include <functional>
#include <map>
#include <cstdio>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/budget_profile.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"

namespace {

using namespace mg;
int g_fail = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_fail;
        std::printf("FAIL %s\n", what.c_str());
    }
}
std::string codeOf(const Status& s) { return s.ok() ? std::string("ok") : s.error().code; }

void deadlineCase() {
    const std::int64_t end = 1'800'000'000'000;  // a fake campaign end
    expect(codeOf(ai::checkDeadline(end, 0, end)) == "budget.campaign_ended", "now == end");
    expect(codeOf(ai::checkDeadline(end + 1, 0, end)) == "budget.campaign_ended", "now > end");
    expect(codeOf(ai::checkDeadline(end - 1, 0, end)) == "ok", "end - 1 ms, no timeout");
    expect(codeOf(ai::checkDeadline(end - 1, 1, end)) == "ok", "end - 1 ms, 1 ms fits exactly");
    expect(codeOf(ai::checkDeadline(end - 1, 2, end)) == "budget.deadline_after_end", "end - 1 ms, 2 ms late");
    expect(codeOf(ai::checkDeadline(end - 100'000, 300'000, end)) == "budget.deadline_after_end", "end - 100 s, 300 s timeout");
    expect(codeOf(ai::checkDeadline(end - 300'000, 300'000, end)) == "ok", "end - 300 s, 300 s timeout fits exactly");
    expect(codeOf(ai::checkDeadline(end - 10, -5, end)) == "ok", "negative timeout counts as 0");
}

ws::BudgetLimitValues costLimit(std::int64_t micros) {
    ws::BudgetLimitValues l;
    l.maxCostMicros = micros;
    return l;
}
ws::ReservationRequest worstCase(std::int64_t micros) {
    ws::ReservationRequest r;
    r.sessionLabel = "study";
    r.role = "composer";
    r.providerProfile = "pp_fake_profile";
    r.model = "fake-model";
    r.inputTokens = 100;
    r.outputTokens = 50;
    r.costMicros = micros;
    return r;
}

void concurrencyCase() {
    constexpr int kTrials = 100;
    constexpr std::int64_t kWorst = 2'400'000;  // 2.40 USD
    for (int t = 0; t < kTrials; ++t) {
        ws::MemoryWorkspaceStore store;
        if (!ws::WorkspaceService::create(store, "budget").ok()) {
            expect(false, "store");
            return;
        }
        // Room for exactly one worst case: 1 USD already charged under a 3.40 USD limit.
        ws::ProviderBudgetLedger setup(store);
        expect(setup.openSession("study", costLimit(kWorst + 1'000'000)).ok(), "open session");
        auto pre = setup.reserve(worstCase(1'000'000));
        expect(pre.ok() && setup.settle(pre->id, ws::Settlement{ws::SettleOutcome::Completed, true, 10, 10, 1'000'000, ""}).ok(), "pre charge");
        std::atomic<int> admitted{0}, refused{0}, other{0};
        auto racer = [&] {
            ws::ProviderBudgetLedger own(store);  // a separate ledger handle per thread
            auto r = own.reserve(worstCase(kWorst));
            if (r.ok()) ++admitted;
            else if (r.error().code == "ws.budget.exceeded") ++refused;
            else ++other;
        };
        std::thread a(racer), b(racer);
        a.join();
        b.join();
        expect(admitted == 1 && refused == 1 && other == 0, "trial " + std::to_string(t) + ": exactly one admitted");
        auto u = setup.usage("study");
        expect(u.ok() && u->knownCostMicros <= kWorst + 1'000'000, "trial " + std::to_string(t) + ": durable total within the limit");
        if (g_fail) return;
    }
    std::printf("provider_budget_concurrency: %d trials, one admission each\n", kTrials);
}

void crashCase() {
    ws::MemoryWorkspaceStore store;
    expect(ws::WorkspaceService::create(store, "budget").ok(), "store");
    ws::ProviderAttemptId reservedId, dispatchedId;
    {
        auto crashed = std::make_unique<ws::ProviderBudgetLedger>(store);
        expect(crashed->openSession("study", costLimit(10'000'000)).ok(), "open session");
        auto r1 = crashed->reserve(worstCase(2'000'000));
        auto r2 = crashed->reserve(worstCase(3'000'000));
        expect(r1.ok() && r2.ok(), "reservations written");
        if (!r1.ok() || !r2.ok()) return;
        reservedId = r1->id;
        dispatchedId = r2->id;
        expect(crashed->markDispatched(dispatchedId).ok(), "dispatched");
        // The process "dies" here: the handle is dropped with both attempts open.
    }
    ws::ProviderBudgetLedger restarted(store);
    auto n = restarted.recoverInterrupted();
    expect(n.ok() && n.value() == 2, "two open attempts recovered");
    auto u = restarted.usage("study");
    expect(u.ok() && u->uncertainAttempts == 2 && u->openAttempts == 0, "recovered as uncertain");
    expect(u.ok() && u->knownCostMicros == 5'000'000, "charged at the worst case");
    auto late = restarted.settle(dispatchedId, ws::Settlement{ws::SettleOutcome::Completed, true, 1, 1, 1, ""});
    expect(!late.ok() && late.error().code == "ws.budget.state", "an uncertain attempt is never settled again");
    // The room left is 5 USD: a 5.000001 USD worst case is refused, 5 USD fits.
    expect(!restarted.reserve(worstCase(5'000'001)).ok(), "room W-1 refused after recovery");
    expect(restarted.reserve(worstCase(5'000'000)).ok(), "exact room admitted after recovery");
}


// ---- MG-1079b ----------------------------------------------------------------------------------------------------
const char* kGoodProfile = R"({"schema":"mg.budget_profile/1","profile_id":"study-400","combined_cap_usd":"400",)"
                           R"("shares":{"study":{"cap_usd":"299.5","owner_only":false},"reserve":{"cap_usd":"100.5","owner_only":true}},)"
                           R"("end_utc":"2027-01-31T04:59:00Z","opening_balance_usd":"0","key_labels":["s1","s2"],)"
                           R"("ledger_name":"study-400-ledger.jsonl","album_bible_max_tokens":8192})";

std::string withField(const std::string& key, const std::string& value) {
    // Replaces the value of one top-level field of the good profile (the field's text up to the next top-level comma).
    std::string s = kGoodProfile;
    const std::string k = "\"" + key + "\":";
    const auto a = s.find(k);
    if (a == std::string::npos) return s.substr(0, s.size() - 1) + ",\"" + key + "\":" + value + "}";
    std::size_t b = a + k.size();
    int depth = 0;
    bool inStr = false;
    for (; b < s.size(); ++b) {
        const char c = s[b];
        if (inStr) { if (c == '"') inStr = false; continue; }
        if (c == '"') inStr = true;
        else if (c == '{' || c == '[') ++depth;
        else if ((c == '}' || c == ']') && depth > 0) --depth;
        else if ((c == ',' || c == '}') && depth == 0) break;
    }
    return s.substr(0, a + k.size()) + value + s.substr(b);
}
std::string without(const std::string& key) {
    std::string s = withField(key, "0");
    const auto a = s.find("\"" + key + "\":0");
    std::size_t len = key.size() + 4;
    if (s[a - 1] == ',') return s.erase(a - 1, len + 1);
    return s.erase(a, len + (s[a + len] == ',' ? 1 : 0));
}

void profileParseCase() {
    auto good = ai::parseBudgetProfile(kGoodProfile);
    expect(good.ok(), "good profile accepted: " + (good.ok() ? std::string() : good.error().message));
    if (good.ok()) {
        const auto& p = good.value();
        expect(p.combinedCapMicros == 400'000'000 && p.shares.size() == 2 && p.shares.at("reserve").ownerOnly &&
                   p.shares.at("reserve").capMicros == 100'500'000 && p.albumBibleMaxTokens == 8192 && p.keyLabels.size() == 2 &&
                   p.sha256.size() == 64 && p.endMillis > 0,
               "good profile values");
    }
    auto noAlbum = ai::parseBudgetProfile(without("album_bible_max_tokens"));
    expect(noAlbum.ok() && !noAlbum.value().albumBibleMaxTokens, "album limit optional");
    struct Bad { const char* name; std::string text; const char* field; };
    const std::vector<Bad> bad = {
        {"not json", "{", "json"},
        {"duplicate key", std::string(kGoodProfile).substr(0, std::string(kGoodProfile).size() - 1) + R"(,"profile_id":"x"})", "json"},
        {"array", "[]", "json"},
        {"wrong schema", withField("schema", R"("mg.budget_profile/2")"), "schema"},
        {"unknown field", withField("extra", "1"), "unknown field extra"},
        {"missing field", without("end_utc"), "end_utc"},
        {"bad profile id", withField("profile_id", R"("a b")"), "profile_id"},
        {"long profile id", withField("profile_id", "\"" + std::string(65, 'a') + "\""), "profile_id"},
        {"combined cap 0", withField("combined_cap_usd", R"("0")"), "combined_cap_usd"},
        {"combined cap above 1000", withField("combined_cap_usd", R"("1000.000001")"), "combined_cap_usd"},
        {"combined cap a number", withField("combined_cap_usd", "400"), "combined_cap_usd"},
        {"seven fraction digits", withField("combined_cap_usd", R"("400.0000001")"), "combined_cap_usd"},
        {"no shares", withField("shares", "{}"), "shares"},
        {"nine shares", withField("shares", R"({"a":{"cap_usd":"1","owner_only":false},"b":{"cap_usd":"1","owner_only":false},"c":{"cap_usd":"1","owner_only":false},"d":{"cap_usd":"1","owner_only":false},"e":{"cap_usd":"1","owner_only":false},"f":{"cap_usd":"1","owner_only":false},"g":{"cap_usd":"1","owner_only":false},"h":{"cap_usd":"1","owner_only":false},"i":{"cap_usd":"1","owner_only":false}})"), "shares"},
        {"bad share name", withField("shares", R"({"Study":{"cap_usd":"1","owner_only":false}})"), "shares.Study"},
        {"share cap 0", withField("shares", R"({"s":{"cap_usd":"0","owner_only":false}})"), "shares.s"},
        {"share owner_only not bool", withField("shares", R"({"s":{"cap_usd":"1","owner_only":"yes"}})"), "shares.s"},
        {"share unknown field", withField("shares", R"({"s":{"cap_usd":"1","owner_only":false,"x":1}})"), "shares.s"},
        {"caps above combined", withField("shares", R"({"s":{"cap_usd":"300","owner_only":false},"t":{"cap_usd":"100.000001","owner_only":false}})"), "shares"},
        {"bad end", withField("end_utc", R"("2027-01-31 04:59")"), "end_utc"},
        {"negative opening", withField("opening_balance_usd", R"("-1")"), "opening_balance_usd"},
        {"no labels", withField("key_labels", "[]"), "key_labels"},
        {"six labels", withField("key_labels", R"(["a","b","c","d","e","f"])"), "key_labels"},
        {"label like a key", withField("key_labels", R"(["sk-fake"])"), "key_labels"},
        {"duplicate label", withField("key_labels", R"(["a","a"])"), "key_labels"},
        {"ledger name with separator", withField("ledger_name", R"("a/b")"), "ledger_name"},
        {"ledger name dotdot", withField("ledger_name", R"("..")"), "ledger_name"},
        {"album 1023", withField("album_bible_max_tokens", "1023"), "album_bible_max_tokens"},
        {"album 32001", withField("album_bible_max_tokens", "32001"), "album_bible_max_tokens"},
    };
    for (const Bad& b : bad) {
        auto r = ai::parseBudgetProfile(b.text);
        const bool ok = !r.ok() && r.error().code == "budget.profile_invalid" && r.error().message.rfind(b.field, 0) == 0;
        expect(ok, std::string("malformed class '") + b.name + "' refused naming " + b.field + " (got " +
                       (r.ok() ? std::string("ok") : r.error().code + " " + r.error().message) + ")");
    }
    std::printf("profile_parse: %zu malformed classes\n", bad.size());
}

std::string openingLine(const std::string& share, const std::string& sha) {
    return R"({"schema":"mg.share_opening/1","share":")" + share + R"(","profile_sha256":")" + sha +
           R"(","owner_quote":"FAKE owner quote for a test","quoted_utc":"2026-12-10T12:00:00Z","recorded_utc":"2026-12-10T12:01:00Z"})";
}

void shareOpenCase() {
    auto p = ai::parseBudgetProfile(kGoodProfile);
    if (!p.ok()) { expect(false, "good profile"); return; }
    const auto& prof = p.value();
    const std::string other(64, 'a');
    expect(codeOf(ai::checkShareOpen(prof, "study", {})) == "ok", "ordinary share open without entries");
    expect(codeOf(ai::checkShareOpen(prof, "reserve", {})) == "budget.owner_only_share", "owner-only closed without entries");
    expect(codeOf(ai::checkShareOpen(prof, "nope", {})) == "usage.share", "unknown share");
    auto led = ai::parseShareOpenings(openingLine("reserve", prof.sha256) + "\r\n\n");
    expect(led.ok() && led.value().size() == 1, "one opening line parsed");
    if (led.ok()) expect(codeOf(ai::checkShareOpen(prof, "reserve", led.value())) == "ok", "owner-only opened for this sha");
    auto otherSha = ai::parseShareOpenings(openingLine("reserve", other));
    if (otherSha.ok()) expect(codeOf(ai::checkShareOpen(prof, "reserve", otherSha.value())) == "budget.owner_only_share", "other sha stays closed");
    auto otherShare = ai::parseShareOpenings(openingLine("study", prof.sha256));
    if (otherShare.ok()) expect(codeOf(ai::checkShareOpen(prof, "reserve", otherShare.value())) == "budget.owner_only_share", "other share stays closed");
    // Editing the profile changes its sha and closes the share again.
    auto edited = ai::parseBudgetProfile(withField("opening_balance_usd", R"("1")"));
    if (edited.ok() && led.ok()) expect(codeOf(ai::checkShareOpen(edited.value(), "reserve", led.value())) == "budget.owner_only_share", "edited profile closes");
    std::string emptyQuote = openingLine("reserve", prof.sha256);
    emptyQuote.replace(emptyQuote.find("FAKE owner quote for a test"), 27, "");
    const std::vector<std::string> badLines = {"not json", openingLine("reserve", "ABC"), openingLine("Reserve", prof.sha256),
                                               R"({"schema":"mg.share_opening/1","share":"reserve"})", emptyQuote};
    for (const std::string& badLine : badLines) {
        auto r = ai::parseShareOpenings(openingLine("study", prof.sha256) + "\n" + badLine + "\n");
        expect(!r.ok() && r.error().code == "budget.profile_invalid" && r.error().message.rfind("ledger: line 2", 0) == 0,
               "malformed ledger line refused: " + badLine.substr(0, 40));
    }
    std::string many;
    for (int i = 0; i < 10000; ++i) many += openingLine("study", other) + "\n";
    auto big = ai::parseShareOpenings(many);
    expect(big.ok() && big.value().size() == 10000, "10,000-line ledger");
    // Key-ring hard stop from a profile end (FR-005).
    std::string now = "2026-12-20T00:00:00.000Z";
    ai::KeyRingSession s(ai::KeyRingLedger{}, [](const ai::KeyRingLedger&) { return okStatus(); }, {}, {}, [&now] { return now; });
    expect(codeOf(s.checkHardStop()) == "keyring.hard_stop", "compiled hard stop passed on 2026-12-20");
    s.setHardStop(prof.endUtc, "2027-01-30 23:59 EST");
    expect(codeOf(s.checkHardStop()) == "ok", "profile end not reached on 2026-12-20");
    now = "2027-01-31T04:59:00.000Z";
    const Status st = s.checkHardStop();
    expect(codeOf(st) == "keyring.hard_stop" && st.error().message.find("2027-01-30 23:59 EST") != std::string::npos,
           "profile end reached, named in the message");
}

// ---------------- MG-1363 rate_limit_arm_wait ----------------
class FakeClock : public ai::BudgetClock {
public:
    std::int64_t now = 1'000'000;
    bool cancelOnSleep = false;
    std::int64_t nowMs() override { return now; }
    bool sleepMs(std::int64_t ms, const std::atomic<bool>&) override {
        if (cancelOnSleep) return false;
        now += ms;
        return true;
    }
};

// Loopback stand-in: 429 with the given retry-after on the first request, then an answer; counts every request.
class Loopback : public ai::ModelProvider {
public:
    explicit Loopback(int retryAfterMs) : retryAfterMs_(retryAfterMs) {}
    int requests = 0;
    std::string name() const override { return "loopback"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::offlineCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        ++requests;
        ai::StructuredResponse out;
        out.isMock = true;
        out.model = r.model;
        if (requests == 1) {
            out.failure = ai::makeFailure(ai::FailureKind::RateLimited, "http.429", "rate limited", 429, retryAfterMs_);
            return out;
        }
        out.ok = true;
        out.text = "{}";
        out.stopReason = ai::StopReason::EndTurn;
        out.usage.reported = true;
        out.usage.outputTokens = 5;
        return out;
    }

private:
    int retryAfterMs_;
};

ai::StructuredRequest armRequest() {
    ai::StructuredRequest r;
    r.model = "claude-test";
    r.system = "s";
    r.turns.push_back(ai::ChatTurn{"user", "cell", {}, {}});
    r.maxTokens = 100;
    return r;
}

ai::KeyRingLedger twoKeys() {
    ai::KeyRingLedger l;
    for (const char* label : {"k1", "k2"}) {
        (void)ai::addKey(l, label);
        l.find(label)->terms = ai::KeyTerms{"2026-11-01", "test fixture terms", "2026-12-18T00:00:00.000Z"};
    }
    return l;
}

// Plants under the arm: PF-3 sends the request again after its 429; PF-4 reports the 429 as a spend refusal, which is what
// makes the key ring move on.
enum class ArmPlant { None, Replay, RolloverTrigger };
class PlantLayer : public ai::ModelProvider {
public:
    PlantLayer(ai::ModelProvider& inner, ArmPlant plant) : inner_(inner), plant_(plant) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        auto out = inner_.send(r);
        if (out.ok || out.failure.kind != ai::FailureKind::RateLimited) return out;
        if (plant_ == ArmPlant::Replay) (void)inner_.send(r);
        if (plant_ == ArmPlant::RolloverTrigger) out.failure.kind = ai::FailureKind::SpendLimit;
        return out;
    }

private:
    ai::ModelProvider& inner_;
    ArmPlant plant_;
};

struct ArmRun {
    int requests = 0;
    std::vector<ai::AttemptRecord> attempts;
    std::string summary;
    std::int64_t clockAfter = 0;
    std::string activeAfter;
    std::size_t rollovers = 0;
    bool secondOk = false;
    std::string secondCode;
    bool thirdOk = false;
    std::int64_t pauseMs = 0;  // MG-4822: told after the 429, before the next send
};

// No automatic resend (maxRetries 0); `hold` sets the MG-1363 option. Two sends: the 429 and the arm's next send.
ArmRun runArm(bool hold, int retryAfterMs, bool cancelDuringHold = false, ArmPlant plant = ArmPlant::None, std::int64_t maxDurationMs = 0,
              std::int64_t laterMs = 0) {
    Loopback wire(retryAfterMs);
    ai::KeyRingSession session(twoKeys(), [](const ai::KeyRingLedger&) { return okStatus(); }, {}, {}, [] { return std::string("2026-12-06T00:00:00.000Z"); });
    session.setCredentialCheck([](const std::string&) { return true; });
    ai::PriceTable prices;
    ai::ModelPrice mp;
    mp.model = "claude-test";
    mp.inputPerMTok = 0.0;
    mp.outputPerMTok = 1.0;
    (void)prices.set(mp);
    PlantLayer planted(wire, plant);
    ai::KeyRolloverProvider ring(planted, session, prices);
    FakeClock clock;
    ai::BudgetLimits limits;
    limits.maxDurationMs = maxDurationMs;
    ai::BudgetedProvider arm(ring, limits, prices, {}, &clock);
    ai::RetryPolicy policy;
    policy.maxRetries = 0;
    policy.holdNextAfterRateLimit = hold;
    arm.setRetryPolicy(policy);
    ArmRun out;
    const auto first = arm.send(armRequest());
    expect(!first.ok && (plant == ArmPlant::RolloverTrigger || first.failure.kind == ai::FailureKind::RateLimited), "arm: the 429 comes back to the caller");
    out.requests = wire.requests;
    out.pauseMs = arm.pauseBeforeNextMs();
    if (cancelDuringHold) clock.cancelOnSleep = true;
    const auto second = arm.send(armRequest());
    out.secondOk = second.ok;
    out.secondCode = second.failure.code;
    out.requests = wire.requests;
    if (cancelDuringHold) {  // the person sends again after the cancel
        clock.cancelOnSleep = false;
        out.thirdOk = arm.send(armRequest()).ok;
    }
    if (laterMs > 0) {  // MG-4822: time passes, then the person sends again
        clock.now += laterMs;
        out.thirdOk = arm.send(armRequest()).ok;
        out.requests = wire.requests;
    }
    out.attempts = arm.ledger().attempts();
    out.summary = arm.ledger().summary();
    out.clockAfter = clock.now - 1'000'000;
    out.activeAfter = session.activeLabel();
    out.rollovers = session.snapshot().rollovers.size();
    return out;
}

// The pause is looked at with the request limit: with no request left nobody waits for a refusal, also when the last one is used up
// by another connection during the wait. A person who may allow one more request (the approver) still waits.
void pauseAsksTheRequestLimit() {
    struct Arm {
        Loopback wire{1500};
        FakeClock clock;
        ai::BudgetedProvider budget;
        Arm(int maxRequests, std::shared_ptr<ai::SpendCount> count, ai::OverCapApprover approver = {})
            : budget(wire, limitsOf(maxRequests), {}, std::move(approver), &clock) {
            ai::RetryPolicy policy;
            policy.maxRetries = 0;
            policy.holdNextAfterRateLimit = true;
            budget.setRetryPolicy(policy);
            budget.shareCount(std::move(count));
        }
        static ai::BudgetLimits limitsOf(int maxRequests) {
            ai::BudgetLimits l;
            l.maxRequests = maxRequests;
            return l;
        }
    };
    {
        auto count = std::make_shared<ai::SpendCount>();
        Arm used(1, count);
        (void)used.budget.send(armRequest());
        expect(used.budget.pauseBeforeNextMs() == 0, "no request left: no pause is named before the refusal");
        const auto r = used.budget.send(armRequest());
        expect(!r.ok && r.failure.code == "budget.requests" && used.wire.requests == 1 && used.clock.now == 1'000'000,
               "no request left: refused at once, nothing sent (" + r.failure.code + ")");
        expect(count->totals().requestsSent == 1, "no request left: one request is booked, not two");
    }
    {
        auto count = std::make_shared<ai::SpendCount>();
        Arm waits(2, count), other(2, count);
        (void)waits.budget.send(armRequest());
        expect(waits.budget.pauseBeforeNextMs() == 1500, "one request left: the pause is named");
        waits.clock.now += 500;
        (void)other.budget.send(armRequest());
        expect(waits.budget.pauseBeforeNextMs() == 0, "the last request is used up during the wait: the wait ends");
        const auto r = waits.budget.send(armRequest());
        expect(!r.ok && r.failure.code == "budget.requests" && waits.wire.requests == 1 && count->totals().requestsSent == 2,
               "the last request is used up during the wait: nothing sent, nothing booked (" + r.failure.code + ")");
    }
    {
        Arm asks(1, std::make_shared<ai::SpendCount>(), [](const ai::OverCapRequest&) { return true; });
        (void)asks.budget.send(armRequest());
        expect(asks.budget.pauseBeforeNextMs() == 1500, "no request left, but a person can allow one more: the pause is named");
    }
}

void rateLimitArmWaitCase() {
    pauseAsksTheRequestLimit();
    // Hold on: 1 request for the 429 (kept as sent, arm_wait 1500), the next send after 1500 ms, no key rollover.
    {
        const auto r = runArm(true, 1500);
        expect(r.requests == 2, "hold: the loopback saw the 429 request once and the next send once (got " + std::to_string(r.requests) + ")");
        expect(r.attempts.size() == 2, "hold: two attempts");
        if (r.attempts.size() == 2) {
            expect(r.attempts[0].sent && r.attempts[0].failureCode == "http.429", "hold: the 429 attempt is kept as sent");
            expect(r.attempts[0].armWaitMs == 1500, "hold: arm wait 1500 ms recorded (got " + std::to_string(r.attempts[0].armWaitMs) + ")");
            expect(r.attempts[1].waitBeforeMs == 1500 && r.attempts[1].retryIndex == 0, "hold: the next send waited 1500 ms and is a new call");
            expect(r.attempts[1].armWaitMs == -1, "hold: the answered attempt has no arm wait");
        }
        expect(r.clockAfter == 1500, "hold: the fake clock advanced 1500 ms (got " + std::to_string(r.clockAfter) + ")");
        expect(r.summary.find("failure=http.429 arm_wait=1500") != std::string::npos, "hold: the ledger line shows arm_wait=1500");
        expect(r.activeAfter == "k1" && r.rollovers == 0, "hold: no key rollover on a 429");
        expect(r.secondOk, "hold: the next send is answered");
    }
    // Hold off (maxRetries 0 as today): nothing recorded, no wait, no arm_wait text.
    {
        const auto r = runArm(false, 1500);
        expect(r.requests == 2, "no hold: two requests (the 429 is not resent)");
        if (r.attempts.size() == 2) {
            expect(r.attempts[0].armWaitMs == -1 && r.attempts[1].waitBeforeMs == 0, "no hold: no arm wait and no wait");
        }
        expect(r.clockAfter == 0, "no hold: the clock did not move");
        expect(r.summary.find("arm_wait") == std::string::npos, "no hold: no arm_wait in the ledger text");
        expect(r.activeAfter == "k1" && r.rollovers == 0, "no hold: no key rollover");
    }
    // No retry-after header: the arm wait is 0.
    {
        const auto r = runArm(true, -1);
        expect(!r.attempts.empty() && r.attempts[0].armWaitMs == 0 && !r.attempts[0].armWaitGiven, "no header: arm wait 0, marked as not given");
        expect(r.summary.find("arm_wait=0(no retry-after)") != std::string::npos, "no header: the ledger line says that no wait was named");
        expect(r.clockAfter == 0, "no header: no wait");
    }
    // A retry-after of 0 is a wait the provider named.
    {
        const auto r = runArm(true, 0);
        expect(!r.attempts.empty() && r.attempts[0].armWaitMs == 0 && r.attempts[0].armWaitGiven, "retry-after 0: arm wait 0, given");
        expect(r.summary.find("arm_wait=0") != std::string::npos && r.summary.find("no retry-after") == std::string::npos, "retry-after 0: the ledger line says 0");
    }
    // Cancellation during the hold: nothing more is sent.
    {
        const auto r = runArm(true, 1500, true);
        expect(r.requests == 1, "cancel during hold: only the 429 request was seen (got " + std::to_string(r.requests) + ")");
        expect(!r.secondOk && r.secondCode == "budget.cancelled", "cancel during hold: budget.cancelled");
        // The cancel does not use the hold up: the send after it still waits out the 1500 ms.
        expect(r.thirdOk && r.clockAfter == 1500 && r.attempts.size() == 3 && r.attempts[2].waitBeforeMs == 1500,
               "cancel during hold: the next send still waits 1500 ms (clock moved " + std::to_string(r.clockAfter) + ")");
    }
    // A hold that ends after the session time limit is refused at once: nothing is sent and nothing is waited.
    {
        const auto r = runArm(true, 1500, false, ArmPlant::None, 1000);
        expect(r.requests == 1 && !r.secondOk && r.secondCode == "budget.pace" && r.clockAfter == 0,
               "hold past the session time: refused with budget.pace, nothing sent (got " + r.secondCode + ")");
        expect(r.attempts.size() == 2 && !r.attempts[1].sent, "hold past the session time: recorded as not sent");
        const auto fits = runArm(true, 1500, false, ArmPlant::None, 2000);
        expect(fits.secondOk && fits.clockAfter == 1500, "hold within the session time: waited and sent");
    }
    // MG-4822: a wait above the policy's longest retry wait (60 s) is refused at once; the hold stays until its time has passed.
    {
        const auto r = runArm(true, 90'000);
        expect(r.requests == 1 && !r.secondOk && r.secondCode == ai::kRateLimitWaitCode && r.clockAfter == 0,
               "long wait: refused at once, nothing sent (got " + r.secondCode + ", clock moved " + std::to_string(r.clockAfter) + ")");
        expect(r.attempts.size() == 2 && !r.attempts[1].sent, "long wait: recorded as not sent");
        const auto passed = runArm(true, 90'000, false, ArmPlant::None, 0, 90'000);
        expect(!passed.secondOk && passed.thirdOk && passed.requests == 2, "long wait: sent after the time has passed");
        const auto rest = runArm(true, 90'000, false, ArmPlant::None, 0, 40'000);
        expect(r.pauseMs == 0 && runArm(false, 1500).pauseMs == 0 && runArm(true, 1500).pauseMs == 1500,
               "the pause before the next request is told before it is sent; 0 when it would be refused or is not kept");
        expect(rest.thirdOk && rest.clockAfter == 90'000, "long wait: what is left (50 s) is waited out, not forgotten");
        const auto exact = runArm(true, 60'000);
        expect(exact.secondOk && exact.clockAfter == 60'000, "a wait of exactly 60 s is waited out");
    }
    // PF-3 and PF-4 (plants): the counts checked above see a resend after the 429 and a rollover on it.
    {
        expect(runArm(true, 1500, false, ArmPlant::Replay).requests == 3, "PF-3: a resend after the 429 is seen as a third request");
        const auto r = runArm(true, 1500, false, ArmPlant::RolloverTrigger);
        expect(r.rollovers == 1 && r.activeAfter == "k2", "PF-4: a 429 treated as a spend refusal is seen as a key rollover");
    }
}


// ---------------- MG-4650: the song span ----------------
namespace song_span {
using namespace mg::ws;

struct Faults {
    bool budgets = false, events = false;
    std::optional<ws::BudgetId> attemptsOf;
};
class FaultTransaction final : public ws::StoreTransaction {
public:
    FaultTransaction(std::unique_ptr<ws::StoreTransaction> in, const Faults& f) : in_(std::move(in)), f_(f) {}
    mg::Result<std::optional<ws::WorkspaceRecord>> workspace() override { return in_->workspace(); }
    mg::Result<std::vector<ws::BranchRecord>> branches() override { return in_->branches(); }
    mg::Status whole() override { return in_->whole(); }
    mg::Result<std::optional<ws::RevisionRecord>> revision(const ws::RevisionId& id) override { return in_->revision(id); }
    mg::Result<std::optional<ws::CheckpointRecord>> latestCheckpoint(const ws::BranchId& b) override { return in_->latestCheckpoint(b); }
    mg::Result<std::vector<ws::CheckpointRecord>> draftCheckpoints(const ws::BranchId& b, std::size_t limit) override { return in_->draftCheckpoints(b, limit); }
    mg::Result<std::uint64_t> maxSequence() override { return in_->maxSequence(); }
    mg::Result<std::vector<ws::EventRecord>> events(std::size_t limit) override {
        if (f_.events) return Error{"ws.store.io", "the events cannot be read"};
        return in_->events(limit);
    }
    const ws::BlobStore& blobs() override { return in_->blobs(); }
    ws::BlobStore& writeBlobs() override { return in_->writeBlobs(); }
    mg::Status insertWorkspace(const ws::WorkspaceRecord& w) override { return in_->insertWorkspace(w); }
    mg::Status insertBranch(const ws::BranchRecord& b) override { return in_->insertBranch(b); }
    mg::Status setBranchHead(const ws::BranchId& b, const ws::RevisionId& h) override { return in_->setBranchHead(b, h); }
    mg::Status insertRevision(const ws::RevisionRecord& r) override { return in_->insertRevision(r); }
    mg::Status insertCheckpoint(const ws::CheckpointRecord& c) override { return in_->insertCheckpoint(c); }
    mg::Status appendEvent(const ws::EventRecord& e) override { return in_->appendEvent(e); }
    mg::Result<std::optional<ws::WorkspaceSessionRecord>> session(const ws::SessionId& id) override { return in_->session(id); }
    mg::Result<std::optional<ws::TaskRecord>> task(const ws::TaskId& id) override { return in_->task(id); }
    mg::Result<std::optional<ws::CandidateRecord>> candidate(const ws::CandidateId& id) override { return in_->candidate(id); }
    mg::Result<std::optional<ws::ProposalRecord>> proposal(const ws::ProposalId& id) override { return in_->proposal(id); }
    mg::Result<std::vector<ws::DecisionRecord>> decisions(std::size_t limit) override { return in_->decisions(limit); }
    mg::Status insertSession(const ws::WorkspaceSessionRecord& s) override { return in_->insertSession(s); }
    mg::Status insertTask(const ws::TaskRecord& t) override { return in_->insertTask(t); }
    mg::Status insertCandidate(const ws::CandidateRecord& c) override { return in_->insertCandidate(c); }
    mg::Status insertProposal(const ws::ProposalRecord& p) override { return in_->insertProposal(p); }
    mg::Status insertDecision(const ws::DecisionRecord& d) override { return in_->insertDecision(d); }
    mg::Status setProposalStatus(const ws::ProposalId& id, ws::ProposalStatus e, ws::ProposalStatus n, ws::UtcTime at) override {
        return in_->setProposalStatus(id, e, n, at);
    }
    mg::Result<std::optional<ws::AttemptRecord>> attempt(const ws::AttemptId& id) override { return in_->attempt(id); }
    mg::Result<std::vector<ws::AttemptRecord>> attempts(std::optional<ws::DispatchState> s, std::size_t l) override { return in_->attempts(s, l); }
    mg::Result<std::optional<ws::CandidateRecord>> candidateForAttempt(const ws::AttemptId& id) override { return in_->candidateForAttempt(id); }
    mg::Result<std::vector<ws::ProposalRecord>> proposals(std::optional<ws::ProposalStatus> s, std::size_t l) override { return in_->proposals(s, l); }
    mg::Status insertAttempt(const ws::AttemptRecord& a) override { return in_->insertAttempt(a); }
    mg::Result<std::optional<ws::JournalEntry>> journalEntry(const ws::AttemptId& id) override { return in_->journalEntry(id); }
    mg::Result<std::vector<ws::AttemptRecord>> attemptsForSession(const ws::SessionId& s) override { return in_->attemptsForSession(s); }
    // MG-485/490/491 provider persistence (forwarded unchanged).
    mg::Result<std::optional<ws::ProviderBudgetRecord>> providerBudget(const ws::BudgetId& id) override { return in_->providerBudget(id); }
    mg::Result<std::optional<ws::ProviderBudgetRecord>> sessionBudget(std::string_view l) override { return in_->sessionBudget(l); }
    mg::Result<std::vector<ws::ProviderBudgetRecord>> roleBudgets(const ws::BudgetId& s) override { return in_->roleBudgets(s); }
    mg::Result<std::vector<ws::ProviderBudgetRecord>> sessionBudgets() override {
        if (f_.budgets) return Error{"ws.store.io", "the budgets cannot be read"};
        return in_->sessionBudgets();
    }
    mg::Result<std::optional<ws::ProviderAttemptRecord>> providerAttempt(const ws::ProviderAttemptId& id) override { return in_->providerAttempt(id); }
    mg::Result<std::vector<ws::ProviderAttemptRecord>> providerAttempts(const ws::BudgetId& s) override {
        if (f_.attemptsOf && s == *f_.attemptsOf) return Error{"ws.store.corrupt", "an attempt row cannot be read"};
        return in_->providerAttempts(s);
    }
    mg::Result<std::vector<ws::ProviderAttemptRecord>> openProviderAttempts() override { return in_->openProviderAttempts(); }
    mg::Result<std::optional<ws::ProviderAuditRecord>> providerAudit(std::int64_t seq) override { return in_->providerAudit(seq); }
    mg::Result<std::vector<ws::ProviderAuditRecord>> providerAuditEntries(std::size_t l) override { return in_->providerAuditEntries(l); }
    mg::Result<std::vector<ws::ProviderAuditRecord>> providerAuditForSession(std::string_view l) override { return in_->providerAuditForSession(l); }
    mg::Result<std::vector<ws::ProviderAuditRecord>> providerAuditForResult(std::string_view h) override { return in_->providerAuditForResult(h); }
    mg::Result<bool> candidateExists(const ws::CandidateId& id) override { return in_->candidateExists(id); }
    mg::Result<std::optional<ws::TranscriptSettingsRecord>> transcriptSettings() override { return in_->transcriptSettings(); }
    mg::Result<std::optional<ws::ProviderTranscriptRecord>> transcript(std::int64_t seq) override { return in_->transcript(seq); }
    mg::Result<std::optional<ws::TranscriptInfo>> transcriptForAudit(std::int64_t a) override { return in_->transcriptForAudit(a); }
    mg::Result<std::vector<ws::TranscriptInfo>> transcriptList() override { return in_->transcriptList(); }
    mg::Result<std::vector<std::int64_t>> expiredTranscripts(ws::UtcTime now) override { return in_->expiredTranscripts(now); }
    mg::Status insertProviderBudget(const ws::ProviderBudgetRecord& b) override { return in_->insertProviderBudget(b); }
    mg::Status insertProviderAttempt(const ws::ProviderAttemptRecord& a) override { return in_->insertProviderAttempt(a); }
    mg::Status updateProviderAttempt(const ws::ProviderAttemptRecord& a) override { return in_->updateProviderAttempt(a); }
    mg::Result<std::int64_t> appendProviderAudit(const ws::ProviderAuditRecord& e) override { return in_->appendProviderAudit(e); }
    mg::Status linkProviderAudit(std::int64_t seq, const ws::ResultLink& link, ws::UtcTime at) override { return in_->linkProviderAudit(seq, link, at); }
    mg::Status putTranscriptSettings(const ws::TranscriptSettingsRecord& s) override { return in_->putTranscriptSettings(s); }
    mg::Result<std::int64_t> insertTranscript(const ws::ProviderTranscriptRecord& t) override { return in_->insertTranscript(t); }
    mg::Status eraseTranscript(std::int64_t seq) override { return in_->eraseTranscript(seq); }
    // MG-359 orchestration sessions (forwarded unchanged).
    mg::Result<std::vector<ws::WorkspaceSessionRecord>> sessions() override { return in_->sessions(); }
    mg::Result<std::vector<ws::TaskRecord>> tasks(const ws::SessionId& s) override { return in_->tasks(s); }
    mg::Result<std::vector<ws::TaskDependencyRow>> taskDependencies(const ws::SessionId& s) override { return in_->taskDependencies(s); }
    mg::Result<std::vector<ws::EventRecord>> eventsFor(std::string_view subject) override {
        if (f_.events) return Error{"ws.store.io", "the events cannot be read"};
        return in_->eventsFor(subject);
    }
    mg::Status updateSession(const ws::WorkspaceSessionRecord& s) override { return in_->updateSession(s); }
    mg::Status updateTask(const ws::TaskRecord& t) override { return in_->updateTask(t); }
    mg::Status insertTaskDependency(const ws::TaskDependencyRow& d) override { return in_->insertTaskDependency(d); }
    mg::Status insertJournalEntry(const ws::JournalEntry& e) override { return in_->insertJournalEntry(e); }
    mg::Status updateJournalEntry(const ws::JournalEntry& e) override { return in_->updateJournalEntry(e); }
    mg::Status transitionAttempt(const ws::AttemptId& id, ws::DispatchState e, ws::DispatchState n, const ws::Usage& u, const std::optional<std::string>& h,
                                 ws::UtcTime at) override {
        return in_->transitionAttempt(id, e, n, u, h, at);
    }
    mg::Status setTaskStatus(const ws::TaskId& id, ws::TaskStatus st, const std::string& reason, ws::UtcTime at) override {
        return in_->setTaskStatus(id, st, reason, at);
    }
    mg::Status commit() override { return in_->commit(); }

private:
    std::unique_ptr<ws::StoreTransaction> in_;
    const Faults& f_;
};

class FaultStore final : public ws::WorkspaceStore {
public:
    ws::MemoryWorkspaceStore inner;
    Faults faults;
    mg::Result<std::unique_ptr<ws::StoreReader>> read() override {
        if (faults.budgets || faults.events) return Error{"ws.store.io", "the store cannot be read"};
        return inner.read();
    }
    mg::Result<std::unique_ptr<ws::StoreTransaction>> write() override {
        auto tx = inner.write();
        if (!tx.ok()) return tx.error();
        return std::unique_ptr<ws::StoreTransaction>(std::make_unique<FaultTransaction>(std::move(tx).take(), faults));
    }
    bool readOnly() const override { return inner.readOnly(); }
};

// A clock the test moves: every row gets a time the test chose.
struct Clock {
    std::int64_t ms = 1'800'000'000'000;
    ws::ProviderBudgetLedger::Clock fn() {
        return [this] { return ws::UtcTime{ms}; };
    }
};

constexpr std::int64_t kIn = 1000, kOut = 500, kCost = 100'000;  // one request: 1,500 tokens, 0.10 USD

ws::SongSpan span(const std::string& way = "claude") {
    ws::SongSpan sp;
    sp.way = way;
    sp.requestsPlace = "AI settings (Provider parameters)";
    sp.tokensPlace = "AI settings (Provider parameters)";
    sp.costPlace = "the Provider studio (Cost and budget)";
    return sp;
}
ws::ReservationRequest request(const std::string& label, const std::string& profile, std::optional<ws::SongSpan> sp,
                               std::optional<std::int64_t> cost = kCost) {
    ws::ReservationRequest r;
    r.sessionLabel = label;
    r.role = "composer";
    r.providerProfile = profile;
    r.model = "fake-model";
    r.inputTokens = kIn;
    r.outputTokens = kOut;
    r.costMicros = cost;
    r.span = std::move(sp);
    return r;
}
std::size_t attemptsIn(ws::WorkspaceStore& store, const std::string& label) {
    auto rd = store.read();
    if (!rd.ok()) return 9999;
    auto b = rd.value()->sessionBudget(label);
    if (!b.ok() || !b.value()) return 9999;
    auto a = rd.value()->providerAttempts(b.value()->id);
    return a.ok() ? a.value().size() : 9999;
}
// One earlier window: its own record-only period with `n` completed requests of `profile`.
void earlierWindow(ws::ProviderBudgetLedger& l, Clock& c, const std::string& label, const std::string& profile, int n) {
    expect(l.openSession(label, {}).ok(), "open " + label);
    for (int i = 0; i < n; ++i) {
        c.ms += 1000;
        auto r = l.reserve(request(label, profile, std::nullopt));
        expect(r.ok(), "earlier request in " + label);
        if (!r.ok()) return;
        expect(l.markDispatched(r->id).ok(), "dispatched");
        c.ms += 1000;
        expect(l.settle(r->id, ws::Settlement{ws::SettleOutcome::Completed, true, kIn, kOut, kCost, ""}).ok(), "settled");
    }
}
bool setUp(ws::WorkspaceStore& store) { return ws::WorkspaceService::create(store, "song").ok(); }
const char* kOld1 = "studio 2026-12-27 10:00:00.000Z 0123456789ab";
const char* kOld2 = "studio 2026-12-27 11:00:00.000Z 0123456789ac";
const char* kNow = "studio 2026-12-28 09:00:00.000Z 0123456789ad";

// Two earlier windows sent 2 and 1 requests; the new window has sent nothing. Limit N: a request is admitted while
// 3 + 1 <= N, so N = 3 refuses and N = 4 admits.
void restartCase(const char* dimension) {
    Clock c;
    ws::MemoryWorkspaceStore store;
    expect(setUp(store), "store");
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
    earlierWindow(l, c, kOld1, "claude", 2);
    earlierWindow(l, c, kOld2, "claude:pp_0123456789abcdef", 1);
    expect(l.openSession(kNow, {}).ok(), "the new window's period");
    const std::string dim = dimension;
    auto withLimit = [&](std::int64_t times) {
        ws::SongSpan sp = span();
        if (dim == "requests") sp.maxRequests = times;
        if (dim == "tokens") sp.maxTotalTokens = times * (kIn + kOut);
        if (dim == "cost") sp.maxCostMicros = times * kCost;
        return sp;
    };
    auto refused = l.reserve(request(kNow, "claude", withLimit(3)));
    expect(!refused.ok() && refused.error().code == ws::kSongExceededCode,
           dim + ": the song's 3 earlier requests plus this one go past a limit of 3 (" + (refused.ok() ? std::string("admitted") : refused.error().code) + ")");
    expect(attemptsIn(store, kNow) == 0, dim + ": a refusal reserves nothing");
    if (!refused.ok()) {
        const std::string& m = refused.error().message;
        const std::string name = dim == "requests" ? "request" : dim == "tokens" ? "token" : "cost";
        expect(m.find("your " + name + " limit of") != std::string::npos, dim + ": the sentence names the limit: " + m);
        expect(m.find("this song used") != std::string::npos && m.find("in its studio windows") != std::string::npos,
               dim + ": the sentence names the song's use: " + m);
        expect(m.find("nothing was sent") != std::string::npos, dim + ": nothing was sent: " + m);
        expect(m.find(dim == "cost" ? "the Provider studio (Cost and budget)" : "AI settings (Provider parameters)") != std::string::npos,
               dim + ": the sentence names the page: " + m);
    }
    auto fits = l.reserve(request(kNow, "claude", withLimit(4)));
    expect(fits.ok(), dim + ": room for exactly one more is admitted");
    expect(attemptsIn(store, kNow) == 1 && attemptsIn(store, kOld1) == 2 && attemptsIn(store, kOld2) == 1,
           dim + ": the admitted row is in the new window's own period only");
}

void renewalCase() {
    Clock c;
    ws::MemoryWorkspaceStore store;
    expect(setUp(store), "store");
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
    earlierWindow(l, c, kOld1, "claude", 3);
    // An open reservation from before the renewal still counts, whatever its time.
    c.ms += 1000;
    auto open = l.reserve(request(kOld1, "claude", std::nullopt));
    expect(open.ok(), "an open reservation before the renewal");
    c.ms += 1000;
    expect(l.renewSession(kOld1, kOld2, {}, ws::Actor::user()).ok(), "renewal");
    earlierWindow(l, c, kOld2, "claude", 1);
    expect(l.openSession(kNow, {}).ok(), "the new window's period");
    // Counted since the renewal: 1 completed + 1 open = 2. Limit 3 admits one, then refuses.
    ws::SongSpan sp = span();
    sp.maxRequests = 3;
    auto first = l.reserve(request(kNow, "claude", sp));
    expect(first.ok(), std::string("since the renewal 2 are counted, so one more fits (") + (first.ok() ? "ok" : first.error().message) + ")");
    auto second = l.reserve(request(kNow, "claude", sp));
    expect(!second.ok() && second.error().code == ws::kSongExceededCode, "the next one goes past 3");
    if (!second.ok()) expect(second.error().message.find("since the renewal of") != std::string::npos, "the sentence names the renewal: " + second.error().message);
}

void noRenewalAllCase() {
    Clock c;
    ws::MemoryWorkspaceStore store;
    expect(setUp(store), "store");
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
    earlierWindow(l, c, kOld1, "claude", 2);
    c.ms += 30LL * 24 * 3600 * 1000;  // a month later: time alone never starts the count again
    earlierWindow(l, c, kOld2, "claude", 2);
    expect(l.openSession(kNow, {}).ok(), "the new window's period");
    ws::SongSpan sp = span();
    sp.maxRequests = 4;
    auto r = l.reserve(request(kNow, "claude", sp));
    expect(!r.ok() && r.error().code == ws::kSongExceededCode, "with no renewal every studio period counts");
    if (!r.ok()) expect(r.error().message.find("so far") != std::string::npos, "the sentence says so far: " + r.error().message);
}

void openRowsCase() {
    Clock c;
    ws::MemoryWorkspaceStore store;
    expect(setUp(store), "store");
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
    expect(l.openSession(kOld1, {}).ok(), "open");
    auto a = l.reserve(request(kOld1, "claude", std::nullopt));
    auto b = l.reserve(request(kOld1, "claude", std::nullopt));
    expect(a.ok() && b.ok() && l.markDispatched(b->id).ok(), "one reserved and one sent, no answer");
    expect(l.recoverInterrupted().ok(), "a restart recovers them as uncertain");
    expect(l.openSession(kNow, {}).ok(), "the new window's period");
    ws::SongSpan sp = span();
    sp.maxCostMicros = 2 * kCost;  // both charged at their reservation
    auto r = l.reserve(request(kNow, "claude", sp));
    expect(!r.ok() && r.error().code == ws::kSongExceededCode, "uncertain rows count at their reservation");
}

void unknownCostCase() {
    Clock c;
    ws::MemoryWorkspaceStore store;
    expect(setUp(store), "store");
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
    expect(l.openSession(kOld1, {}).ok(), "open");
    auto a = l.reserve(request(kOld1, "claude", std::nullopt, std::nullopt));
    expect(a.ok() && l.markDispatched(a->id).ok(), "an earlier request with no price");
    expect(l.settle(a->id, ws::Settlement{ws::SettleOutcome::Completed, true, kIn, kOut, std::nullopt, ""}).ok(), "settled, cost unknown");
    expect(l.openSession(kNow, {}).ok(), "the new window's period");
    ws::SongSpan sp = span();
    sp.maxCostMicros = 100 * kCost;
    auto r = l.reserve(request(kNow, "claude", sp));
    expect(!r.ok() && r.error().code == ws::kSongCostUnknownCode, "an earlier unknown cost is never zero under a cost limit");
    if (!r.ok())  // A39: raising the limit does not help here, a new count does
        expect(r.error().message.find("cannot be checked: an earlier request of this song has no known price; nothing was sent. Remove the limit") !=
                       std::string::npos &&
                   r.error().message.find("or choose Start a new count beside it") != std::string::npos &&
                   r.error().message.find("raise it") == std::string::npos,
               "the sentence: " + r.error().message);
    ws::SongSpan noCost = span();
    noCost.maxRequests = 10;
    expect(l.reserve(request(kNow, "claude", noCost)).ok(), "without a cost limit the unknown cost refuses nothing");
    auto thisUnknown = l.reserve(request(kNow, "claude", sp, std::nullopt));
    expect(!thisUnknown.ok() && thisUnknown.error().code == ws::kSongCostUnknownCode, "this request's unknown cost refuses too");
    if (!thisUnknown.ok())  // A39: a price is what helps, or no cost limit
        expect(thisUnknown.error().message.find("this model has no price; nothing was sent. Enter a price") != std::string::npos &&
                   thisUnknown.error().message.find("remove the limit") != std::string::npos &&
                   thisUnknown.error().message.find("raise it") == std::string::npos,
               "the sentence: " + thisUnknown.error().message);
}

void otherWayCase() {
    Clock c;
    ws::MemoryWorkspaceStore store;
    expect(setUp(store), "store");
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
    earlierWindow(l, c, kOld1, "local_compatible", 3);
    earlierWindow(l, c, kOld2, "local_compatible:pp_00000000000000aa", 2);
    expect(l.openSession(kNow, {}).ok(), "the new window's period");
    ws::SongSpan claude = span("claude");
    claude.maxRequests = 1;
    expect(l.reserve(request(kNow, "claude:pp_0123456789abcdef", claude)).ok(), "local requests don't count for Claude");
    ws::SongSpan local = span("local_compatible");
    local.maxRequests = 5;
    auto r = l.reserve(request(kNow, "local_compatible", local));
    expect(!r.ok() && r.error().code == ws::kSongExceededCode, "old and new local rows both count for the local way");
    ws::SongSpan local6 = span("local_compatible");
    local6.maxRequests = 6;
    expect(l.reserve(request(kNow, "local_compatible", local6)).ok(), "the Claude request doesn't count for the local way");
    // A profile that only starts with the way's letters is another way.
    ws::SongSpan claude2 = span("claude");
    claude2.maxRequests = 2;
    expect(l.openSession("studio 2026-12-28 09:30:00.000Z 0123456789ae", {}).ok(), "another period");
    expect(l.reserve(request("studio 2026-12-28 09:30:00.000Z 0123456789ae", "claude_cli", std::nullopt)).ok(), "a claude_cli row");
    expect(l.reserve(request(kNow, "claude", claude2)).ok(), "claude_cli is not the claude way (1 + 1 <= 2)");
}

void oldLabelsCase() {
    Clock c;
    ws::MemoryWorkspaceStore store;
    expect(setUp(store), "store");
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
    earlierWindow(l, c, "studio 2026-12-01T10:00:00Z", "claude", 2);
    earlierWindow(l, c, "campaign night run", "claude", 5);  // another way in, with its own limits
    expect(l.openSession(kNow, {}).ok(), "the new window's period");
    ws::SongSpan sp = span();
    sp.maxRequests = 3;
    expect(l.reserve(request(kNow, "claude", sp)).ok(), "the old label counts (2), a campaign's period doesn't");
    auto r = l.reserve(request(kNow, "claude", sp));
    expect(!r.ok() && r.error().code == ws::kSongExceededCode, "the old label's 2 and this window's 1 fill a limit of 3");
}

void checkSameVerdictCase() {
    Clock c;
    ws::MemoryWorkspaceStore store;
    expect(setUp(store), "store");
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
    earlierWindow(l, c, kOld1, "claude", 2);
    expect(l.openSession(kNow, {}).ok(), "the new window's period");
    ws::SongSpan sp = span();
    sp.maxRequests = 2;
    auto v = l.check(request(kNow, "claude", sp));
    expect(v.ok() && !v->admitted && v->code == ws::kSongExceededCode && v->budget == "song" && v->dimension == "requests",
           "check() gives reserve()'s refusal (song, requests)");
    expect(attemptsIn(store, kNow) == 0, "check() inserts nothing");
    sp.maxRequests = 3;
    auto ok = l.check(request(kNow, "claude", sp));
    expect(ok.ok() && ok->admitted, "check() admits what reserve() admits");
}

void raceCase() {
    for (int t = 0; t < 20; ++t) {
        Clock c;
        ws::MemoryWorkspaceStore store;
        expect(setUp(store), "store");
        {
            ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
            earlierWindow(l, c, kOld1, "claude", 2);
            expect(l.openSession(kNow, {}).ok() && l.openSession(kOld2, {}).ok(), "two windows' periods");
        }
        ws::SongSpan sp = span();
        sp.maxRequests = 3;  // room for exactly one
        std::atomic<int> admitted{0}, refused{0};
        auto racer = [&](const char* label) {
            ws::ProviderBudgetLedger own(store);  // a handle per window
            auto r = own.reserve(request(label, "claude", sp));
            if (r.ok()) ++admitted;
            else if (r.error().code == ws::kSongExceededCode) ++refused;
        };
        std::thread a(racer, kNow), b(racer, kOld2);
        a.join();
        b.join();
        expect(admitted == 1 && refused == 1, "run " + std::to_string(t) + ": two windows with room for one reserve exactly one");
        if (g_fail) return;
    }
}

void manyPeriodsCase() {
    Clock c;
    ws::MemoryWorkspaceStore store;
    expect(setUp(store), "store");
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
    for (int i = 0; i < 1000; ++i) earlierWindow(l, c, "studio 2026-12-27 10:00:00.000Z " + std::to_string(100000000000LL + i), "claude", 1);
    expect(l.openSession(kNow, {}).ok(), "the new window's period");
    ws::SongSpan sp = span();
    sp.maxRequests = 1001;
    const auto t0 = std::chrono::steady_clock::now();
    auto r = l.reserve(request(kNow, "claude", sp));
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    expect(r.ok(), "1,000 earlier periods plus this one fit 1,001");
    expect(ms < 1000, "one reservation over 1,000 periods took " + std::to_string(ms) + " ms (under 1,000)");
    auto over = l.reserve(request(kNow, "claude", sp));
    expect(!over.ok() && over.error().code == ws::kSongExceededCode, "and the next one is refused");
}

void noSpanUnchangedCase() {
    Clock c;
    ws::MemoryWorkspaceStore store;
    expect(setUp(store), "store");
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
    earlierWindow(l, c, kOld1, "claude", 5);
    expect(l.openSession(kNow, {}).ok(), "the new window's period");
    expect(l.reserve(request(kNow, "claude", std::nullopt)).ok(), "without a span nothing changes");
    ws::SongSpan none = span();  // every limit 0: no limit
    expect(l.reserve(request(kNow, "claude", none)).ok(), "a span without limits refuses nothing");
    ws::SongSpan bad = span();
    bad.way = "claude@x";
    bad.maxRequests = 100;
    auto r = l.reserve(request(kNow, "claude", bad));
    expect(!r.ok() && r.error().code == "ws.budget.text", "a span with a bad way is refused as text");
    ws::SongSpan neg = span();
    neg.maxRequests = -1;
    auto n = l.reserve(request(kNow, "claude", neg));
    expect(!n.ok() && n.error().code == "ws.budget.limits", "a negative limit is refused");
    expect(attemptsIn(store, kNow) == 2, "the refused ones reserved nothing");
}

void unreadableCase() {
    Clock c;
    FaultStore store;
    expect(setUp(store.inner), "store");
    ws::BudgetId older;
    {
        ws::ProviderBudgetLedger l(store.inner, ws::processIdGenerator(), c.fn());
        earlierWindow(l, c, kOld1, "claude", 1);
        expect(l.openSession(kNow, {}).ok(), "the new window's period");
        auto rd = store.inner.read();
        older = rd.value()->sessionBudget(kOld1).value()->id;
    }
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
    ws::SongSpan sp = span();
    sp.maxRequests = 100;
    struct Fault {
        const char* what;
        std::function<void()> set;
    };
    const Fault faults[] = {{"an earlier period's rows", [&] { store.faults = {}; store.faults.attemptsOf = older; }},
                            {"the list of periods", [&] { store.faults = {}; store.faults.budgets = true; }},
                            {"the renewals", [&] { store.faults = {}; store.faults.events = true; }}};
    for (const auto& f : faults) {
        f.set();
        auto r = l.reserve(request(kNow, "claude", sp));
        expect(!r.ok() && r.error().code.rfind("ws.store.", 0) == 0,
               std::string(f.what) + " can't be read: the reservation fails with the store's error (" + (r.ok() ? std::string("admitted") : r.error().code) + ")");
        store.faults = {};
        expect(attemptsIn(store.inner, kNow) == 0, std::string(f.what) + ": nothing reserved");
    }
    expect(l.reserve(request(kNow, "claude", sp)).ok(), "readable again: admitted");
}

void adoptedSpanCase() {
    Clock c;
    ws::MemoryWorkspaceStore store;
    expect(setUp(store), "store");
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
    earlierWindow(l, c, kOld1, "claude", 2);
    expect(l.openSession(kNow, {}).ok(), "the new window's period");
    struct Silent final : ai::ModelProvider {
        int sent = 0;
        std::string name() const override { return "stand-in"; }
        bool isMock() const override { return false; }
        ai::ProviderCapabilities capabilities() const override { return {}; }
        ai::StructuredResponse send(const ai::StructuredRequest&) override {
            ++sent;
            ai::StructuredResponse r;
            r.ok = true;
            return r;
        }
    } inner;
    ws::OpenOnUseBudgetPort port([&store]() -> mg::Result<std::shared_ptr<ws::WorkspaceStore>> {
        return std::shared_ptr<ws::WorkspaceStore>(&store, [](ws::WorkspaceStore*) {});
    }, kNow);
    ws::BudgetBinding binding{kNow, "composer", "claude", "fake-model", span()};
    binding.span->maxRequests = 2;
    ws::PersistentBudgetProvider layer(inner, port, binding);
    ai::StructuredRequest req;
    req.model = "fake-model";
    req.maxTokens = 10;
    req.turns.push_back(ai::ChatTurn{"user", "x", {}, {}});
    const ws::ReservationRequest ahead = layer.reservationFor(req);
    expect(ahead.span.has_value() && ahead.span->maxRequests == 2, "a reservation made ahead of an explicit send carries the span");
    auto r = l.reserve(ahead);
    expect(!r.ok() && r.error().code == ws::kSongExceededCode, "and is refused over the song's limit");
    auto sent = layer.send(req);
    expect(!sent.ok && sent.failure.code == "budget.persistent_refused" && inner.sent == 0, "the layer refuses too and sends nothing");
    expect(sent.failure.message.find("workspace provider budget:") == std::string::npos && sent.failure.message.find("this song used") != std::string::npos,
           "the person reads the ledger's sentence unchanged: " + sent.failure.message);
}

// FR-014 (ruling 480): weeks of paid requests before the start of the count don't count; the first request after it goes.
void oldHistoryCase() {
    Clock c;
    ws::MemoryWorkspaceStore store;
    expect(setUp(store), "store");
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
    earlierWindow(l, c, kOld1, "claude", 60);  // weeks of history, more than the default 50
    c.ms += 14LL * 24 * 3600 * 1000;
    expect(l.openSession(kNow, {}).ok(), "the new window's period");
    ws::SongSpan sp = span();
    sp.maxRequests = 50;
    sp.countFrom = ws::UtcTime{c.ms};  // the first check after the update
    c.ms += 1000;
    auto first = l.reserve(request(kNow, "claude", sp));
    expect(first.ok(), std::string("the history before the count's start doesn't count (") + (first.ok() ? "ok" : first.error().message) + ")");
    sp.maxRequests = 1;
    auto second = l.reserve(request(kNow, "claude", sp));
    expect(!second.ok() && second.error().code == ws::kSongExceededCode, "the requests after the start count");
    if (!second.ok()) {
        const std::string& m = second.error().message;
        expect(m.find("(this song used 1 in its studio windows since " + ws::formatUtc(*sp.countFrom).substr(0, 10)) != std::string::npos,
               "the sentence names the start of the count: " + m);
    }
}

// FR-014/FR-016 (ruling 481): the person's Start a new count, stored in the song, frees what came before it, once; an agent may
// not press it; another song's ledger is unchanged; a clock behind it never makes room.
void newCountThisSongCase() {
    Clock c;
    ws::MemoryWorkspaceStore store, other;
    expect(setUp(store) && setUp(other), "stores");
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
    ws::ProviderBudgetLedger lo(other, ws::processIdGenerator(), c.fn());
    const ws::UtcTime kept{c.ms};
    earlierWindow(l, c, kOld1, "claude", 2);
    earlierWindow(lo, c, kOld1, "claude", 2);
    expect(l.openSession(kNow, {}).ok() && lo.openSession(kNow, {}).ok(), "the new windows' periods");
    ws::SongSpan sp = span();
    sp.maxRequests = 2;
    sp.countFrom = kept;
    auto refused = l.reserve(request(kNow, "claude", sp));
    expect(!refused.ok() && refused.error().code == ws::kSongExceededCode, "the 2 requests after the kept moment count");
    auto agent = l.startNewSongCount(kNow, ws::Actor::agent("composer"));
    expect(!agent.ok() && agent.error().code == "ws.budget.not_permitted", "only the person starts a new count");
    expect(!l.reserve(request(kNow, "claude", sp)).ok(), "an agent's try made no room");
    c.ms += 1000;
    auto pressed = l.startNewSongCount(kNow, ws::Actor::user());
    expect(pressed.ok(), std::string("the person starts a new count (") + (pressed.ok() ? "ok" : pressed.error().message) + ")");
    c.ms += 1000;
    expect(l.reserve(request(kNow, "claude", sp)).ok() && l.reserve(request(kNow, "claude", sp)).ok(), "room for the limit again");
    auto third = l.reserve(request(kNow, "claude", sp));
    expect(!third.ok() && third.error().code == ws::kSongExceededCode, "once: the requests after the new count count");
    if (!third.ok())
        expect(third.error().message.find("(this song used 2 in its studio windows since you started a new count on ") != std::string::npos,
               "the sentence names the new count: " + third.error().message);
    auto elsewhere = lo.reserve(request(kNow, "claude", sp));
    expect(!elsewhere.ok() && elsewhere.error().code == ws::kSongExceededCode, "another song's count did not start again");
    c.ms -= 3600'000;  // the clock set back an hour, behind the new count
    // Ruling 484: the press counts by its place in the song's record, so the requests after it still count and nothing makes room.
    auto behind = l.reserve(request(kNow, "claude", sp));
    expect(!behind.ok() && behind.error().code == ws::kSongExceededCode,
           std::string("a clock behind the new count never makes room (") + (behind.ok() ? std::string("admitted") : behind.error().code) + ")");
}

// FR-004 with FR-014: a reservation still open from before the start counts whatever its time.
void openBeforeStartCase() {
    Clock c;
    ws::MemoryWorkspaceStore store;
    expect(setUp(store), "store");
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
    expect(l.openSession(kOld1, {}).ok(), "open");
    auto open = l.reserve(request(kOld1, "claude", std::nullopt));
    expect(open.ok() && l.markDispatched(open->id).ok(), "sent, no answer yet");
    c.ms += 1000;
    expect(l.openSession(kNow, {}).ok(), "the new window's period");
    ws::SongSpan sp = span();
    sp.maxRequests = 1;
    sp.countFrom = ws::UtcTime{c.ms};
    c.ms += 1000;
    auto r = l.reserve(request(kNow, "claude", sp));
    expect(!r.ok() && r.error().code == ws::kSongExceededCode, "the open reservation from before the start still counts");
}

// FR-015: every refusal by the song's total names the page and the way out, in the words of the control.
void wayOutCase() {
    Clock c;
    ws::MemoryWorkspaceStore store;
    expect(setUp(store), "store");
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
    earlierWindow(l, c, kOld1, "claude", 1);
    expect(l.openSession(kNow, {}).ok(), "the new window's period");
    for (const char* dim : {"requests", "tokens", "cost", "cost_unknown"}) {
        ws::SongSpan sp = span();
        sp.countFrom = ws::UtcTime{1};
        const std::string d = dim;
        if (d == "requests") sp.maxRequests = 1;
        if (d == "tokens") sp.maxTotalTokens = kIn + kOut;
        if (d == "cost" || d == "cost_unknown") sp.maxCostMicros = kCost;
        auto r = l.reserve(request(kNow, "claude", sp, d == "cost_unknown" ? std::nullopt : std::optional<std::int64_t>(kCost)));
        expect(!r.ok(), d + ": refused");
        if (r.ok()) continue;
        const std::string page = d == "requests" || d == "tokens" ? "AI settings (Provider parameters)" : "the Provider studio (Cost and budget)";
        // A39: with no price, raising the limit or a new count does not help; a price or no limit does.
        const std::string way = d == "cost_unknown" ? std::string("nothing was sent. Enter a price, or remove the limit, in ") + page
                                                    : "The limit is set in " + page + "; raise it there, or choose Start a new count beside it to count this song again from 0";
        expect(r.error().message.find(way) != std::string::npos, d + ": the way out: " + r.error().message);
        expect(r.error().message.find("open the studio again") == std::string::npos, d + ": no restart advice");
    }
}

// Ruling 480 (3, 4): a start that can't be read, or a clock behind it, refuses with the cause and reserves nothing.
void countUnknownCase(bool clockBehind) {
    Clock c;
    ws::MemoryWorkspaceStore store;
    expect(setUp(store), "store");
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
    expect(l.openSession(kNow, {}).ok(), "the new window's period");
    ws::SongSpan sp = span();
    sp.maxRequests = 50;
    if (clockBehind) sp.countFrom = ws::UtcTime{c.ms + 3600'000};  // written before the clock was set back an hour
    else sp.countFromError = "the start of their count in C:\\settings\\song-limit-count.txt is damaged";
    auto r = l.reserve(request(kNow, "claude", sp));
    expect(!r.ok() && r.error().code == ws::kSongCountUnknownCode, std::string(clockBehind ? "clock behind" : "unreadable") + ": refused (" +
                                                                       (r.ok() ? std::string("admitted") : r.error().code) + ")");
    expect(attemptsIn(store, kNow) == 0, "nothing reserved");
    if (r.ok()) return;
    const std::string& m = r.error().message;
    // Ruling 484: after a press the count starts at its place in the record, so the press is a true way out of a clock refusal.
    expect(m.find(clockBehind ? "nothing was sent. Set the clock right, or choose Start a new count beside your limits to count this song again from 0"
                              : "nothing was sent. Repair or remove that file") != std::string::npos,
           "the sentence names nothing sent and the way out: " + m);
    if (!clockBehind) expect(m.find("Start a new count") == std::string::npos, "the button is not offered where it makes no room: " + m);
    expect(m.find(clockBehind ? "this computer's clock is behind the start of their count" : "song-limit-count.txt is damaged") != std::string::npos,
           "the sentence names the cause: " + m);
    auto verdict = l.check(request(kNow, "claude", sp));
    expect(verdict.ok() && !verdict->admitted && verdict->code == ws::kSongCountUnknownCode, "check() gives the same verdict");
    if (clockBehind) return;
    // A40: the first check could not keep its moment: mostly there is no file yet, so the way out is the folder, not the file.
    ws::SongSpan unwritable = span();
    unwritable.maxRequests = 50;
    unwritable.countFromError = "the start of their count cannot be written to C:\\settings\\song-limit-count.txt (Access is denied)";
    unwritable.countFromUnwritable = true;
    auto w = l.reserve(request(kNow, "claude", unwritable));
    expect(!w.ok() && w.error().code == ws::kSongCountUnknownCode, "unwritable: refused");
    if (!w.ok())
        expect(w.error().message == "your limits cannot be checked: the start of their count cannot be written to C:\\settings\\song-limit-count.txt "
                                    "(Access is denied); nothing was sent. Make sure that MidiGenesis can write to that folder",
               "unwritable: the sentence: " + w.error().message);
    expect(attemptsIn(store, kNow) == 0, "unwritable: nothing reserved");
}

// Ruling 484 (outside reading of 12-28, finding 2): a clock that was ahead when the count's start was kept, or when Start a new count
// was pressed, never blocks the song once the clock is right again: the press counts by its place in the song's record.
void clockAheadThenRightCase() {
    Clock c;
    ws::MemoryWorkspaceStore store;
    expect(setUp(store), "store");
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
    earlierWindow(l, c, kOld1, "claude", 2);
    expect(l.openSession(kNow, {}).ok(), "the new window's period");
    ws::SongSpan sp = span();
    sp.maxRequests = 2;
    sp.countFrom = ws::UtcTime{c.ms + 86'400'000};  // kept while the clock was a day ahead; now it is right
    auto kept = l.reserve(request(kNow, "claude", sp));
    expect(!kept.ok() && kept.error().code == ws::kSongCountUnknownCode, "only the kept moment says where the count starts: refused");
    if (!kept.ok())
        expect(kept.error().message.find("Set the clock right, or choose Start a new count beside your limits") != std::string::npos,
               "the way out is named truthfully: " + kept.error().message);
    c.ms += 1000;
    expect(l.startNewSongCount(kNow, ws::Actor::user()).ok(), "the person presses Start a new count");
    c.ms += 1000;
    auto after = l.reserve(request(kNow, "claude", sp));
    expect(after.ok(), std::string("after the press the song is not blocked (") + (after.ok() ? "ok" : after.error().message) + ")");
    if (after.ok()) {
        expect(l.markDispatched(after->id).ok(), "dispatched");
        expect(l.settle(after->id, ws::Settlement{ws::SettleOutcome::Completed, true, kIn, kOut, kCost, ""}).ok(), "settled");
    }
    // A press made while the clock is two days ahead, then the clock set right: the request before the press no longer counts.
    c.ms += 2 * 86'400'000;
    expect(l.startNewSongCount(kNow, ws::Actor::user()).ok(), "a press with the clock ahead");
    c.ms -= 2 * 86'400'000;
    c.ms += 1000;
    auto first = l.reserve(request(kNow, "claude", sp));
    auto second = l.reserve(request(kNow, "claude", sp));
    expect(first.ok() && second.ok(), "the clock set right after a press never blocks the song");
    auto third = l.reserve(request(kNow, "claude", sp));
    expect(!third.ok() && third.error().code == ws::kSongExceededCode, "the requests after the newest press count");
}

// Finding 5: the clock check knows a stored renewal; a clock behind it is refused and never makes room.
void renewalClockBehindCase() {
    Clock c;
    ws::MemoryWorkspaceStore store;
    expect(setUp(store), "store");
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
    const ws::UtcTime kept{c.ms - 7200'000};  // kept two hours earlier, so the clock set back below stays after it
    earlierWindow(l, c, kOld1, "claude", 2);
    c.ms += 1000;
    expect(l.renewSession(kOld1, kOld2, {}, ws::Actor::user()).ok(), "renewal");
    expect(l.openSession(kNow, {}).ok(), "the new window's period");
    c.ms -= 3600'000;  // the clock set back an hour, behind the renewal
    ws::SongSpan sp = span();
    sp.maxRequests = 50;
    sp.countFrom = kept;
    auto r = l.reserve(request(kNow, "claude", sp));
    expect(!r.ok() && r.error().code == ws::kSongCountUnknownCode,
           std::string("a clock behind the stored renewal is refused (") + (r.ok() ? std::string("admitted") : r.error().code) + ")");
    expect(attemptsIn(store, kNow) == 0, "nothing reserved");
}

// MG-5309 (FR-015): the count of all songs without a song folder. The refusals name those songs; codes, numbers and the decision are
// those of a song.
void songsWithoutFolderCase() {
    Clock c;
    ws::MemoryWorkspaceStore store;
    expect(setUp(store), "store");
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), c.fn());
    earlierWindow(l, c, kOld1, "claude", 1);
    expect(l.openSession(kNow, {}).ok(), "the new window's period");
    // The refusal of a request without a price and of one with a price, once in the words of a song and once in those of the other songs.
    const auto pair = [&](ws::SongSpan sp, std::optional<std::int64_t> cost, const std::string& what, const std::string& code) {
        auto song = l.reserve(request(kNow, "claude", sp, cost));
        sp.songsWithoutFolder = true;
        auto others = l.reserve(request(kNow, "claude", sp, cost));
        expect(!song.ok() && !others.ok(), what + ": both are refused");
        if (song.ok() || others.ok()) return std::string();
        expect(song.error().code == code && others.error().code == code, what + ": the same code: " + others.error().code);
        expect(others.error().message.find("this song") == std::string::npos, what + ": no single song is named: " + others.error().message);
        return others.error().message;
    };
    const std::string params = "AI settings (Provider parameters)", studio = "the Provider studio (Cost and budget)";
    const std::string again = "raise it there, or choose Start a new count beside it to count these songs again from 0";
    const auto says = [](const std::string& got, const std::string& want, const std::string& what) { expect(got == want, what + ": " + got); };
    ws::SongSpan requests = span();
    requests.maxRequests = 1;
    says(pair(requests, kCost, "requests", ws::kSongExceededCode),
         "it could go past your request limit of 1 (your songs without a song folder used 1 in the studio so far, this request up to 1); nothing was sent. "
         "The limit is set in " + params + "; " + again, "requests");
    ws::SongSpan tokens = span();
    tokens.maxTotalTokens = 1500;
    says(pair(tokens, kCost, "tokens", ws::kSongExceededCode),
         "it could go past your token limit of 1,500 (your songs without a song folder used 1,500 in the studio so far, this request up to 1,500); nothing was "
         "sent. The limit is set in " + params + "; " + again, "tokens");
    ws::SongSpan cost = span();
    cost.maxCostMicros = kCost;
    says(pair(cost, kCost, "cost", ws::kSongExceededCode),
         "it could go past your cost limit of 0.1 USD (your songs without a song folder used 0.1 USD in the studio so far, this request up to 0.1 USD); nothing was "
         "sent. The limit is set in " + studio + "; " + again, "cost");
    says(pair(cost, std::nullopt, "no price", ws::kSongCostUnknownCode),
         "your cost limit of 0.1 USD cannot be checked: this model has no price; nothing was sent. Enter a price, or remove the limit, in " + studio, "no price");
    // An earlier request without a price.
    auto a = l.reserve(request(kNow, "claude", std::nullopt, std::nullopt));
    expect(a.ok() && l.markDispatched(a->id).ok(), "an earlier request with no price");
    if (a.ok()) expect(l.settle(a->id, ws::Settlement{ws::SettleOutcome::Completed, true, kIn, kOut, std::nullopt, ""}).ok(), "settled, cost unknown");
    says(pair(cost, kCost, "an earlier unknown price", ws::kSongCostUnknownCode),
         "your cost limit of 0.1 USD cannot be checked: an earlier request of your songs without a song folder has no known price; nothing was sent. Remove the "
         "limit in " + studio + ", or choose Start a new count beside it to count these songs again from 0", "an earlier unknown price");
    // A clock behind the start of the count.
    ws::SongSpan behind = span();
    behind.maxRequests = 50;
    behind.countFrom = ws::UtcTime{c.ms + 3600'000};
    const std::string clock = pair(behind, kCost, "the clock", ws::kSongCountUnknownCode);
    expect(clock.find("; nothing was sent. Set the clock right, or choose Start a new count beside your limits to count these songs again from 0") !=
               std::string::npos, "the clock: " + clock);
    expect(attemptsIn(store, kNow) == 1, "no refusal reserved anything");
    ws::SongSpan room = span();
    room.maxRequests = 3;
    room.songsWithoutFolder = true;
    expect(l.reserve(request(kNow, "claude", room)).ok(), "a request that fits goes");
}

}  // namespace song_span

int songSpanCase(const std::string& c) {
    using namespace song_span;
    if (c == "restart_requests") restartCase("requests");
    else if (c == "restart_tokens") restartCase("tokens");
    else if (c == "restart_cost") restartCase("cost");
    else if (c == "renewal_start") renewalCase();
    else if (c == "no_renewal_all") noRenewalAllCase();
    else if (c == "open_rows_count") openRowsCase();
    else if (c == "unknown_cost_refuses") unknownCostCase();
    else if (c == "other_way_free") otherWayCase();
    else if (c == "old_labels") oldLabelsCase();
    else if (c == "check_same_verdict") checkSameVerdictCase();
    else if (c == "two_windows_race") raceCase();
    else if (c == "many_periods_time") manyPeriodsCase();
    else if (c == "no_span_unchanged") noSpanUnchangedCase();
    else if (c == "unreadable_refuses") unreadableCase();
    else if (c == "adopted_span") adoptedSpanCase();
    else if (c == "old_history_not_counted") oldHistoryCase();
    else if (c == "new_count_this_song") newCountThisSongCase();
    else if (c == "open_before_start_counts") openBeforeStartCase();
    else if (c == "refusal_names_way") wayOutCase();
    else if (c == "count_unreadable_refused") countUnknownCase(false);
    else if (c == "clock_behind_refused") countUnknownCase(true);
    else if (c == "clock_ahead_then_right") clockAheadThenRightCase();
    else if (c == "renewal_clock_behind") renewalClockBehindCase();
    else if (c == "songs_without_folder") songsWithoutFolderCase();  // MG-5309
    else return 2;
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(budget_limits_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "deadline") deadlineCase();
    else if (which == "provider_budget_concurrency") concurrencyCase();
    else if (which == "provider_budget_crash") crashCase();
    else if (which == "profile_parse") profileParseCase();
    else if (which == "share_open") shareOpenCase();
    else if (which == "rate_limit_arm_wait") rateLimitArmWaitCase();  // MG-1363
    else if (which == "song_span" && argc > 2) {  // MG-4650
        if (songSpanCase(argv[2]) != 0) {
            std::printf("usage: budget_limits_check song_span <case>\n");
            return 2;
        }
    } else {
        std::printf("usage: budget_limits_check deadline|provider_budget_concurrency|provider_budget_crash|profile_parse|share_open|rate_limit_arm_wait\n");
        return 2;
    }
    if (g_fail) return 1;
    std::printf("budget_limits_check: OK (%s%s%s)\n", which.c_str(), argc > 2 ? " " : "", argc > 2 ? argv[2] : "");
    return 0;
}
