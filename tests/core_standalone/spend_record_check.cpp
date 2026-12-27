// MG-1337 part 1 (CAP-0051): per-request cost records, mock providers and planted usage only; nothing is sent to any
// provider. Every amount is compared with an independent fixed-point answer key written here (its own ceil(n*r/10^6) on
// integer rates given as literals), never with the library's pricing. Sub-cases: ac01 usage per attempted task, ac03 integer
// micro-USD round trip, ac04 cache write and read apart, ac06 uncached reference, ac07 per-task denominator, ac08 only
// endpoint values labelled reported (with the privacy rule). ac02 and ac05 belong to part 2.
#include "mg_test_main.h"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/ai/spend_record.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"

namespace {
using namespace mg;
using namespace mg::ai;
using I64 = std::int64_t;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

// ---------------- the independent answer key ----------------
// ceil(n * r / 10^6) for the small counts and rates used here (n * r stays far below 2^63).
I64 keyCeil(I64 n, I64 r) { return (n * r + 999999) / 1000000; }
I64 keyHalfUp(I64 total, I64 d) { return (2 * total + d) / (2 * d); }

// Rates of the key in micro-USD per million tokens, as integers (the prices below are the same values in USD).
struct KeyRates {
    I64 in, out, write, read;
};
constexpr KeyRates kBoundary{900000, 4500000, 1125000, 300000};  // 0.9, 4.5, 1.125, 0.3 USD per million tokens
constexpr KeyRates kBase{3000000, 15000000, 3750000, 300000};    // 3.0, 15.0, 3.75, 0.3

PriceTable pricesOf(double in, double out, double cacheWrite, double cacheRead) {
    PriceTable t;
    (void)t.set({"m", in, out, cacheWrite, cacheRead, "USD"});
    return t;
}
SpendTariff tariffOf(const PriceTable& p) {
    auto t = spendTariffFromPrices(p, "m");
    check(t.ok(), "the tariff is made from exact prices");
    return t.ok() ? t.value() : SpendTariff{};
}

StructuredRequest makeRequest(int maxTokens = 50, const std::string& system = "stable system text") {
    StructuredRequest r;
    r.model = "m";
    r.system = system;
    r.role = "composer";
    ChatTurn t;
    t.role = "user";
    t.text = "write the bass line";
    r.turns.push_back(t);
    r.maxTokens = maxTokens;
    return r;
}

StructuredResponse answeredWith(I64 in, I64 cacheRead, I64 cacheWrite, I64 write1h, I64 out) {
    StructuredResponse r;
    r.ok = true;
    r.model = "m";
    r.stopReason = StopReason::EndTurn;
    r.usage.inputTokens = in;
    r.usage.cacheReadInputTokens = cacheRead;
    r.usage.cacheCreationInputTokens = cacheWrite;
    r.usage.cacheCreation1hInputTokens = write1h;
    r.usage.outputTokens = out;
    r.usage.reported = true;
    return r;
}
StructuredResponse failedAnswer(FailureKind k, const std::string& code, int http = 0) {
    StructuredResponse r;
    r.model = "m";
    r.failure = makeFailure(k, code, "planted failure", http);
    return r;
}

SpendObservation observeOf(const StructuredRequest& req, const StructuredResponse& resp, const SpendTariff& t, bool sent = true) {
    SpendObservation o;
    o.request = &req;
    o.response = &resp;
    o.model = "m";
    o.sent = sent;
    o.tariff = t;
    o.worstMicros = spendWorstCaseMicros(req, t);
    return o;
}
std::optional<SpendRecord> makeRec(const SpendObservation& o, const std::string& id, const std::string& task = "cell-1/composer") {
    auto r = makeSpendRecord(o, SpendContext{id, task, "", "research"});
    check(r.ok(), "record " + id + " is made" + (r.ok() ? std::string() : " (" + r.error().code + ")"));
    if (!r.ok()) return std::nullopt;
    return r.value();
}

// A fresh folder for the record files of one sub-case, removed at the end.
struct TempDir {
    std::filesystem::path path;
    explicit TempDir(const std::string& tag) {
        path = std::filesystem::temp_directory_path() /
               ("mg_spend_record_check_" + tag + "_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        std::error_code ec;
        std::filesystem::create_directories(path, ec);
    }
    ~TempDir() {
        std::error_code ec;
        std::filesystem::remove_all(path, ec);
    }
};

// Writes the records to a new file and reads them back.
std::vector<SpendRecord> roundTrip(const std::filesystem::path& file, const std::vector<SpendRecord>& records) {
    auto f = SpendRecordFile::open(file, SpendOpening{"research", "", {}});
    check(f.ok(), "the record file opens");
    if (!f.ok()) return {};
    for (const auto& r : records) check(f.value()->append(r).ok(), "record " + r.request + " is written");
    auto back = readSpendRecords(file);
    check(back.ok(), "the record file reads back" + (back.ok() ? std::string() : " (" + back.error().message + ")"));
    if (!back.ok()) return {};
    check(back.value().records.size() == records.size(), "every record reads back");
    for (std::size_t i = 0; i < records.size() && i < back.value().records.size(); ++i)
        check(back.value().records[i] == records[i], "record " + records[i].request + " is identical after the round trip");
    return back.value().records;
}

const TokenCount& tokenOf(const SpendRecord& r, const std::string& c) {
    static const TokenCount kNone;
    const auto it = r.tokens.find(c);
    return it == r.tokens.end() ? kNone : it->second;
}
bool isReported(const SpendRecord& r, const std::string& c, I64 v) {
    const TokenCount& t = tokenOf(r, c);
    return t.origin == TokenOrigin::Reported && t.value && *t.value == v;
}
bool isMissing(const SpendRecord& r, const std::string& c) {
    const TokenCount& t = tokenOf(r, c);
    return t.origin == TokenOrigin::Missing && !t.value;
}

// ---------------- ac03: integer micro-USD round trip ----------------
int ac03() {
    const SpendTariff t = tariffOf(pricesOf(0.9, 4.5, 1.125, 0.3));
    check(spendRate(t, "input") == kBoundary.in && spendRate(t, "output") == kBoundary.out && spendRate(t, "cache_write_5m") == kBoundary.write &&
              spendRate(t, "cache_read") == kBoundary.read && !spendRate(t, "cache_write_1h"),
          "the decimal prices become the key's integer rates; the 1-hour write has no price of its own");
    {
        const auto bad = spendTariffFromPrices(pricesOf(0.0000005, 4.5, 1.125, 0.3), "m");
        check(!bad.ok() && bad.error().code == kSpendTariffNotExactCode, "a price with more than six fraction digits is refused (spend_tariff.not_exact)");
    }
    const StructuredRequest req = makeRequest();
    std::vector<SpendRecord> written;
    // Usage exactly on a micro-USD boundary in every class, then one token past it.
    struct Case {
        const char* id;
        I64 in, read, write, out;
    };
    const Case cases[] = {{"on", 10, 10, 8, 2}, {"past", 11, 11, 9, 3}};
    for (const auto& c : cases) {
        const StructuredResponse resp = answeredWith(c.in, c.read, c.write, 0, c.out);
        const auto r = makeRec(observeOf(req, resp, t), c.id);
        if (!r) continue;
        const I64 billed = keyCeil(c.in, kBoundary.in) + keyCeil(c.read, kBoundary.read) + keyCeil(c.write, kBoundary.write) + keyCeil(c.out, kBoundary.out);
        const I64 uncached = keyCeil(c.in + c.read + c.write, kBoundary.in) + keyCeil(c.out, kBoundary.out);
        check(r->billedMicros == billed, std::string("ac03 ") + c.id + ": billed equals the answer key");
        check(r->bookedMicros == billed && r->outcome == SpendOutcome::ChargedReported, std::string("ac03 ") + c.id + ": booked equals billed");
        check(r->uncachedEquivalentMicros == uncached, std::string("ac03 ") + c.id + ": uncached-equivalent equals the answer key");
        written.push_back(*r);
    }
    // The worst case of a plain and of a cached request, by the key (the input bound is the preflight's estimate).
    {
        const I64 bound = estimateInputTokensUpperBound(req);
        check(spendWorstCaseMicros(req, t) == keyCeil(bound, kBoundary.in) + keyCeil(50, kBoundary.out), "ac03: worst case equals the answer key");
        StructuredRequest cached = req;
        cached.cachePrefix = true;
        check(spendWorstCaseMicros(cached, t) == keyCeil(bound, kBoundary.write) + keyCeil(50, kBoundary.out),
              "ac03: a cached request's worst case takes the dearer cache-write rate");
        SpendTariff noRead = t;
        noRead.rates.erase("cache_read");
        check(!spendWorstCaseMicros(cached, noRead), "ac03: without the cache-read rate a cached request's worst case is unknown, never lower");
    }
    // Zero cache-write tokens reported, and none reported at all (no usage).
    {
        const StructuredResponse zero = answeredWith(10, 0, 0, 0, 2);
        const auto r = makeRec(observeOf(req, zero, t), "zero");
        if (r) {
            check(isReported(*r, "cache_write_5m", 0) && isReported(*r, "cache_write_1h", 0), "ac03: 0 cache-write tokens are 0, labelled reported");
            check(r->billedMicros == keyCeil(10, kBoundary.in) + keyCeil(2, kBoundary.out), "ac03: billed with 0 cache-write tokens equals the key");
            written.push_back(*r);
        }
        StructuredResponse none = answeredWith(0, 0, 0, 0, 0);
        none.usage = TokenUsage{};
        const auto n = makeRec(observeOf(req, none, t), "none");
        if (n) {
            check(isMissing(*n, "cache_write_5m") && isMissing(*n, "cache_write_1h") && isMissing(*n, "cache_read"),
                  "ac03: no reported usage leaves the cache-write count absent, labelled missing");
            check(!n->billedMicros, "ac03: the billed amount is absent, never computed with 0");
            check(n->outcome == SpendOutcome::ChargedWorst && n->bookedMicros == n->worstMicros && n->worstMicros, "ac03: no usage books the worst case");
            written.push_back(*n);
        }
    }
    // The charge rule (contract table): truncated answers are charged as answered; uncertain ones held; refusals released.
    {
        const auto worst = spendWorstCaseMicros(req, t);
        StructuredResponse cut = answeredWith(10, 0, 0, 0, 50);
        cut.ok = false;
        cut.failure = makeFailure(FailureKind::LimitExceeded, "response.truncated", "planted cut");
        const SpendCharge c1 = spendCharge(cut, worst, t);
        check(c1.kind == SpendOutcome::ChargedReported && c1.micros == keyCeil(10, kBoundary.in) + keyCeil(50, kBoundary.out),
              "ac03: a truncated answer with usage is charged its reported usage");
        StructuredResponse cutNoUsage = failedAnswer(FailureKind::LimitExceeded, "response.truncated");
        const SpendCharge c2 = spendCharge(cutNoUsage, worst, t);
        check(c2.kind == SpendOutcome::ChargedWorst && c2.micros == worst, "ac03: a truncated answer without usage is charged the worst case, never released");
        const SpendCharge c3 = spendCharge(failedAnswer(FailureKind::Timeout, "transport.timeout"), worst, t);
        check(c3.kind == SpendOutcome::HeldUnresolved && c3.micros == worst, "ac03: a timeout after sending is held at the worst case");
        const SpendCharge c4 = spendCharge(failedAnswer(FailureKind::RateLimited, "http.429", 429), worst, t);
        check(c4.kind == SpendOutcome::Released && c4.micros == I64{0}, "ac03: a provider refusal with HTTP 429 is released");
        const SpendCharge c5 = spendCharge(failedAnswer(FailureKind::SpendLimit, "http.400", 400), worst, t);
        check(c5.kind == SpendOutcome::Released && c5.micros == I64{0}, "ac03: a credit refusal is released");
    }
    TempDir dir("ac03");
    const auto back = roundTrip(dir.path / "records.jsonl", written);
    for (const auto& r : back) {
        if (r.request == "none") check(isMissing(r, "cache_write_5m") && !r.billedMicros, "ac03: an absent count stays absent after reading, never 0");
        if (r.request == "past")
            check(r.billedMicros == keyCeil(11, kBoundary.in) + keyCeil(11, kBoundary.read) + keyCeil(9, kBoundary.write) + keyCeil(3, kBoundary.out),
                  "ac03: the amounts one token past a boundary read back as the answer key");
    }
    return failures == 0 ? 0 : 1;
}

// ---------------- ac04: cache write and cache read apart ----------------
int ac04() {
    const SpendTariff t = tariffOf(pricesOf(3.0, 15.0, 3.75, 0.3));
    const StructuredRequest req = makeRequest();
    const StructuredResponse writeResp = answeredWith(10, 0, 1000, 0, 0);
    const StructuredResponse readResp = answeredWith(10, 1000, 0, 0, 0);
    const auto w = makeRec(observeOf(req, writeResp, t), "write");
    const auto r = makeRec(observeOf(req, readResp, t), "read");
    if (!w || !r) return 1;
    const I64 wBilled = keyCeil(10, kBase.in) + keyCeil(1000, kBase.write);
    const I64 rBilled = keyCeil(10, kBase.in) + keyCeil(1000, kBase.read);
    const I64 uncached = keyCeil(1010, kBase.in);
    check(isReported(*w, "cache_write_5m", 1000) && isReported(*w, "cache_read", 0), "ac04: the write record's write count is the write count");
    check(isReported(*r, "cache_read", 1000) && isReported(*r, "cache_write_5m", 0), "ac04: the read record's read count is the read count");
    check(w->billedMicros == wBilled && r->billedMicros == rBilled && wBilled != rBilled, "ac04: billed amounts are separate and equal the key");
    check(w->bookedMicros == wBilled && r->bookedMicros == rBilled, "ac04: booked amounts are separate and equal the key");
    check(w->uncachedEquivalentMicros == uncached && r->uncachedEquivalentMicros == uncached, "ac04: uncached-equivalent equals the key for both");
    // A 1-hour share is the endpoint's own breakdown; without a 1-hour rate the bill is unknown, booked at the worst case.
    const StructuredResponse split = answeredWith(10, 0, 1000, 400, 0);
    if (const auto s = makeRec(observeOf(req, split, t), "split")) {
        check(isReported(*s, "cache_write_5m", 600) && isReported(*s, "cache_write_1h", 400), "ac04: the 5-minute share is the write count minus the 1-hour share");
        check(s->outcome == SpendOutcome::Unpriced && !s->billedMicros && s->bookedMicros == s->worstMicros, "ac04: an unpriced class books the worst case, billed absent");
    }
    const StructuredResponse inverted = answeredWith(10, 0, 100, 400, 0);
    const auto bad = makeSpendRecord(observeOf(req, inverted, t), SpendContext{"inverted", "cell-1/composer", "", "research"});
    check(!bad.ok() && bad.error().code == kSpendRecordNegativeCountCode, "ac04: a 1-hour share above the write count is refused (negative count)");
    TempDir dir("ac04");
    roundTrip(dir.path / "records.jsonl", {*w, *r});
    return failures == 0 ? 0 : 1;
}

// ---------------- ac06: the uncached reference does not change with the discount ----------------
int ac06() {
    const SpendTariff t = tariffOf(pricesOf(3.0, 15.0, 3.75, 0.3));
    const StructuredRequest req = makeRequest();
    const I64 key = keyCeil(2000, kBase.in) + keyCeil(100, kBase.out);
    const StructuredResponse fresh = answeredWith(2000, 0, 0, 0, 100);
    const StructuredResponse cached = answeredWith(500, 1500, 0, 0, 100);
    const StructuredResponse written = answeredWith(500, 0, 1500, 0, 100);
    const auto f = makeRec(observeOf(req, fresh, t), "fresh");
    const auto c = makeRec(observeOf(req, cached, t), "cached");
    const auto w = makeRec(observeOf(req, written, t), "written");
    if (!f || !c || !w) return 1;
    check(f->uncachedEquivalentMicros == key, "ac06: the fresh request's uncached-equivalent equals the key");
    check(c->uncachedEquivalentMicros == key, "ac06: the cached request's uncached-equivalent equals the fresh one (no discount)");
    check(w->uncachedEquivalentMicros == key, "ac06: a cache write does not change the uncached-equivalent either");
    check(c->billedMicros == keyCeil(500, kBase.in) + keyCeil(1500, kBase.read) + keyCeil(100, kBase.out) && c->billedMicros != f->billedMicros,
          "ac06: the cached request is billed its discount, apart from the reference");
    return failures == 0 ? 0 : 1;
}

// ---------------- ac08: only endpoint values carry "reported"; privacy ----------------
int ac08() {
    const SpendTariff t = tariffOf(pricesOf(3.0, 15.0, 3.75, 0.3));
    // A secret-like string built at run time, so no key-shaped literal sits in the source.
    const std::string secret = std::string("sk-ant-") + "fake1337" + std::string(24, 'Q');
    const StructuredRequest req = makeRequest(64, "system text holding " + secret);
    struct Row {
        std::string id;
        StructuredResponse resp;
        bool sent;
        bool endpoint;   // the key: the endpoint reported usage
        bool reasoning;  // the key: the endpoint gave a reasoning breakdown
    };
    std::vector<Row> rows;
    rows.push_back({"reported", answeredWith(100, 0, 0, 0, 20), true, true, false});
    StructuredResponse withReasoning = answeredWith(100, 0, 0, 0, 20);
    withReasoning.usage.reasoningReported = true;
    withReasoning.usage.reasoningTokens = 7;
    rows.push_back({"reasoning", withReasoning, true, true, true});
    StructuredResponse estimatedOnly = answeredWith(0, 0, 0, 0, 0);
    estimatedOnly.usage = TokenUsage{};
    rows.push_back({"estimated", estimatedOnly, true, false, false});
    rows.push_back({"unsent", failedAnswer(FailureKind::LimitExceeded, "budget.requests"), false, false, false});
    StructuredResponse leaky = failedAnswer(FailureKind::ServerError, "http.500", 500);
    leaky.failure.message = "server said " + secret;
    leaky.text = "answer text with " + secret;
    leaky.usage = answeredWith(100, 0, 0, 0, 20).usage;
    rows.push_back({"leaky", leaky, true, true, false});
    std::vector<SpendRecord> written;
    for (const auto& row : rows)
        if (const auto r = makeRec(observeOf(req, row.resp, t, row.sent), row.id)) written.push_back(*r);
    TempDir dir("ac08");
    const auto file = dir.path / "records.jsonl";
    const auto back = roundTrip(file, written);
    for (const auto& r : back) {
        const Row* row = nullptr;
        for (const auto& x : rows)
            if (x.id == r.request) row = &x;
        if (!row) continue;
        for (const auto& c : spendTokenClasses()) {
            const bool fromEndpoint = row->endpoint && (c != "reasoning" || row->reasoning);
            check((tokenOf(r, c).origin == TokenOrigin::Reported) == fromEndpoint, "ac08: " + r.request + " " + c + " is labelled reported only from the endpoint");
        }
        if (r.request == "estimated") {
            check(tokenOf(r, "input").origin == TokenOrigin::Estimated && tokenOf(r, "input").value == estimateInputTokensUpperBound(req),
                  "ac08: the local input estimate is labelled estimated");
            check(tokenOf(r, "output").origin == TokenOrigin::Estimated && tokenOf(r, "output").value == I64{64}, "ac08: max_tokens is labelled estimated");
            check(!r.billedMicros && !r.uncachedEquivalentMicros, "ac08: estimated counts never give a billed or uncached amount");
        }
        if (r.request == "reasoning") check(isReported(r, "reasoning", 7), "ac08: a reasoning breakdown is reported");
        if (r.request == "unsent") {
            for (const auto& c : spendTokenClasses()) check(isMissing(r, c), "ac08: a request refused before sending has every count absent");
            check(r.outcome == SpendOutcome::RefusedUnsent && r.bookedMicros == I64{0} && r.worstMicros == I64{0} && r.failure == "budget.requests",
                  "ac08: a request refused before sending is refused_unsent with 0 booked and its code");
        }
        if (r.request == "leaky") check(r.failure == "http.500" && r.outcome == SpendOutcome::ChargedReported, "ac08: the failure is its code; reported usage is charged");
    }
    // T028 privacy: labels, counts, codes, hashes and amounts only.
    const auto bytes = platform::readLimited(file, 1 << 20);
    check(bytes.ok(), "ac08: the record file reads");
    if (bytes.ok()) {
        check(bytes.value().find(secret) == std::string::npos, "ac08: no record holds the planted secret");
        check(bytes.value().find("answer text") == std::string::npos && bytes.value().find("server said") == std::string::npos &&
                  bytes.value().find("system text") == std::string::npos,
              "ac08: no record holds answer, failure message or prompt text");
    }
    // The reader names the line of a duplicate request, a missing opening line and an unknown value.
    {
        const std::string opening = spendOpeningJson(SpendOpening{"research", "", {}}).dump();
        const std::string line = written.empty() ? std::string() : spendRecordJson(written.front()).dump();
        const auto dup = parseSpendRecords(opening + "\n" + line + "\n" + line + "\n");
        check(!dup.ok() && dup.error().code == kSpendRecordParseCode && dup.error().message.rfind("line 3:", 0) == 0, "ac08: a duplicate request is refused naming line 3");
        const auto noOpening = parseSpendRecords(line + "\n");
        check(!noOpening.ok() && noOpening.error().message.rfind("line 1:", 0) == 0, "ac08: a file without its opening line is refused");
        Json odd = written.empty() ? Json::object() : spendRecordJson(written.front());
        odd["outcome"] = std::string("maybe_charged");
        const auto unknown = parseSpendRecords(opening + "\n" + odd.dump() + "\n");
        check(!unknown.ok() && unknown.error().message.rfind("line 2:", 0) == 0, "ac08: an unknown outcome is refused naming line 2");
        Json schema = written.empty() ? Json::object() : spendRecordJson(written.front());
        schema["schema"] = std::string("mg.spend_record/2");
        check(!parseSpendRecords(opening + "\n" + schema.dump() + "\n").ok(), "ac08: an unknown schema is refused");
    }
    // The record file is never appended to an earlier run's file.
    const auto again = SpendRecordFile::open(file, SpendOpening{"research", "", {}});
    check(!again.ok() && again.error().code == kSpendRecordsExistsCode, "ac08: an existing record file is refused (spend_records.exists)");
    return failures == 0 ? 0 : 1;
}

// ---------------- ac01: usage per attempted task through the budget layer ----------------
class ScriptedMock : public ModelProvider {
public:
    std::string name() const override { return "scripted-mock"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return claudeCapabilities(); }
    StructuredResponse send(const StructuredRequest& req) override {
        ++sent;
        StructuredResponse r = answeredWith(100, 0, 0, 0, 20);
        r.model = req.model;
        r.isMock = true;
        return r;
    }
    int sent = 0;
};

int ac01() {
    TempDir dir("ac01");
    auto file = SpendRecordFile::open(dir.path / "records.jsonl", SpendOpening{"research", "", {}});
    check(file.ok(), "ac01: the record file opens");
    if (!file.ok()) return 1;
    ScriptedMock inner;
    BudgetLimits limits;
    limits.maxRequests = 6;  // the seventh call is refused before sending
    BudgetedProvider budget(inner, limits, pricesOf(3.0, 15.0, 3.75, 0.3));
    std::string task;
    budget.setSpendRecorder(fileSpendRecorder(file.value(), "t", [&task](const SpendObservation&) {
        SpendContext c;
        c.task = task;
        c.lane = "research";
        return c;
    }));
    // The key: task -> calls, refused calls.
    struct KeyTask {
        std::string task;
        int calls, refused;
    };
    const std::vector<KeyTask> key = {{"cell-A/composer", 1, 0}, {"cell-B/composer", 2, 0}, {"cell-C/composer", 4, 1}};
    const StructuredRequest req = makeRequest();
    for (const auto& k : key) {
        task = k.task;
        for (int i = 0; i < k.calls; ++i) (void)budget.send(req);
    }
    check(inner.sent == 6, "ac01: six calls were sent, the seventh refused before sending");
    check(budget.ledger().attempts().size() == 7, "ac01: the budget ledger is unchanged (seven attempts)");
    const auto records = file.value()->records();
    check(records.size() == 7, "ac01: one record per attempted call, the refused one included");
    for (const auto& r : records) check(r.mock && r.bookedMicros == I64{0} && (!r.billedMicros || *r.billedMicros == 0) && r.key.empty(), "ac01: mock records carry 0 micro-USD and no key");
    auto back = readSpendRecords(file.value()->path());
    check(back.ok() && back.value().records == records, "ac01: the records read back identical");
    auto summary = spendByTask(records);
    check(summary.ok(), "ac01: the summary is made");
    if (summary.ok()) {
        check(summary.value().attemptedTasks == 3, "ac01: three attempted tasks");
        for (const auto& k : key) {
            const SpendTaskLine* line = nullptr;
            for (const auto& t : summary.value().tasks)
                if (t.task == k.task) line = &t;
            if (!line) {
                check(false, "ac01: task " + k.task + " is missing from the summary");
                continue;
            }
            check(line->calls == k.calls && line->refusedCalls == k.refused, "ac01: task " + k.task + " has its calls and refused calls");
            check(line->tokens.count("input") && line->tokens.at("input") == I64{100} * (k.calls - k.refused) && line->missing.count("input") == (k.refused ? 1u : 0u),
                  "ac01: task " + k.task + " sums its reported input tokens and counts the refused call's as missing");
        }
    }
    check(file.value()->writeSummary().ok(), "ac01: the summary file is written");
    {
        std::filesystem::path s = file.value()->path();
        s += ".summary.json";
        auto text = platform::readLimited(s, 1 << 20);
        const auto j = text.ok() ? Json::parse(text.value()) : Result<Json>::fail("io", "unread");
        check(j.ok() && j.value()["schema"].asString() == kSpendSummarySchema && j.value()["tasks"]["attempted_tasks"].asInt() == 3 &&
                  j.value()["keys"].isNull() && j.value()["records_sha256"].asString().size() == 64,
              "ac01: the summary file holds the per-task summary and the records' hash");
    }
    // Two chains on one file (a run with a Claude lane and a local lane builds one recorder each): no id repeats and the
    // file reads back.
    {
        auto shared = SpendRecordFile::open(dir.path / "two-lanes.jsonl", SpendOpening{"research", "", {}});
        check(shared.ok(), "ac01: the two-lane record file opens");
        if (!shared.ok()) return 1;
        const auto lane = [](const char* task) {
            return [task](const SpendObservation&) { return SpendContext{"", task, "", "research"}; };
        };
        ScriptedMock mockA, mockB;
        BudgetedProvider a(mockA, {}, pricesOf(3.0, 15.0, 3.75, 0.3)), b(mockB, {}, pricesOf(3.0, 15.0, 3.75, 0.3));
        a.setSpendRecorder(fileSpendRecorder(shared.value(), "run", lane("lane-a/composer")));
        b.setSpendRecorder(fileSpendRecorder(shared.value(), "run", lane("lane-b/composer")));
        (void)a.send(req);
        (void)b.send(req);
        (void)a.send(req);
        const auto two = readSpendRecords(shared.value()->path());
        check(two.ok(), "ac01: a file written by two lanes reads back" + (two.ok() ? std::string() : " (" + two.error().message + ")"));
        if (two.ok()) check(two.value().records.size() == 3, "ac01: both lanes' records are in the file");
    }
    // A record that cannot be written stops the next send: nothing is sent without its record.
    {
        ScriptedMock inner2;
        BudgetedProvider stopped(inner2, {}, pricesOf(3.0, 15.0, 3.75, 0.3));
        int calls = 0;
        stopped.setSpendRecorder([&calls](const SpendObservation&) {
            return ++calls == 1 ? okStatus() : Status::fail(kSpendRecordsWriteFailedCode, "planted write failure");
        });
        (void)stopped.send(req);
        (void)stopped.send(req);
        const auto third = stopped.send(req);
        check(inner2.sent == 2 && !third.ok && third.failure.code == kSpendRecordsWriteFailedCode && calls == 2,
              "ac01: after a failed record write the next send is refused (spend_records.write_failed), nothing sent");
    }
    return failures == 0 ? 0 : 1;
}

// A priced adapter that is not a mock (still no network): the amounts of its records are real figures.
class PlainAdapter : public ScriptedMock {
public:
    bool isMock() const override { return false; }
    StructuredResponse send(const StructuredRequest& req) override {
        StructuredResponse r = ScriptedMock::send(req);
        r.isMock = false;
        return r;
    }
};

// A request the key ring refuses before its one send is refused_unsent with 0, in the budget and in the record; a
// provider's own credit refusal still counts as sent. Part of ac08 (the outcomes a record may carry).
void ringRefusals() {
    TempDir dir("ring");
    auto file = SpendRecordFile::open(dir.path / "records.jsonl", SpendOpening{"research", "", {}});
    check(file.ok(), "ring: the record file opens");
    if (!file.ok()) return;
    KeyRingLedger keys;
    (void)addKey(keys, "k1");
    keys.find("k1")->terms = KeyTerms{"2026-11-01", "test fixture terms", "2026-12-18T00:00:00.000Z"};
    bool saves = true;
    KeyRingSession session(keys, [&saves](const KeyRingLedger&) { return saves ? okStatus() : Status::fail("io.write", "planted write failure"); }, {}, {},
                           [] { return std::string("2026-12-06T00:00:00.000Z"); });
    session.setCredentialCheck([](const std::string&) { return true; });
    PlainAdapter adapter;
    const PriceTable prices = pricesOf(3.0, 15.0, 3.75, 0.3);
    KeyRolloverProvider ring(adapter, session, prices);
    BudgetedProvider budget(ring, {}, prices);
    budget.setSpendRecorder(fileSpendRecorder(file.value(), "r", [](const SpendObservation&) { return SpendContext{"", "cell/composer", "", "research"}; }));
    check(budget.send(makeRequest()).ok && adapter.sent == 1, "ring: the first request is sent");
    saves = false;  // the ring cannot write its reservation, so it refuses before sending
    const auto refused = budget.send(makeRequest());
    check(!refused.ok && refused.failure.kind == FailureKind::SpendLimit && refused.failure.code.rfind("keyring.", 0) == 0 && adapter.sent == 1,
          "ring: the second request is refused by the key ring, nothing sent (" + refused.failure.code + ")");
    const auto records = file.value()->records();
    check(records.size() == 2, "ring: one record per request");
    if (records.size() == 2) {
        check(records[0].outcome == SpendOutcome::ChargedReported && records[0].bookedMicros && *records[0].bookedMicros > 0, "ring: the sent request books its usage");
        check(records[1].outcome == SpendOutcome::RefusedUnsent && records[1].bookedMicros == I64{0} && records[1].worstMicros == I64{0},
              "ring: the refused request is refused_unsent with 0 booked");
    }
    const auto& attempts = budget.ledger().attempts();
    check(attempts.size() == 2 && !attempts[1].sent && attempts[1].cost.known && attempts[1].cost.amount == 0, "ring: the budget books the refused request as not sent");
    check(!failedBeforeSending(makeFailure(FailureKind::SpendLimit, "http.400", "planted", 400)) &&
              !failedBeforeSending(makeFailure(FailureKind::SpendLimit, "provider.credit", "planted")),
          "ring: a provider's credit refusal still counts as sent");
}

// With cost records on, a price that whole micro-USD cannot hold is refused before the send (FR-016); without them the
// budget behaves as before.
void notExactPrice() {
    const PriceTable odd = pricesOf(3.0000005, 15.0, 3.75, 0.3);
    ScriptedMock recorded, plain;
    BudgetedProvider with(recorded, {}, odd), without(plain, {}, odd);
    int records = 0;
    with.setSpendRecorder([&records](const SpendObservation& o) {
        ++records;
        return o.sent ? Status::fail("test.sent", "recorded as sent") : okStatus();
    });
    const auto r = with.send(makeRequest());
    check(!r.ok && r.failure.code == kSpendTariffNotExactCode && recorded.sent == 0 && records == 1,
          "ac03: a price with more than six fraction digits stops the request before it is sent, with its record");
    check(without.send(makeRequest()).ok && plain.sent == 1, "ac03: without cost records the request is sent as before");
}

// ---------------- ac07: the per-task figure changes with its denominator ----------------
SpendRecord planted(const std::string& id, const std::string& task, I64 booked, I64 in, I64 out) {
    SpendRecord r;
    r.request = id;
    r.task = task;
    r.outcome = SpendOutcome::ChargedReported;
    for (const auto& c : spendTokenClasses()) r.tokens[c] = TokenCount{};
    r.tokens["input"] = TokenCount{in, TokenOrigin::Reported};
    r.tokens["output"] = TokenCount{out, TokenOrigin::Reported};
    r.worstMicros = r.bookedMicros = r.billedMicros = booked;
    r.uncachedEquivalentMicros = booked;
    return r;
}

int ac07() {
    // The same six calls (booked 1001 micro-USD, 610 input and 70 output tokens in all) over 3 and over 4 attempted tasks.
    const I64 booked[] = {200, 201, 100, 100, 200, 200};
    const I64 input[] = {100, 110, 100, 100, 100, 100};
    const I64 output[] = {10, 10, 10, 10, 10, 20};
    const char* overThree[] = {"t1", "t1", "t2", "t2", "t3", "t3"};
    const char* overFour[] = {"t1", "t1", "t2", "t3", "t4", "t4"};
    I64 total = 0, totalIn = 0;
    for (int i = 0; i < 6; ++i) total += booked[i], totalIn += input[i];
    for (const auto& [tasks, d] : {std::pair<const char**, I64>{overThree, 3}, std::pair<const char**, I64>{overFour, 4}}) {
        std::vector<SpendRecord> records;
        for (int i = 0; i < 6; ++i) records.push_back(planted("r-" + std::to_string(i + 1), tasks[i], booked[i], input[i], output[i]));
        auto s = spendByTask(records);
        check(s.ok(), "ac07: the summary is made");
        if (!s.ok()) continue;
        const std::string over = " over " + std::to_string(d) + " tasks";
        check(s.value().attemptedTasks == d, "ac07: " + std::to_string(d) + " attempted tasks");
        const SpendPerTask p = s.value().perTask.count("booked_micros") ? s.value().perTask.at("booked_micros") : SpendPerTask{};
        check(p.total == total && p.denominator == d && p.quotientHalfUp == keyHalfUp(total, d), "ac07: booked per task is the total divided by its denominator" + over);
        const SpendPerTask in = s.value().perTask.count("input_tokens") ? s.value().perTask.at("input_tokens") : SpendPerTask{};
        check(in.total == totalIn && in.denominator == d && in.quotientHalfUp == keyHalfUp(totalIn, d), "ac07: input tokens per task" + over);
        const Json j = spendSummaryJson(s.value(), std::string(64, '0'));
        check(j["tasks"]["per_task"]["booked_micros"]["denominator"].asInt() == d && j["tasks"]["per_task"]["booked_micros"]["total"].asInt() == total,
              "ac07: the summary prints the denominator beside the figure" + over);
    }
    check(keyHalfUp(total, 3) != keyHalfUp(total, 4), "ac07: the planted usage gives different figures over 3 and over 4 tasks");
    return failures == 0 ? 0 : 1;
}

}  // namespace

MG_TEST_MAIN_ARGS(spend_record_check, int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    int rc = 2;
    try {
        if (part == "ac01") rc = ac01();
        else if (part == "ac03") {
            notExactPrice();
            rc = ac03();
        }
        else if (part == "ac04") rc = ac04();
        else if (part == "ac06") rc = ac06();
        else if (part == "ac07") rc = ac07();
        else if (part == "ac08") {
            ringRefusals();
            rc = ac08();
        }
        else {
            std::fprintf(stderr, "usage: spend_record_check ac01|ac03|ac04|ac06|ac07|ac08\n");
            return 2;
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "unexpected exception: %s\n", e.what());
        return 1;
    }
    if (rc != 0 || failures != 0) return 1;
    std::printf("spend_record_check %s: OK\n", part.c_str());
    return 0;
}
