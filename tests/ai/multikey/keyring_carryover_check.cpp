// MG-1377 (CAP-0091): the key ring stores one carry-over after a confirmed unprocessed credit refusal (storage part; the
// carried-over send itself is not built). Qt-free; in-process provider doubles and planted labels only (no key text, no
// network, 0 USD). specs/1377-mg-1377-privacy-provider-spend-ledger-system-persist.
//   keyring_carryover_check ac01 <scratch dir>   backlog.cap_0091.ac01_credit_refusal_one_subsequent_key
//   keyring_carryover_check ac02 <scratch dir>   backlog.cap_0091.ac02_timeout_never_replays
//   keyring_carryover_check ac03 <scratch dir>   backlog.cap_0091.ac03_integer_accounting_matches
// Prints "keyring_carryover_check: OK <case>" on success.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {

namespace fs = std::filesystem;
namespace ai = mg::ai;
using mg::Json;

constexpr const char* kModel = "claude-test";

// Planted price: input free, output 3 USD per million tokens. The test's own oracle: a request's worst case in micro-USD
// is 3 * max_tokens and a reported answer costs 3 * output tokens (whole numbers, no product helper).
constexpr std::int64_t kOutMicrosPerToken = 3;
ai::PriceTable prices() {
    ai::PriceTable t;
    ai::ModelPrice p;
    p.model = kModel;
    p.inputPerMTok = 0.0;
    p.outputPerMTok = 3.0;
    (void)t.set(p);
    return t;
}

std::string slurp(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

ai::StructuredRequest request(int maxTokens, const std::string& text = "hello") {
    ai::StructuredRequest r;
    r.model = kModel;
    r.system = "s";
    ai::ChatTurn u;
    u.role = "user";
    u.text = text;
    r.turns.push_back(u);
    r.maxTokens = maxTokens;
    return r;
}

// A request whose history holds one tool call and its result: its version-1 and version-2 identities differ.
ai::StructuredRequest toolRequest(int maxTokens) {
    ai::StructuredRequest r = request(maxTokens);
    ai::ChatTurn a;
    a.role = "assistant";
    a.toolCalls.push_back(ai::ToolCall{"t1", "score_summary", Json::object()});
    r.turns.push_back(a);
    ai::ChatTurn u;
    u.role = "user";
    u.toolResults.push_back(ai::ToolResult{"t1", "planted result", false});
    r.turns.push_back(u);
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

// Scripted counting double: returns the scripted replies in order and counts every call.
class Double : public ai::ModelProvider {
public:
    explicit Double(std::vector<ai::StructuredResponse> script) : script_(std::move(script)) {}
    std::string name() const override { return "claude"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::offlineCapabilities(); }
    std::function<void()> onSend;  // runs while the request is out
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        if (onSend) onSend();
        auto r = script_.at(std::min<std::size_t>(calls, script_.size() - 1));
        ++calls;
        return r;
    }
    std::size_t calls = 0;

private:
    std::vector<ai::StructuredResponse> script_;
};

ai::KeyRingLedger ring(std::initializer_list<const char*> labels) {
    ai::KeyRingLedger l;
    for (const char* label : labels) {
        (void)ai::addKey(l, label);
        l.find(label)->terms = ai::KeyTerms{"2026-11-01", "test fixture terms", "2026-12-18T00:00:00.000Z"};  // MG-3528
    }
    return l;
}

// Every persisted ledger in order; optionally saved to a file; write number `failAt` (1-based) fails.
struct Rig {
    std::vector<ai::KeyRingLedger> writes;
    std::vector<ai::KeyRingNotice> notices;
    std::string file;  // "" = in memory only
    int failAt = 0;
    std::unique_ptr<ai::KeyRingSession> session;

    explicit Rig(ai::KeyRingLedger l, std::string fileUtf8 = std::string()) : file(std::move(fileUtf8)) {
        if (!file.empty()) {
            std::error_code ec;
            fs::remove(mg::pathFromUtf8(file), ec);
        }
        int tick = 0;
        session = std::make_unique<ai::KeyRingSession>(
            std::move(l),
            [this](const ai::KeyRingLedger& x) -> mg::Status {
                if (static_cast<int>(writes.size()) + 1 == failAt) {
                    writes.push_back(ai::KeyRingLedger{});  // the failed write keeps its number
                    return mg::Status::fail("keyring.ledger_write", "planted write failure");
                }
                writes.push_back(x);
                return file.empty() ? mg::okStatus() : ai::saveKeyRingLedger(file, x);
            },
            ai::KeyRingSession::JournalSink{}, [this](const ai::KeyRingNotice& n) { notices.push_back(n); },
            [tick]() mutable { return "2026-12-06T00:00:0" + std::to_string((tick++) % 10) + ".000Z"; });
        session->setCredentialCheck([](const std::string&) { return true; });
    }
};

std::size_t countKind(const std::vector<ai::KeyRingNotice>& n, const std::string& kind) {
    return static_cast<std::size_t>(std::count_if(n.begin(), n.end(), [&](const ai::KeyRingNotice& x) { return x.kind == kind; }));
}

std::string plantedHash(std::size_t i) {
    char buf[80];
    std::snprintf(buf, sizeof buf, "%064llx", static_cast<unsigned long long>(i));
    return buf;
}

// ---------------- AC-1: a confirmed credit refusal stores one carry-over, with the rollover ----------------
int ac01() {
    const ai::StructuredRequest req = toolRequest(1000);
    const std::string identity = ai::requestHash(req, 2);
    CHECK(identity != ai::requestHash(req, 1));  // precondition: the tool call is part of version 2 only
    const std::int64_t worst = kOutMicrosPerToken * 1000;
    // 1. HTTP 400 credit refusal without usage on a: one call, a rollover to b and one open carry-over in the same write.
    {
        Rig rig(ring({"a", "b", "c"}));
        Double d({failReply(ai::FailureKind::SpendLimit, 400), failReply(ai::FailureKind::SpendLimit, 400)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        const auto r = p.send(req);
        CHECK(!r.ok && r.failure.kind == ai::FailureKind::SpendLimit && r.failure.code == "test.spend_limit");
        CHECK(r.failure.message == "planted spend_limit");  // the refusal's text is the provider's, unchanged
        CHECK(d.calls == 1);
        const auto l = rig.session->snapshot();
        CHECK(l.active == "b" && l.find("a")->exhausted);
        CHECK(l.find("a")->spentMicros == 0 && l.find("a")->reservedMicros == 0);
        CHECK(l.rollovers.size() == 1 && l.rollovers[0].reason == ai::RolloverReason::CreditExhausted);
        CHECK(l.carryovers.size() == 1);
        const ai::Carryover& c = l.carryovers[0];
        CHECK(c.id == "co-1" && c.requestSha256 == identity && c.from == "a" && c.to == "b");
        CHECK(c.state == "open" && c.usedAt.empty() && c.outcome.empty());
        CHECK(c.releasedMicros == worst && c.reservedMicros == 0 && c.chargedMicros == 0);
        CHECK(c.refusedAt == l.rollovers[0].at);
        // Same write: the first persisted ledger holding the rollover also holds the carry-over, and none holds one without it.
        bool seen = false;
        for (const auto& w : rig.writes) {
            CHECK(w.carryovers.size() <= w.rollovers.size());
            if (!seen && w.rollovers.size() == 1) {
                CHECK(w.carryovers.size() == 1);
                seen = true;
            }
        }
        CHECK(seen);
        // Announced as in MG-871: one rollover notice, nothing else.
        CHECK(rig.notices.size() == 1 && countKind(rig.notices, "rollover") == 1);
        // Looked up by identity only.
        const auto open = rig.session->openCarryover(identity);
        CHECK(open && open->id == "co-1" && open->to == "b");
        CHECK(!rig.session->openCarryover(ai::requestHash(req, 1)));
        CHECK(!rig.session->openCarryover(ai::requestHash(request(1000, "another"), 2)));
        // The ring view lists the row with its documented fields and no request hash.
        const Json view = ai::keyRingView(rig.session->snapshot(), {});
        CHECK(view["carryovers"].isArray() && view["carryovers"].size() == 1);
        const Json& row = view["carryovers"].asArray()[0];
        for (const char* f : {"id", "from", "to", "state", "refused_at", "used_at", "released_usd", "reserved_usd", "charged_usd", "outcome"})
            CHECK(row.contains(f));
        CHECK(row.asObject().size() == 10 && !row.contains("request_sha256"));
        CHECK(row["id"].asString() == "co-1" && row["state"].asString() == "open");
        CHECK(view.dump().find(identity) == std::string::npos);
        // 2. The same request refused for credit again (a plain send, now on b): no second carry-over for that identity.
        const auto again = p.send(req);
        CHECK(!again.ok && again.failure.kind == ai::FailureKind::SpendLimit);
        CHECK(d.calls == 2);
        const auto l2 = rig.session->snapshot();
        CHECK(l2.active == "c" && l2.rollovers.size() == 2);
        CHECK(l2.carryovers.size() == 1 && l2.carryovers[0].to == "b");
    }
    // 3. The last usable key: the ring stops (all_keys_exhausted) and stores no carry-over.
    {
        Rig rig(ring({"a"}));
        Double d({failReply(ai::FailureKind::SpendLimit, 400)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        CHECK(!p.send(req).ok && d.calls == 1);
        const auto l = rig.session->snapshot();
        CHECK(l.active.empty() && l.rollovers.size() == 1 && l.rollovers[0].reason == ai::RolloverReason::AllKeysExhausted);
        CHECK(l.carryovers.empty() && !rig.session->openCarryover(identity));
    }
    // 4. A full list: keyring.carryover_full, the rollover still happens; the planted records are kept.
    {
        auto planted = ring({"a", "b"});
        for (std::size_t i = 1; i <= ai::kMaxCarryoverRecords; ++i) {
            ai::Carryover c;
            c.id = "co-" + std::to_string(i);
            c.requestSha256 = plantedHash(i);
            c.from = "a";
            c.to = "b";
            c.refusedAt = "2026-12-05T00:00:00.000Z";
            c.state = "used";
            planted.carryovers.push_back(c);
        }
        Rig rig(planted);
        const auto s = rig.session->creditExhausted("a", identity, worst, true);
        CHECK(!s.ok() && s.error().code == "keyring.carryover_full");
        const auto l = rig.session->snapshot();
        CHECK(l.active == "b" && l.rollovers.size() == 1 && l.carryovers.size() == ai::kMaxCarryoverRecords);
        CHECK(!rig.session->openCarryover(identity));
        CHECK(rig.writes.size() == 1);
        CHECK(countKind(rig.notices, "carryover_full") == 1 && countKind(rig.notices, "rollover") == 1);
        // ... and through a send, whose own reply stays the provider's refusal: the full list is said, one call was made.
        Rig sent(planted);
        Double d({failReply(ai::FailureKind::SpendLimit, 400)});
        ai::KeyRolloverProvider p(d, *sent.session, prices());
        const auto r = p.send(req);
        CHECK(!r.ok && r.failure.code == "test.spend_limit" && d.calls == 1);
        CHECK(countKind(sent.notices, "carryover_full") == 1);
        for (const auto& n : sent.notices) CHECK(n.text.find(identity) == std::string::npos);
    }
    // 5. A direct call: an identity that already has a used carry-over gets no second one, the rollover still happens.
    {
        auto planted = ring({"a", "b", "c"});
        ai::Carryover c;
        c.id = "co-7";
        c.requestSha256 = identity;
        c.from = "c";
        c.to = "a";
        c.refusedAt = "2026-12-05T00:00:00.000Z";
        c.state = "used";
        planted.carryovers.push_back(c);
        Rig rig(planted);
        CHECK(rig.session->creditExhausted("a", identity, worst, true).ok());
        auto l = rig.session->snapshot();
        CHECK(l.active == "b" && l.carryovers.size() == 1);
        // Another identity gets the next id after the highest one (ids are never reused).
        CHECK(rig.session->creditExhausted("b", plantedHash(42), worst, true).ok());
        l = rig.session->snapshot();
        CHECK(l.active == "c" && l.carryovers.size() == 2 && l.carryovers[1].id == "co-8" && l.carryovers[1].from == "b");
    }
    std::printf("keyring_carryover_check: OK ac01\n");
    return 0;
}

// ---------------- AC-2: an uncertain or unconfirmed refusal stores nothing ----------------
int ac02() {
    const ai::StructuredRequest req = request(1000);
    const std::string identity = ai::requestHash(req, 2);
    const std::int64_t worst = kOutMicrosPerToken * 1000;
    using K = ai::FailureKind;
    // 1. Every uncertain kind: one call, the worst case held on a, no rollover, no carry-over.
    for (K k : {K::Timeout, K::Network, K::Cancelled, K::ServerError, K::Overloaded, K::MalformedResponse}) {
        Rig rig(ring({"a", "b"}));
        Double d({failReply(k, k == K::ServerError ? 500 : (k == K::Overloaded ? 529 : 0)), okReply(1)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        const auto r = p.send(req);
        CHECK(!r.ok && r.failure.kind == k);
        CHECK(d.calls == 1);
        const auto l = rig.session->snapshot();
        CHECK(l.active == "a" && l.rollovers.empty() && l.carryovers.empty());
        CHECK(l.find("a")->reservedMicros == worst && l.find("a")->spentMicros == 0);
        CHECK(!rig.session->openCarryover(identity));
    }
    // 2. A credit refusal without an HTTP error status (inside a started answer): the MG-871 rollover, the worst case kept,
    //    no carry-over.
    {
        Rig rig(ring({"a", "b"}));
        Double d({failReply(K::SpendLimit)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        CHECK(!p.send(req).ok && d.calls == 1);
        const auto l = rig.session->snapshot();
        CHECK(l.active == "b" && l.rollovers.size() == 1 && l.find("a")->reservedMicros == worst);
        CHECK(l.carryovers.empty() && !rig.session->openCarryover(identity));
    }
    // 3. A credit refusal with reported usage: charged, rolled over, no carry-over (the provider processed something).
    {
        Rig rig(ring({"a", "b"}));
        auto reply = failReply(K::SpendLimit, 402);
        reply.usage.outputTokens = 10;
        reply.usage.reported = true;
        Double d({reply});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        CHECK(!p.send(req).ok && d.calls == 1);
        const auto l = rig.session->snapshot();
        CHECK(l.active == "b" && l.find("a")->spentMicros == kOutMicrosPerToken * 10 && l.carryovers.empty());
    }
    // 4. A refusal that is not a credit refusal (rate limit, bad key): no rollover, no carry-over.
    for (const auto& reply : {failReply(K::RateLimited, 429), failReply(K::Authentication, 401)}) {
        Rig rig(ring({"a", "b"}));
        Double d({reply});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        CHECK(!p.send(req).ok && d.calls == 1);
        const auto l = rig.session->snapshot();
        CHECK(l.active == "a" && l.rollovers.empty() && l.carryovers.empty());
    }
    // 5. The write holding the credit mark fails (write 1 reservation, 2 settlement, 3 credit mark): neither the rollover
    //    nor a carry-over is stored, and the session refuses the next request.
    {
        Rig rig(ring({"a", "b"}));
        rig.failAt = 3;
        Double d({failReply(K::SpendLimit, 400), okReply(1)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        CHECK(!p.send(req).ok && d.calls == 1);
        const auto l = rig.session->snapshot();
        CHECK(l.active == "a" && l.rollovers.empty() && l.carryovers.empty());
        const auto next = p.send(req);
        CHECK(!next.ok && next.failure.code == "keyring.ledger_unsaved" && d.calls == 1);
    }
    // 6. A direct call with confirmedUnprocessed false stores nothing.
    {
        Rig rig(ring({"a", "b"}));
        CHECK(rig.session->creditExhausted("a", identity, worst, false).ok());
        const auto l = rig.session->snapshot();
        CHECK(l.active == "b" && l.carryovers.empty());
    }
    std::printf("keyring_carryover_check: OK ac02\n");
    return 0;
}

// ---------------- AC-3: whole micro-USD amounts against the test's own count; ledger bytes ----------------
int ac03(const fs::path& dir) {
    using K = ai::FailureKind;
    const int maxTokens = 1234;
    const std::int64_t worst = kOutMicrosPerToken * maxTokens;  // oracle: 3702
    const std::int64_t answered = kOutMicrosPerToken * 500;     // oracle: 1500
    // 1. Credit refusal on a (released), then the next request on b answered with usage; saved, reloaded, compared.
    const std::string file = mg::pathToUtf8(dir / "carry.json");
    {
        Rig rig(ring({"a", "b"}), file);
        Double d({failReply(K::SpendLimit, 400), okReply(500)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        CHECK(!p.send(request(maxTokens)).ok);
        CHECK(p.send(request(maxTokens, "next")).ok);
        CHECK(d.calls == 2);
    }
    {
        auto loaded = ai::loadKeyRingLedger(file);
        CHECK(loaded.ok());
        const auto& l = loaded.value();
        CHECK(l.find("a")->spentMicros == 0 && l.find("a")->reservedMicros == 0);
        CHECK(l.find("b")->spentMicros == answered && l.find("b")->reservedMicros == 0);
        CHECK(l.carryovers.size() == 1);
        const auto& c = l.carryovers[0];
        CHECK(c.releasedMicros == worst && c.reservedMicros == 0 && c.chargedMicros == 0);
        CHECK(c.requestSha256 == ai::requestHash(request(maxTokens), 2) && c.from == "a" && c.to == "b" && c.state == "open");
        // Round trip: the file holds "carryovers" and saves again with the same bytes.
        const std::string before = slurp(mg::pathFromUtf8(file));
        CHECK(before.find("\"carryovers\"") != std::string::npos);
        CHECK(ai::saveKeyRingLedger(file, l).ok() && slurp(mg::pathFromUtf8(file)) == before);
        // Damaged carry-overs are a damaged ledger, never reset.
        const Json good = ai::ledgerToJson(l);
        CHECK(ai::ledgerFromJson(good).ok());
        const auto damaged = [&](const char* field, const Json& value) {
            Json j = good;
            Json c0 = j["carryovers"].asArray()[0];
            c0[field] = value;
            j["carryovers"].mutArray()[0] = c0;
            return ai::ledgerFromJson(j);
        };
        CHECK(damaged("request_sha256", Json(std::string(64, 'A'))).error().code == "keyring.ledger_corrupt");
        CHECK(damaged("request_sha256", Json("abc")).error().code == "keyring.ledger_corrupt");
        CHECK(damaged("to", Json("zz")).error().code == "keyring.ledger_corrupt");
        CHECK(damaged("state", Json("spent")).error().code == "keyring.ledger_corrupt");
        CHECK(damaged("outcome", Json("maybe")).error().code == "keyring.ledger_corrupt");
        CHECK(damaged("released_micros", Json(-1)).error().code == "keyring.ledger_corrupt");
        CHECK(damaged("charged_micros", Json(0.5)).error().code == "keyring.ledger_corrupt");
        CHECK(damaged("id", Json("co-0")).error().code == "keyring.ledger_corrupt");
        CHECK(damaged("extra", Json(1)).error().code == "keyring.ledger_corrupt");
        Json twice = good;
        twice["carryovers"].push(twice["carryovers"].asArray()[0]);  // the same id twice
        CHECK(ai::ledgerFromJson(twice).error().code == "keyring.ledger_corrupt");
        Json empty = good;
        empty["carryovers"] = Json::array();  // never written empty
        CHECK(ai::ledgerFromJson(empty).error().code == "keyring.ledger_corrupt");
    }
    // 1b. A price with an input part: the released amount is the one held while the request was out, and a reported answer
    //     costs its input and its output tokens (oracle: 1 micro-USD per input token, 3 per output token).
    {
        ai::PriceTable both;
        ai::ModelPrice m;
        m.model = kModel;
        m.inputPerMTok = 1.0;
        m.outputPerMTok = 3.0;
        (void)both.set(m);
        Rig rig(ring({"a", "b"}));
        auto answer = okReply(500);
        answer.usage.inputTokens = 100;
        Double d({failReply(K::SpendLimit, 400), answer});
        std::int64_t heldOnA = 0;
        d.onSend = [&] {
            if (d.calls == 0) heldOnA = rig.session->snapshot().find("a")->reservedMicros;
        };
        ai::KeyRolloverProvider p(d, *rig.session, both);
        CHECK(!p.send(request(maxTokens)).ok && p.send(request(maxTokens, "next")).ok && d.calls == 2);
        const auto l = rig.session->snapshot();
        CHECK(heldOnA > worst);  // the input part is in it
        CHECK(l.carryovers.size() == 1 && l.carryovers[0].releasedMicros == heldOnA);
        CHECK(l.find("a")->reservedMicros == 0 && l.find("a")->spentMicros == 0);
        CHECK(l.find("b")->spentMicros == 100 + answered && l.find("b")->reservedMicros == 0);
    }
    // 2. A timeout on a: the oracle's worst case stays reserved on a, nothing released, no carry-over in the file.
    const std::string held = mg::pathToUtf8(dir / "held.json");
    {
        Rig rig(ring({"a", "b"}), held);
        Double d({failReply(K::Timeout)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        CHECK(!p.send(request(maxTokens)).ok && d.calls == 1);
    }
    {
        const auto l = ai::loadKeyRingLedger(held).value();
        CHECK(l.find("a")->reservedMicros == worst && l.find("a")->spentMicros == 0 && l.find("b")->reservedMicros == 0);
        CHECK(l.carryovers.empty() && slurp(mg::pathFromUtf8(held)).find("carryovers") == std::string::npos);
    }
    // 3. An MG-871 ledger (no carry-over field) loads, is used without a credit refusal and keeps its form; a save of
    //    the loaded ledger gives the same bytes.
    {
        const fs::path old = dir / "old.json";
        {
            std::ofstream o(old, std::ios::binary | std::ios::trunc);
            o << "{\"active\":\"a\",\"combined_cap_micros\":1000000000,\"format\":\"mg.keyring_ledger/1\",\"keys\":[{\"cap_micros\":200000000,"
                 "\"exhausted\":false,\"label\":\"a\",\"removed\":false,\"reserved_micros\":0,\"spent_micros\":12,\"terms\":{\"recorded_at\":"
                 "\"2026-12-18T00:00:00.000Z\",\"source\":\"test fixture terms\",\"version\":\"2026-11-01\"}}],\"rollovers\":[]}";
        }
        auto loaded = ai::loadKeyRingLedger(mg::pathToUtf8(old));
        CHECK(loaded.ok() && loaded.value().carryovers.empty() && loaded.value().find("a")->spentMicros == 12);
        CHECK(ai::saveKeyRingLedger(mg::pathToUtf8(old), loaded.value()).ok());
        const std::string first = slurp(old);
        CHECK(first.find("carryovers") == std::string::npos);
        auto again = ai::loadKeyRingLedger(mg::pathToUtf8(old));
        CHECK(again.ok() && ai::saveKeyRingLedger(mg::pathToUtf8(old), again.value()).ok() && slurp(old) == first);
        CHECK(ai::ledgerToJson(again.value()).dump() == ai::ledgerToJson(loaded.value()).dump());
        // Used: an answered request moves only the amounts.
        Rig rig(again.value(), mg::pathToUtf8(old));
        Double d({okReply(7)});
        ai::KeyRolloverProvider p(d, *rig.session, prices());
        CHECK(p.send(request(maxTokens)).ok);
        const std::string after = slurp(old);
        CHECK(after.find("carryovers") == std::string::npos);
        const auto used = ai::loadKeyRingLedger(mg::pathToUtf8(old)).value();
        CHECK(used.find("a")->spentMicros == 12 + kOutMicrosPerToken * 7 && used.find("a")->reservedMicros == 0);
    }
    // 4. A ledger file written by the program before carry-overs existed (the Qt-free host of c3c9a59fe9, `studio keys terms`,
    //    planted labels): this version loads it and saves the same bytes.
    {
        static const char* const kOlder = R"J({
  "active": "b",
  "combined_cap_micros": 1000000000,
  "format": "mg.keyring_ledger/1",
  "keys": [
    {
      "cap_micros": 200000000,
      "exhausted": true,
      "label": "a",
      "removed": false,
      "reserved_micros": 0,
      "spent_micros": 12,
      "terms": {
        "recorded_at": "2026-12-18T00:00:00.000Z",
        "source": "test fixture terms",
        "version": "2026-11-01"
      }
    },
    {
      "cap_micros": 200000000,
      "exhausted": false,
      "label": "b",
      "removed": false,
      "reserved_micros": 40,
      "spent_micros": 3702,
      "terms": {
        "recorded_at": "2026-12-25T23:20:16.180Z",
        "source": "test fixture terms",
        "version": "2026-11-01"
      }
    }
  ],
  "rollovers": []
}
)J";
        const fs::path file4 = dir / "older-program.json";
        {
            std::ofstream o(file4, std::ios::binary | std::ios::trunc);
            o << kOlder;
        }
        auto loaded = ai::loadKeyRingLedger(mg::pathToUtf8(file4));
        CHECK(loaded.ok() && loaded.value().active == "b" && loaded.value().find("b")->reservedMicros == 40);
        CHECK(ai::saveKeyRingLedger(mg::pathToUtf8(file4), loaded.value()).ok() && slurp(file4) == kOlder);
    }
    std::printf("keyring_carryover_check: OK ac03\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(keyring_carryover_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: keyring_carryover_check ac01|ac02|ac03 <scratch dir>\n");
        return 2;
    }
    const std::string mode = argv[1];
    const fs::path dir = mg::pathFromUtf8(argv[2]);
    std::error_code ec;
    fs::create_directories(dir, ec);
    if (mode == "ac01") return ac01();
    if (mode == "ac02") return ac02();
    if (mode == "ac03") return ac03(dir);
    std::fprintf(stderr, "unknown case %s\n", mode.c_str());
    return 2;
}
