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
// All values are fake. Nothing is read from disk and nothing is sent.
#include "mg_test_main.h"

#include <atomic>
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

}  // namespace

MG_TEST_MAIN_ARGS(budget_limits_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "deadline") deadlineCase();
    else if (which == "provider_budget_concurrency") concurrencyCase();
    else if (which == "provider_budget_crash") crashCase();
    else if (which == "profile_parse") profileParseCase();
    else if (which == "share_open") shareOpenCase();
    else {
        std::printf("usage: budget_limits_check deadline|provider_budget_concurrency|provider_budget_crash|profile_parse|share_open\n");
        return 2;
    }
    if (g_fail) return 1;
    std::printf("budget_limits_check: OK (%s)\n", which.c_str());
    return 0;
}
