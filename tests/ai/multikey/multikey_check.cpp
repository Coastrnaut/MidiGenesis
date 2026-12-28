// MG-871: Qt-free checks of the multi-key Claude key ring and the announced key rollover. In-process provider doubles
// only (no network, 0 USD); labels only (no key text exists in this program).
//   r6_multikey_check rollover  <scratch dir>   core.r6_multikey_rollover
//   r6_multikey_check caps      <scratch dir>   core.r6_multikey_caps
//   r6_multikey_check no_resend <scratch dir>   core.r6_multikey_no_resend
//   r6_multikey_check hard_stop <scratch dir>   core.r6_multikey_hard_stop (chore C32: 2026-12-12 23:59 EST, injected clock)
//   r6_multikey_check failure_costs <scratch dir>   core.r6_multikey_failure_costs (amendment 001: what a failed request costs)
//   r6_multikey_check own_key   <scratch dir>   core.r6_multikey_own_key (MG-4882: another ring's key is never used)
// Prints "r6_multikey_check: OK <mode>" on success.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/key_ring.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/key_rollover_journal.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace fs = std::filesystem;
namespace ai = mg::ai;
namespace ws = mg::ws;
using mg::Json;
using mg::JsonObject;

namespace {

constexpr const char* kModel = "claude-test";

// Output price 1 USD per million tokens, input free: the worst case of a request in micro-USD equals its max_tokens.
ai::PriceTable prices() {
    ai::PriceTable t;
    ai::ModelPrice p;
    p.model = kModel;
    p.inputPerMTok = 0.0;
    p.outputPerMTok = 1.0;
    (void)t.set(p);
    return t;
}

std::string slurp(const std::string& pathUtf8) {
    std::ifstream in(mg::pathFromUtf8(pathUtf8), std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

ai::StructuredRequest request(int maxTokens) {
    ai::StructuredRequest r;
    r.model = kModel;
    r.system = "s";
    r.turns.push_back(ai::ChatTurn{"user", "hello", {}, {}});
    r.maxTokens = maxTokens;
    return r;
}

ai::StructuredResponse okReply(std::int64_t outTokens) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = "{}";
    r.stopReason = ai::StopReason::EndTurn;
    r.usage.outputTokens = outTokens;
    r.usage.reported = true;
    return r;
}

ai::StructuredResponse failReply(ai::FailureKind k, int http = 0) {
    ai::StructuredResponse r;
    r.failure = ai::makeFailure(k, "test." + ai::failureKindName(k), "planted " + ai::failureKindName(k), http);
    return r;
}

// Scripted double: returns the scripted replies in order, counts every call, records the active label at each call.
class Double : public ai::ModelProvider {
public:
    Double(ai::KeyRingSession& s, std::vector<ai::StructuredResponse> script, bool mock = true) : s_(s), script_(std::move(script)), mock_(mock) {}
    std::string name() const override { return "claude"; }
    bool isMock() const override { return mock_; }  // false: stands in for a real adapter (still in process, no network)
    ai::ProviderCapabilities capabilities() const override { return ai::offlineCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        labels.push_back(s_.activeLabel());
        auto r = script_.at(std::min<std::size_t>(calls, script_.size() - 1));
        ++calls;
        return r;
    }
    std::size_t calls = 0;
    std::vector<std::string> labels;

private:
    ai::KeyRingSession& s_;
    std::vector<ai::StructuredResponse> script_;
    bool mock_ = true;
};

struct Rig {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::string ledgerPath;
    std::vector<ai::KeyRingNotice> notices;
    std::set<std::string> missing;  // labels whose credential is absent
    std::unique_ptr<ai::KeyRingSession> session;
    bool failPersist = false;
    std::string now;  // when set, the session clock reads this UTC text (chore C32 hard stop)

    Rig(const fs::path& dir, const std::string& name, ai::KeyRingLedger l) {
        ledgerPath = mg::pathToUtf8(dir / (name + ".json"));
        std::error_code ec;
        fs::remove(dir / (name + ".json"), ec);
        int clock = 0;
        session = std::make_unique<ai::KeyRingSession>(
            std::move(l),
            [this](const ai::KeyRingLedger& x) -> mg::Status {
                if (failPersist) return mg::Status::fail("keyring.ledger_write", "planted write failure");
                return ai::saveKeyRingLedger(ledgerPath, x);
            },
            [this](const ai::RolloverRecord& r) { return ws::appendKeyRolloverEvent(store, ids, r, ws::UtcTime{1'800'000'000'000}); },
            [this](const ai::KeyRingNotice& n) { notices.push_back(n); },
            [this, clock]() mutable { return !now.empty() ? now : "2026-12-06T00:00:0" + std::to_string((clock++) % 10) + ".000Z"; });
        session->setCredentialCheck([this](const std::string& label) { return !missing.count(label); });
    }
    std::size_t journalCount() {
        auto e = ws::keyRolloverEvents(store);
        return e.ok() ? e.value().size() : 999;
    }
    std::size_t ledgerRecords() {
        auto l = ai::loadKeyRingLedger(ledgerPath);
        return l.ok() ? l.value().rollovers.size() : 999;
    }
};

ai::KeyRingLedger ring(std::initializer_list<std::pair<const char*, std::int64_t>> spent) {
    ai::KeyRingLedger l;
    for (const auto& [label, s] : spent) {
        (void)ai::addKey(l, label);
        l.find(label)->spentMicros = s;
        l.find(label)->terms = ai::KeyTerms{"2026-11-01", "test fixture terms", "2026-12-18T00:00:00.000Z"};  // MG-3528
    }
    return l;
}

std::size_t countKind(const std::vector<ai::KeyRingNotice>& n, const std::string& kind) {
    std::size_t c = 0;
    for (const auto& x : n) c += x.kind == kind;
    return c;
}

// ---------------- core.r6_multikey_rollover ----------------
int rollover(const fs::path& dir) {
    // 1. Own cap: k1 has 0.01 USD left, the request's worst case is 0.05 USD -> rolls to k2 before sending.
    {
        Rig rig(dir, "cap", ring({{"k1", 199'990'000}, {"k2", 0}}));
        Double d(*rig.session, {okReply(1000)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        auto r = p.send(request(50'000));
        CHECK(r.ok);
        CHECK(d.calls == 1);
        CHECK(d.labels.at(0) == "k2");
        CHECK(rig.session->activeLabel() == "k2");
        CHECK(countKind(rig.notices, "rollover") == 1);
        CHECK(rig.ledgerRecords() == 1);
        CHECK(rig.journalCount() == 1);
        auto l = ai::loadKeyRingLedger(rig.ledgerPath).value();
        const auto& rec = l.rollovers.at(0);
        CHECK(rec.from == "k1" && rec.to == "k2" && rec.reason == ai::RolloverReason::KeyCapReached);
        CHECK(rec.spentMicros.at("k1") == 199'990'000 && rec.spentMicros.count("k2") == 1);
        CHECK(!rec.at.empty());
        CHECK(l.find("k2")->spentMicros == 1000);  // the reported cost, not the worst case
        CHECK(l.find("k2")->reservedMicros == 0);
        // The journal event carries the same record.
        auto ev = ws::keyRolloverEvents(rig.store).value();
        auto pj = Json::parse(ev.at(0).payload).value();
        CHECK(pj["from"].asString() == "k1" && pj["to"].asString() == "k2" && pj["reason"].asString() == "key_cap_reached");
        CHECK(pj["spent_micros"]["k1"].asInt() == 199'990'000);
        CHECK(rig.notices.at(0).text.find("k1") != std::string::npos && rig.notices.at(0).text.find("k2") != std::string::npos);
    }
    // 2. Credit-exhausted refusal: not resent, k1 exhausted, active k2, one notice, one ledger and one journal entry.
    {
        Rig rig(dir, "credit", ring({{"k1", 0}, {"k2", 0}}));
        Double d(*rig.session, {failReply(ai::FailureKind::SpendLimit, 402), okReply(10)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        auto r = p.send(request(1000));
        CHECK(!r.ok);
        CHECK(r.failure.kind == ai::FailureKind::SpendLimit);
        CHECK(d.calls == 1);
        CHECK(rig.session->activeLabel() == "k2");
        auto l = rig.session->snapshot();
        CHECK(l.find("k1")->exhausted);
        CHECK(l.find("k1")->spentMicros == 0 && l.find("k1")->reservedMicros == 0);  // refused, not billed
        CHECK(countKind(rig.notices, "rollover") == 1);
        CHECK(rig.notices.back().text.find("not resent") != std::string::npos);
        CHECK(rig.ledgerRecords() == 1);
        CHECK(rig.journalCount() == 1);
        CHECK(rig.session->snapshot().rollovers.at(0).reason == ai::RolloverReason::CreditExhausted);
        // The next request the person starts goes to k2.
        CHECK(p.send(request(1000)).ok);
        CHECK(d.calls == 2 && d.labels.at(1) == "k2");
    }
    // 3./4. Rate limit, overload, timeout, network, server error: no rollover, no record.
    for (auto k : {ai::FailureKind::RateLimited, ai::FailureKind::Overloaded, ai::FailureKind::Timeout, ai::FailureKind::Network,
                   ai::FailureKind::ServerError}) {
        Rig rig(dir, "norollover", ring({{"k1", 0}, {"k2", 0}}));
        Double d(*rig.session, {failReply(k, k == ai::FailureKind::RateLimited ? 429 : 0)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        auto r = p.send(request(1000));
        CHECK(!r.ok && r.failure.kind == k);
        CHECK(d.calls == 1);
        CHECK(rig.session->activeLabel() == "k1");
        CHECK(rig.notices.empty());
        CHECK(rig.session->snapshot().rollovers.empty());
        CHECK(rig.journalCount() == 0);
        CHECK(!rig.session->snapshot().find("k1")->exhausted);
    }
    // Edge: the next key's credential is missing -> skipped with a notice; k3 is used.
    {
        Rig rig(dir, "missing", ring({{"k1", 199'999'000}, {"k2", 0}, {"k3", 0}}));
        rig.missing.insert("k2");
        Double d(*rig.session, {okReply(5)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        CHECK(p.send(request(5000)).ok);
        CHECK(d.labels.at(0) == "k3");
        CHECK(countKind(rig.notices, "skipped_missing_credential") == 1);
        CHECK(rig.journalCount() == 1);
    }
    // Decision function is pure: the same inputs give the same decision; non-trigger failures have no trigger.
    {
        auto l = ring({{"a", 0}, {"b", 0}});
        auto has = [](const std::string&) { return true; };
        auto d1 = ai::decideRollover(l, ai::RolloverTrigger::Preflight, 10, has);
        CHECK(d1.action == ai::RolloverDecision::Action::Stay);
        auto d2 = ai::decideRollover(l, ai::RolloverTrigger::CreditExhausted, 10, has);
        CHECK(d2.action == ai::RolloverDecision::Action::Rollover && d2.to == "b" && d2.reason == ai::RolloverReason::CreditExhausted);
    }
    std::printf("r6_multikey_check: OK rollover\n");
    return 0;
}

// ---------------- core.r6_multikey_caps ----------------
int caps(const fs::path& dir) {
    ai::KeyRingLedger l;
    CHECK(ai::addKey(l, "k1").ok());
    CHECK(l.find("k1")->capMicros == 200'000'000);
    CHECK(l.active == "k1");
    CHECK(ai::addKey(l, "k2", 200'000'001).error().code == "keyring.cap_above_default");
    CHECK(ai::addKey(l, "k2", 250'000'000, true).ok());  // owner flag
    CHECK(ai::addKey(l, "k3", 0).error().code == "keyring.cap_invalid");
    CHECK(ai::addKey(l, "k3", -5).error().code == "keyring.cap_invalid");
    CHECK(ai::addKey(l, "k1").error().code == "keyring.duplicate_label");
    CHECK(ai::addKey(l, "sk-ant-api03-abcdef").error().code == "keyring.bad_label");
    CHECK(ai::addKey(l, "").error().code == "keyring.bad_label");
    CHECK(ai::addKey(l, "has space").error().code == "keyring.bad_label");
    CHECK(ai::addKey(l, std::string(33, 'a')).error().code == "keyring.bad_label");
    CHECK(ai::addKey(l, "k3").ok() && ai::addKey(l, "k4").ok() && ai::addKey(l, "k5").ok());
    CHECK(ai::addKey(l, "k6").error().code == "keyring.too_many_keys");
    CHECK(ai::setCap(l, "k3", 300'000'000).error().code == "keyring.cap_above_default");
    CHECK(ai::setCap(l, "k3", 50'000'000).ok());
    CHECK(ai::setCap(l, "nope", 1).error().code == "keyring.unknown_label");
    l.find("k3")->spentMicros = 40'000'000;
    CHECK(ai::setCap(l, "k3", 30'000'000).error().code == "keyring.cap_below_spent");
    CHECK(l.combinedCapMicros == 1'000'000'000);  // owner 2026-12-07 (chore C32): 1000 USD over the ring only

    // Combined cap: 999.95 USD spent over five keys, worst case 0.06 USD -> refused before sending with an offline notice.
    {
        Rig rig(dir, "combined", ring({{"a", 199'990'000}, {"b", 199'990'000}, {"c", 199'990'000}, {"d", 199'990'000}, {"e", 199'990'000}}));
        Double d(*rig.session, {okReply(1)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        auto r = p.send(request(60'000));
        CHECK(!r.ok && r.failure.kind == ai::FailureKind::SpendLimit && r.failure.code == "keyring.combined_cap");
        CHECK(d.calls == 0);
        CHECK(countKind(rig.notices, "stop") == 1);
        CHECK(rig.notices.back().text.find("offline") != std::string::npos);
        CHECK(rig.session->snapshot().combinedSpentMicros() + rig.session->snapshot().combinedReservedMicros() <= 1'000'000'000);
        CHECK(rig.ledgerRecords() == 1 && rig.journalCount() == 1);
        // A second refused request announces again but adds no record.
        CHECK(!p.send(request(60'000)).ok);
        CHECK(countKind(rig.notices, "stop") == 2);
        CHECK(rig.ledgerRecords() == 1 && rig.journalCount() == 1);
        CHECK(d.calls == 0);
    }
    // All keys at their own cap -> all_keys_exhausted, nothing sent, no other provider.
    {
        Rig rig(dir, "allcap", ring({{"a", 200'000'000}, {"b", 199'999'999}}));
        Double d(*rig.session, {okReply(1)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        auto r = p.send(request(10));
        CHECK(!r.ok && r.failure.code == "keyring.all_keys_exhausted" && r.failure.kind == ai::FailureKind::SpendLimit);
        CHECK(d.calls == 0);
        CHECK(rig.session->activeLabel().empty());
        CHECK(countKind(rig.notices, "stop") == 1);
    }
    // Spend persists across a restart; a damaged file is refused, never reset.
    {
        Rig rig(dir, "persist", ring({{"a", 0}, {"b", 0}}));
        Double d(*rig.session, {okReply(700), failReply(ai::FailureKind::SpendLimit, 402), okReply(300)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        CHECK(p.send(request(1000)).ok);
        CHECK(!p.send(request(1000)).ok);
        CHECK(p.send(request(1000)).ok);
        auto before = rig.session->snapshot();
        auto loaded = ai::loadKeyRingLedger(rig.ledgerPath);
        CHECK(loaded.ok());
        CHECK(ai::ledgerToJson(loaded.value()).dump() == ai::ledgerToJson(before).dump());
        CHECK(loaded.value().find("a")->spentMicros == 700 && loaded.value().find("b")->spentMicros == 300);
        CHECK(loaded.value().find("a")->exhausted && loaded.value().active == "b");
        {
            std::ofstream o(mg::pathFromUtf8(rig.ledgerPath), std::ios::binary | std::ios::trunc);
            o << "{\"format\":\"mg.keyring_ledger/1\",\"keys\":[{\"label\":\"a\"}]";
        }
        CHECK(ai::loadKeyRingLedger(rig.ledgerPath).error().code == "keyring.ledger_corrupt");
        Json j = ai::ledgerToJson(before);
        j["unexpected"] = Json(1);
        CHECK(ai::ledgerFromJson(j).error().code == "keyring.ledger_corrupt");
        Json neg = ai::ledgerToJson(before);
        neg["keys"].mutArray().at(0)["spent_micros"] = Json(-1);
        CHECK(ai::ledgerFromJson(neg).error().code == "keyring.ledger_corrupt");
        CHECK(ai::loadKeyRingLedger(mg::pathToUtf8(dir / "absent-ledger.json")).value().keys.empty());
    }
    // Removed keys keep their spend in the combined total; removing the active key rolls to the next one, announced.
    {
        class FakeVault : public ai::KeyVault {
        public:
            std::set<std::string> labels{"a", "b"};
            mg::Status put(const std::string& l, const std::string&) override { labels.insert(l); return mg::okStatus(); }
            mg::Result<bool> remove(const std::string& l) override { return labels.erase(l) > 0; }
            bool has(const std::string& l) const override { return labels.count(l) > 0; }
        } vault;
        Rig rig(dir, "remove", ring({{"a", 5'000'000}, {"b", 1'000'000}}));
        CHECK(rig.session->removeKey("a", vault, nullptr, true).ok());
        CHECK(!vault.has("a"));
        auto l2 = rig.session->snapshot();
        CHECK(l2.find("a")->removed && l2.find("a")->spentMicros == 5'000'000);
        CHECK(l2.active == "b");
        CHECK(l2.combinedSpentMicros() == 6'000'000);
        CHECK(l2.rollovers.back().reason == ai::RolloverReason::KeyRemoved);
        CHECK(countKind(rig.notices, "key_removed") == 1);
        CHECK(rig.journalCount() == 1);
        CHECK(rig.session->add("a").error().code == "keyring.duplicate_label");
        CHECK(rig.session->removeKey("zz", vault).error().code == "keyring.unknown_label");
    }
    // A ledger write failure pauses paid work: nothing is sent.
    {
        Rig rig(dir, "writefail", ring({{"a", 0}}));
        rig.failPersist = true;
        Double d(*rig.session, {okReply(1)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        auto r = p.send(request(10));
        CHECK(!r.ok && r.failure.code == "keyring.ledger_write" && r.failure.kind == ai::FailureKind::SpendLimit);
        CHECK(d.calls == 0);
    }
    // Unknown worst case (no price for the model) -> refused, nothing sent.
    {
        Rig rig(dir, "unpriced", ring({{"a", 0}}));
        Double d(*rig.session, {okReply(1)});
        ai::KeyRolloverProvider p(d, *rig.session, ai::PriceTable{});
        auto r = p.send(request(10));
        CHECK(!r.ok && r.failure.code == "keyring.unreservable");
        CHECK(d.calls == 0);
    }
    // Overrun: a reported cost above the reservation is charged in full.
    {
        Rig rig(dir, "overrun", ring({{"a", 0}}));
        Double d(*rig.session, {okReply(5000)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        CHECK(p.send(request(1000)).ok);
        CHECK(rig.session->snapshot().find("a")->spentMicros == 5000);
    }
    std::printf("r6_multikey_check: OK caps\n");
    return 0;
}

// ---------------- core.r6_multikey_no_resend ----------------
int noResend(const fs::path& dir) {
    // Delivered without an answer: one call, uncertain, worst case stays reserved, no rollover.
    for (auto k : {ai::FailureKind::Timeout, ai::FailureKind::Network, ai::FailureKind::Cancelled, ai::FailureKind::ServerError,
                   ai::FailureKind::MalformedResponse}) {
        Rig rig(dir, "uncertain", ring({{"a", 0}, {"b", 0}}));
        Double d(*rig.session, {failReply(k)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        auto r = p.send(request(2000));
        CHECK(!r.ok && r.failure.kind == k);
        CHECK(d.calls == 1);
        auto l = rig.session->snapshot();
        CHECK(l.find("a")->reservedMicros >= 2000);
        CHECK(l.active == "a" && l.rollovers.empty());
        CHECK(ai::keyRingFailureUncertain(k));
    }
    // Uncertain, then a credit refusal (rollover), then a new request: calls == requests started.
    {
        Rig rig(dir, "sequence", ring({{"a", 0}, {"b", 0}}));
        Double d(*rig.session, {failReply(ai::FailureKind::Timeout), failReply(ai::FailureKind::SpendLimit, 402), okReply(10)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        int started = 0;
        (void)p.send(request(1000)); ++started;
        (void)p.send(request(1000)); ++started;
        CHECK(rig.session->activeLabel() == "b");
        CHECK(d.calls == static_cast<std::size_t>(started));
        CHECK(p.send(request(1000)).ok); ++started;
        CHECK(d.calls == static_cast<std::size_t>(started));
        CHECK(d.labels == (std::vector<std::string>{"a", "a", "b"}));
        // The uncertain worst case is still held on a.
        CHECK(rig.session->snapshot().find("a")->reservedMicros >= 1000);
    }
    CHECK(!ai::keyRingFailureUncertain(ai::FailureKind::RateLimited));
    CHECK(ai::keyRingFailureUnbilled(ai::FailureKind::RateLimited));
    CHECK(!ai::keyRingFailureUnbilled(ai::FailureKind::Refusal));
    std::printf("r6_multikey_check: OK no_resend\n");
    return 0;
}

}  // namespace

// ---------------- core.r6_multikey_hard_stop (chore C32) ----------------
int hardStop(const fs::path& dir) {
    // 2026-12-12 23:59 EST = 2026-12-13 04:59 UTC.
    CHECK(std::string(ai::kKeyRingHardStopUtc) == "2026-12-13T04:59:00.000Z");
    CHECK(!ai::keyRingHardStopReached("2026-12-13T04:58:59.999Z"));
    CHECK(!ai::keyRingHardStopReached("2026-12-13T04:58:59Z"));
    CHECK(!ai::keyRingHardStopReached("2026-12-12T23:59:00.000Z"));  // 18:59 EST: still open
    CHECK(ai::keyRingHardStopReached("2026-12-13T04:59:00.000Z"));
    CHECK(ai::keyRingHardStopReached("2026-12-13T04:59:00Z"));
    CHECK(ai::keyRingHardStopReached("2027-01-01T00:00:00.000Z"));
    for (const char* bad : {"", "garbage", "2026-12-07 10:00:00", "2026-12-07T10:00:00", "2026-12-07T10:00:00.Z", "2026-12-07T1a:00:00.000Z"})
        CHECK(ai::keyRingHardStopReached(bad));  // fails closed
    // MG-4535: what the keys window says the ring governs: empty, a past stop, a coming stop (the panel's clock seam).
    {
        const auto empty = ai::keyRingGovernanceFacts(ai::KeyRingLedger{}, "2026-12-24T12:00:00.000Z");
        CHECK(empty.empty && empty.stopped && empty.stopText == ai::kKeyRingHardStopText);
        auto two = ring({{"k1", 0}, {"k2", 0}});
        const auto past = ai::keyRingGovernanceFacts(two, "2026-12-24T12:00:00.000Z");
        CHECK(!past.empty && past.stopped);
        const auto coming = ai::keyRingGovernanceFacts(two, "2026-12-01T12:00:00.000Z");
        CHECK(!coming.empty && !coming.stopped && coming.stopText == "2026-12-12 23:59 EST");
        const auto later = ai::keyRingGovernanceFacts(two, "2026-12-24T12:00:00.000Z", "2027-01-01T05:00:00.000Z", "2027-01-01 00:00 EST");
        CHECK(!later.stopped && later.stopText == "2027-01-01 00:00 EST");
        for (auto& k : two.keys) k.removed = true;
        CHECK(ai::keyRingGovernanceFacts(two, "2026-12-01T12:00:00.000Z").empty);  // only removed keys: nothing is governed
    }
    // Just before: a real (non-mock) dispatch goes ahead.
    {
        Rig rig(dir, "before", ring({{"k1", 0}}));
        rig.now = "2026-12-13T04:58:59.999Z";
        auto named = okReply(10);
        named.model = kModel;  // MG-4969: a real connection names the model that answered
        Double d(*rig.session, {named}, false);
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        CHECK(p.send(request(100)).ok);
        CHECK(d.calls == 1);
        CHECK(rig.session->snapshot().find("k1")->spentMicros == 10);
        CHECK(countKind(rig.notices, "stop") == 0);
    }
    // Just after: refused before sending with keyring.hard_stop, announced, the ledger unchanged (no reservation, no record).
    {
        Rig rig(dir, "after", ring({{"k1", 0}, {"k2", 0}}));
        rig.now = "2026-12-13T04:59:00.000Z";
        const std::string before = ai::ledgerToJson(rig.session->snapshot()).dump();
        Double d(*rig.session, {okReply(10)}, false);
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        auto r = p.send(request(100));
        CHECK(!r.ok && r.failure.code == "keyring.hard_stop" && r.failure.kind == ai::FailureKind::SpendLimit);
        CHECK(d.calls == 0);
        CHECK(countKind(rig.notices, "stop") == 1);
        CHECK(rig.notices.back().text.find("2026-12-12 23:59 EST") != std::string::npos);
        CHECK(ai::ledgerToJson(rig.session->snapshot()).dump() == before);
        CHECK(rig.journalCount() == 0);
        CHECK(!rig.session->checkHardStop().ok());
        CHECK(rig.session->checkHardStop().error().code == "keyring.hard_stop");
    }
    // A mock adapter cannot spend: it is exempt, so offline tests never depend on the calendar.
    {
        Rig rig(dir, "mock-after", ring({{"k1", 0}}));
        rig.now = "2026-12-14T00:00:00.000Z";
        Double d(*rig.session, {okReply(10)}, true);
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        CHECK(p.send(request(100)).ok && d.calls == 1);
    }
    std::printf("r6_multikey_check: OK hard_stop\n");
    return 0;
}

// ---------------- core.r6_multikey_failure_costs (specs/871-*/amendments/001.md) ----------------
int failureCosts(const fs::path& dir) {
    using K = ai::FailureKind;
    const auto cutOff = [] {  // an answer that reached its output limit, received on HTTP 200
        ai::StructuredResponse r;
        r.failure = ai::makeFailure(K::LimitExceeded, "response.truncated", "planted cut-off answer", 200);
        return r;
    };
    const auto withUsage = [](ai::StructuredResponse r, std::int64_t tokens) {
        r.usage.outputTokens = tokens;
        r.usage.reported = true;
        return r;
    };
    // 1. Reported usage is charged exactly, whatever the failure; nothing stays reserved.
    for (const auto& reply : {withUsage(cutOff(), 700), withUsage(failReply(K::Timeout), 700), withUsage(failReply(K::Cancelled), 700),
                              withUsage(failReply(K::RateLimited, 429), 700), withUsage(failReply(K::SpendLimit, 402), 700)}) {
        Rig rig(dir, "usage", ring({{"a", 50}, {"b", 0}}));
        Double d(*rig.session, {reply});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        const auto r = p.send(request(1000));
        CHECK(!r.ok && r.failure.kind == reply.failure.kind && d.calls == 1);
        const auto l = ai::loadKeyRingLedger(rig.ledgerPath).value();
        CHECK(l.find("a")->spentMicros == 750 && l.find("a")->reservedMicros == 0);
        CHECK(l.find("a")->exhausted == (reply.failure.kind == K::SpendLimit));
        CHECK(l.active == (reply.failure.kind == K::SpendLimit ? "b" : "a"));
    }
    // 2. The same cut-off answer without usage keeps the worst case reserved.
    {
        Rig rig(dir, "no-usage", ring({{"a", 50}}));
        Double d(*rig.session, {cutOff()});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        CHECK(!p.send(request(1000)).ok);
        const auto l = ai::loadKeyRingLedger(rig.ledgerPath).value();
        CHECK(l.find("a")->spentMicros == 50 && l.find("a")->reservedMicros == 1000);
    }
    // 3. A settlement or a credit mark that cannot be written: the answer is returned, the next request is refused.
    for (const bool credit : {false, true}) {
        const fs::path file = dir / (credit ? "unsaved-credit.json" : "unsaved.json");
        auto start = ring({{"a", 0}, {"b", 0}});
        CHECK(ai::saveKeyRingLedger(mg::pathToUtf8(file), start).ok());
        int writes = 0;
        std::vector<ai::KeyRingNotice> notices;
        ai::KeyRingSession s(
            start,
            [&](const ai::KeyRingLedger& x) -> mg::Status {
                // Write 1 is the reservation, 2 the settlement, 3 the credit mark.
                if (++writes == (credit ? 3 : 2)) return mg::Status::fail("keyring.ledger_write", "planted: " + mg::pathToUtf8(file.filename()));
                return ai::saveKeyRingLedger(mg::pathToUtf8(file), x);
            },
            {}, [&](const ai::KeyRingNotice& n) { notices.push_back(n); });
        Double d(s, {credit ? failReply(K::SpendLimit, 402) : okReply(700)});
        ai::KeyRolloverProvider p(d, s, prices());
        const auto r = p.send(request(1000));
        CHECK(credit ? r.failure.kind == K::SpendLimit : r.ok && r.text == "{}");
        CHECK(countKind(notices, "ledger_unsaved") == 1);
        for (int i = 0; i < 2; ++i) {
            const auto next = p.send(request(1000));
            CHECK(!next.ok && next.failure.code == "keyring.ledger_unsaved" && next.failure.kind == K::SpendLimit);
            CHECK(next.failure.message.find(mg::pathToUtf8(file.filename())) != std::string::npos);
        }
        CHECK(d.calls == 1 && countKind(notices, "ledger_unsaved") == 1);
        const auto l = ai::loadKeyRingLedger(mg::pathToUtf8(file)).value();
        CHECK(l.find("a")->reservedMicros == (credit ? 0 : 1000) && l.find("a")->spentMicros == 0);
        // A restart reads the ledger again and sends.
        ai::KeyRingSession again(l, [&](const ai::KeyRingLedger& x) { return ai::saveKeyRingLedger(mg::pathToUtf8(file), x); });
        Double d2(again, {okReply(10)});
        ai::KeyRolloverProvider p2(d2, again, prices());
        CHECK(p2.send(request(1000)).ok && d2.calls == 1);
        CHECK(again.snapshot().find("a")->spentMicros == 10);
    }
    // 4. As before: a completed answer or a refusal without usage costs the worst case, a rate limit or a bad key nothing.
    {
        ai::StructuredResponse unreported = okReply(0);
        unreported.usage.reported = false;
        const std::vector<std::pair<ai::StructuredResponse, std::int64_t>> before = {
            {unreported, 1000}, {failReply(K::Refusal, 200), 1000}, {withUsage(failReply(K::Refusal, 200), 30), 30}, {failReply(K::RateLimited, 429), 0},
            {failReply(K::Authentication, 401), 0}};
        for (const auto& [reply, spent] : before) {
            Rig rig(dir, "as-before", ring({{"a", 0}}));
            Double d(*rig.session, {reply});
            ai::KeyRolloverProvider p(d, *rig.session, prices());
            (void)p.send(request(1000));
            const auto l = rig.session->snapshot();
            CHECK(l.find("a")->spentMicros == spent && l.find("a")->reservedMicros == 0);
        }
    }
    // 5. Every kind of the table, with the HTTP status it is refused with and without one.
    using C = ai::KeyRingCost;
    struct Row {
        K kind;
        int http;
        C refused, noStatus;
        bool knownFree = false;  // MG-5240
    };
    const std::vector<Row> table = {
        {K::None, 200, C::ChargeWorst, C::ChargeWorst},       {K::Refusal, 200, C::ChargeWorst, C::ChargeWorst},
        {K::SpendLimit, 402, C::Release, C::KeepReserved},    {K::InvalidRequest, 400, C::Release, C::Release, true},
        {K::Authentication, 401, C::Release, C::KeepReserved}, {K::Permission, 403, C::Release, C::KeepReserved},
        {K::NotFound, 404, C::Release, C::KeepReserved},      {K::RateLimited, 429, C::Release, C::KeepReserved},
        {K::ContextExhausted, 400, C::Release, C::KeepReserved, true}, {K::Offline, 200, C::KeepReserved, C::Release},
        {K::PolicyRefused, 200, C::KeepReserved, C::Release}, {K::ConsentRequired, 200, C::KeepReserved, C::Release},
        {K::CredentialMissing, 200, C::KeepReserved, C::Release}, {K::Unsupported, 200, C::KeepReserved, C::Release},
        {K::RemoteFallbackRefused, 200, C::KeepReserved, C::Release}, {K::LimitExceeded, 200, C::KeepReserved, C::Release},
        {K::Overloaded, 529, C::KeepReserved, C::KeepReserved}, {K::ServerError, 500, C::KeepReserved, C::KeepReserved},
        {K::Timeout, 408, C::KeepReserved, C::KeepReserved},  {K::Cancelled, 200, C::KeepReserved, C::KeepReserved},
        {K::Network, 200, C::KeepReserved, C::KeepReserved},  {K::MalformedResponse, 200, C::KeepReserved, C::KeepReserved}};
    std::set<K> kinds;
    for (const auto& row : table) {
        kinds.insert(row.kind);
        auto refused = ai::makeFailure(row.kind, "test.code", "", row.http);
        refused.knownFree = row.knownFree;
        CHECK(ai::keyRingCostWithoutUsage(refused) == row.refused);
        CHECK(ai::keyRingCostWithoutUsage(ai::makeFailure(row.kind, "test.code", "")) == row.noStatus);
    }
    CHECK(kinds.size() == static_cast<std::size_t>(K::ContextExhausted) + 1);  // the last kind of the list
    // MG-5240, ruling 457: a refusal costs nothing only with a status of the closed list. A 400 that nobody marked, and every other
    // status, keeps the worst case, whatever the error calls itself.
    for (const K kind : {K::InvalidRequest, K::Authentication, K::Permission, K::NotFound, K::RateLimited, K::ContextExhausted, K::SpendLimit}) {
        for (const int http : {401, 402, 403, 404, 413, 429}) CHECK(ai::keyRingCostWithoutUsage(ai::makeFailure(kind, "test.code", "", http)) == C::Release);
        for (const int http : {200, 405, 408, 409, 422, 424, 498, 499, 500, 503, 529}) CHECK(ai::keyRingCostWithoutUsage(ai::makeFailure(kind, "test.code", "", http)) == C::KeepReserved);
        CHECK(ai::keyRingCostWithoutUsage(ai::makeFailure(kind, "test.code", "", 400)) == (kind == K::SpendLimit ? C::Release : C::KeepReserved));
    }
    // An error inside a started answer, and an answer refused by the checks after it arrived.
    CHECK(ai::keyRingCostWithoutUsage(ai::makeFailure(K::InvalidRequest, "claude.invalid_request_error", "")) == C::KeepReserved);
    CHECK(ai::keyRingCostWithoutUsage(ai::makeFailure(K::LimitExceeded, "response.oversized", "")) == C::KeepReserved);
    // A billing error inside a started answer keeps the worst case of its key, and the next request uses the next key.
    {
        Rig rig(dir, "billing-inside", ring({{"a", 0}, {"b", 0}}));
        Double d(*rig.session, {failReply(K::SpendLimit), okReply(10)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        CHECK(!p.send(request(1000)).ok);
        const auto l = rig.session->snapshot();
        CHECK(l.find("a")->reservedMicros == 1000 && l.find("a")->spentMicros == 0 && l.find("a")->exhausted && l.active == "b");
    }
    // MG-5240: a billing error with a server's status isn't confirmed as not run, so no carry-over is stored and its cost stays.
    for (const int http : {500, 402}) {
        Rig rig(dir, "billing-status", ring({{"a", 0}, {"b", 0}}));
        Double d(*rig.session, {failReply(K::SpendLimit, http), okReply(10)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        CHECK(!p.send(request(1000)).ok);
        const auto l = rig.session->snapshot();
        CHECK(l.find("a")->reservedMicros == (http == 500 ? 1000 : 0) && l.find("a")->exhausted);
        CHECK(std::any_of(l.carryovers.begin(), l.carryovers.end(), [](const auto& c) { return c.state == "open"; }) == (http == 402));
    }
    std::printf("r6_multikey_check: OK failure_costs\n");
    return 0;
}

// ---------------- core.r6_multikey_terms (MG-3528) ----------------
int terms(const fs::path& dir) {
    // 1. A pre-feature ledger (no terms) loads and saves with the same bytes; malformed terms are a damaged ledger.
    {
        auto old = ring({{"k1", 5}, {"k2", 0}});
        for (auto& k : old.keys) k.terms.reset();
        const std::string file = mg::pathToUtf8(dir / "old.json");
        CHECK(ai::saveKeyRingLedger(file, old).ok());
        const std::string before = slurp(file);
        CHECK(before.find("terms") == std::string::npos);
        auto loaded = ai::loadKeyRingLedger(file);
        CHECK(loaded.ok() && !loaded.value().find("k1")->terms);
        CHECK(ai::saveKeyRingLedger(file, loaded.value()).ok() && slurp(file) == before);
        Json j = ai::ledgerToJson(old);
        Json bad = j;
        Json k0 = bad["keys"].asArray()[0];
        k0["terms"] = Json(JsonObject{{"version", Json("2026-11-01")}});  // source and recorded_at missing
        bad["keys"].mutArray()[0] = k0;
        CHECK(ai::ledgerFromJson(bad).error().code == "keyring.ledger_corrupt");
    }
    // 2. Recording: round trip, replace, unknown label, invalid and key-shaped values refused without repeating them.
    {
        Rig rig(dir, "record", ring({{"k1", 0}}));
        CHECK(rig.session->recordTerms("k1", "2026-11-01", "https://example.invalid/terms").ok());
        auto l = ai::loadKeyRingLedger(rig.ledgerPath).value();
        CHECK(l.find("k1")->terms && l.find("k1")->terms->version == "2026-11-01" &&
              l.find("k1")->terms->source == "https://example.invalid/terms" && !l.find("k1")->terms->recordedAt.empty());
        CHECK(rig.session->recordTerms("k1", "v2", "commercial terms PDF").ok());
        CHECK(ai::loadKeyRingLedger(rig.ledgerPath).value().find("k1")->terms->version == "v2");
        const Json view = ai::keyRingView(rig.session->snapshot(), {});
        CHECK(view["keys"].asArray()[0]["terms"]["source"].asString() == "commercial terms PDF");
        CHECK(rig.session->recordTerms("nosuch", "v", "s").error().code == "keyring.unknown_label");
        const std::string planted = std::string("sk-") + "ant-planted-not-a-key";
        const std::string longRun(48, 'Q');
        for (const std::string& badValue : {planted, longRun, std::string(), std::string("   "), std::string(201, 'x'), std::string("a\tb")}) {
            auto r = rig.session->recordTerms("k1", badValue, "s");
            CHECK(!r.ok() && r.error().code == "keyring.terms_invalid");
            CHECK(badValue.empty() || r.error().message.find(badValue) == std::string::npos);
            auto r2 = rig.session->recordTerms("k1", "v", badValue);
            CHECK(!r2.ok() && r2.error().code == "keyring.terms_invalid");
        }
        CHECK(ai::loadKeyRingLedger(rig.ledgerPath).value().find("k1")->terms->version == "v2");  // nothing saved
        CHECK(slurp(rig.ledgerPath).find(planted) == std::string::npos);
    }
    // 3. Preflight on a key without terms (stay and rollover): refused before anything changes, naming the fix.
    {
        auto l = ring({{"k1", 0}, {"k2", 0}});
        l.find("k1")->terms.reset();
        Rig rig(dir, "stay", l);
        Double d(*rig.session, {okReply(10)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        const auto r = p.send(request(1000));
        CHECK(!r.ok && r.failure.code == "keyring.terms_missing" && r.failure.kind == ai::FailureKind::PolicyRefused && d.calls == 0);
        CHECK(r.failure.message.find("studio keys terms k1 --version ... --source ...") != std::string::npos);
        const auto s = rig.session->snapshot();
        CHECK(s.active == "k1" && s.find("k1")->reservedMicros == 0 && s.rollovers.empty() && rig.journalCount() == 0);
        CHECK(rig.session->recordTerms("k1", "2026-11-01", "console terms page").ok());
        CHECK(p.send(request(1000)).ok && d.calls == 1);
    }
    {
        auto l = ring({{"k1", 199'990'000}, {"k2", 0}});
        l.find("k2")->terms.reset();
        Rig rig(dir, "roll", l);
        Double d(*rig.session, {okReply(10)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        const auto r = p.send(request(50'000));
        CHECK(!r.ok && r.failure.code == "keyring.terms_missing" && d.calls == 0);
        CHECK(r.failure.message.find("key k2 ") != std::string::npos);
        const auto s = rig.session->snapshot();
        CHECK(s.active == "k1" && s.rollovers.empty() && s.find("k2")->reservedMicros == 0);
    }
    std::printf("r6_multikey_check: OK terms\n");
    return 0;
}

// ---------------- core.r6_multikey_own_key (MG-4882) ----------------
struct MapVault : ai::KeyVault {
    std::map<std::string, std::string> items;
    mg::Status put(const std::string& label, const std::string& secret) override {
        items[label] = secret;
        return mg::okStatus();
    }
    mg::Result<bool> remove(const std::string& label) override { return items.erase(label) > 0; }
    bool has(const std::string& label) const override { return items.count(label) > 0; }
    std::optional<bool> holdsMarked(const std::string& label, const std::string& mark) const override {
        const auto it = items.find(label);
        if (it == items.end()) return std::nullopt;
        return ai::keyHasMark(it->second, mark);
    }
};

int ownKey(const fs::path& dir) {
    const std::string mine = "sk-ant-test-FAKE-own-0123456789abcdefghij", other = "sk-ant-test-FAKE-other-0123456789abcdefgh";
    const auto refused = [&](const std::string& name, ai::KeyRingLedger l, const std::string& label, int worst) -> int {
        auto vault = std::make_shared<MapVault>();
        vault->items = {{"k1", mine}, {"k2", mine}};
        for (auto& k : l.keys) k.mark = ai::makeKeyMark(mine);
        vault->items[label] = other;  // another ring stored its key under this label
        Rig rig(dir, name, l);
        rig.session->setKeyStore(vault);
        Double d(*rig.session, {okReply(10)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        const auto r = p.send(request(worst));
        CHECK(!r.ok && r.failure.code == "keyring.other_key" && r.failure.kind == ai::FailureKind::PolicyRefused && d.calls == 0);
        CHECK(r.failure.message.find("stored under \"" + label + "\"") != std::string::npos);
        CHECK(r.failure.message.find("this ring added as \"" + label + "\"") != std::string::npos);
        CHECK(r.failure.message.find("sk-ant") == std::string::npos);
        const auto s = rig.session->snapshot();
        CHECK(s.active == "k1" && s.combinedReservedMicros() == 0 && s.rollovers.empty() && rig.journalCount() == 0 && rig.notices.empty());
        vault->items[label] = mine;  // with the ring's own key the same request goes out
        CHECK(p.send(request(worst)).ok && d.calls == 1);
        return 0;
    };
    // The key in use, and the key a full one would hand over to.
    if (refused("own-stay", ring({{"k1", 0}, {"k2", 0}}), "k1", 1000)) return 1;
    if (refused("own-roll", ring({{"k1", 199'990'000}, {"k2", 0}}), "k2", 50'000)) return 1;
    // An entry from before the check value cannot tell and works as before; a key that is gone keeps its own answer.
    {
        auto vault = std::make_shared<MapVault>();
        vault->items = {{"k1", other}};
        Rig rig(dir, "own-old", ring({{"k1", 0}}));
        rig.session->setKeyStore(vault);
        Double d(*rig.session, {okReply(10)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        CHECK(p.send(request(1000)).ok && d.calls == 1);
        vault->items.clear();
        const auto r = p.send(request(1000));
        CHECK(!r.ok && r.failure.code == "keyring.all_keys_exhausted" && d.calls == 1);
    }
    std::printf("r6_multikey_check: OK own_key\n");
    return 0;
}

MG_TEST_MAIN_ARGS(r6_multikey_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: r6_multikey_check rollover|caps|no_resend|hard_stop|failure_costs|terms|own_key <scratch dir>\n");
        return 2;
    }
    const std::string mode = argv[1];
    const fs::path dir = mg::pathFromUtf8(argv[2]);
    std::error_code ec;
    fs::create_directories(dir, ec);
    if (mode == "rollover") return rollover(dir);
    if (mode == "caps") return caps(dir);
    if (mode == "no_resend") return noResend(dir);
    if (mode == "hard_stop") return hardStop(dir);
    if (mode == "failure_costs") return failureCosts(dir);
    if (mode == "terms") return terms(dir);
    if (mode == "own_key") return ownKey(dir);
    std::fprintf(stderr, "unknown mode %s\n", mode.c_str());
    return 2;
}
