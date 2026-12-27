// MG-1337: per-request cost records. See include/midigenesis/ai/spend_record.h and
// specs/1337-mg-1337-privacy-provider-spend-ledger-operator-persist/contracts/spend-record.md.
#include "midigenesis/ai/spend_record.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <set>
#include <system_error>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

namespace mg::ai {

namespace {

using I64 = std::int64_t;
constexpr std::size_t kMaxTask = 96;
constexpr std::size_t kMaxRole = 32;
constexpr std::size_t kMaxLabel = 200;
constexpr std::size_t kMaxFileBytes = std::size_t{1} << 30;

bool addOk(I64 a, I64 b, I64& out) {
    if (a < 0 || b < 0 || a > std::numeric_limits<I64>::max() - b) return false;
    out = a + b;
    return true;
}

// ceil(count * rate / 1e6) by MG-1336's classMicros; a count of 0 needs no rate. nullopt: the rate is missing.
Result<std::optional<I64>> classAmount(I64 count, std::optional<I64> rate) {
    if (count == 0) return std::optional<I64>(I64{0});
    if (!rate) return std::optional<I64>();
    auto m = classMicros(count, *rate);
    if (!m) return Error{m.error().code == "spend.overflow" ? kSpendRecordOverflowCode : kSpendRecordNegativeCountCode, m.error().message};
    return std::optional<I64>(m.value());
}

// A label as a record holds it: printable ASCII, at most `limit` characters; any other byte becomes '_'.
std::string cleanLabel(const std::string& s, std::size_t limit) {
    std::string out;
    for (const char ch : s) {
        if (out.size() >= limit) break;
        const unsigned char c = static_cast<unsigned char>(ch);
        out += c < 0x20 || c >= 0x7f ? '_' : ch;
    }
    return out;
}

bool printableUpTo(const std::string& s, std::size_t least, std::size_t most) {
    if (s.size() < least || s.size() > most) return false;
    return std::all_of(s.begin(), s.end(), [](char ch) {
        const unsigned char c = static_cast<unsigned char>(ch);
        return c >= 0x20 && c < 0x7f;
    });
}

TokenCount reported(I64 v) { return TokenCount{v, TokenOrigin::Reported}; }
TokenCount estimated(I64 v) { return TokenCount{v, TokenOrigin::Estimated}; }

Error parseError(const std::string& what) { return Error{kSpendRecordParseCode, what}; }

bool closedObject(const Json& j, const std::set<std::string>& required, const std::set<std::string>& allowed, std::string& bad) {
    if (!j.isObject()) {
        bad = "not an object";
        return false;
    }
    for (const auto& [k, v] : j.asObject()) {
        (void)v;
        if (!required.count(k) && !allowed.count(k)) {
            bad = "unknown field " + k;
            return false;
        }
    }
    for (const auto& k : required)
        if (!j.contains(k)) {
            bad = "missing field " + k;
            return false;
        }
    return true;
}

Result<I64> intField(const Json& j, const std::string& name, I64 least) {
    const Json& v = j[name];
    if (!v.isInt()) return parseError(name + " must be an integer");
    const I64 n = v.asInt();
    if (n < least) return parseError(name + " is out of range");
    return n;
}

Result<std::optional<I64>> optionalMicros(const Json& j, const std::string& name) {
    if (!j.contains(name)) return std::optional<I64>();
    auto n = intField(j, name, 0);
    if (!n) return n.error();
    return std::optional<I64>(n.value());
}

Json tariffJson(const SpendTariff& t) {
    Json j = Json::object();
    j["schema"] = std::string("mg.spend_tariff/1");
    j["dated"] = t.dated;
    Json rates = Json::object();
    for (const auto& [c, r] : t.rates) rates[c] = r;
    j["rates"] = rates;
    Json tiers = Json::object();
    for (const auto& [column, values] : t.tiers) {
        Json col = Json::object();
        for (const auto& [value, f] : values) col[value] = f.str();
        tiers[column] = col;
    }
    j["tiers"] = tiers;
    Json fees = Json::object();
    for (const auto& [name, p] : t.fees) fees[name] = p;
    j["fees"] = fees;
    return j;
}

// The priced reported usage: the sum of the five classes, or nullopt when a class with tokens has no rate.
Result<std::optional<I64>> billedOf(const std::map<std::string, TokenCount>& tokens, const SpendTariff& t) {
    I64 sum = 0;
    for (const auto& c : spendUsageClasses()) {
        const auto it = tokens.find(c);
        if (it == tokens.end() || it->second.origin != TokenOrigin::Reported || !it->second.value) return std::optional<I64>();
        auto m = classAmount(*it->second.value, spendRate(t, c));
        if (!m) return m.error();
        if (!m.value()) return std::optional<I64>();
        if (!addOk(sum, *m.value(), sum)) return Error{kSpendRecordOverflowCode, "the billed amount does not fit in 64-bit micro-USD"};
    }
    return std::optional<I64>(sum);
}

// Every input-side count at the plain input rate, output at the output rate (no cache or discount rate).
Result<std::optional<I64>> uncachedOf(const std::map<std::string, TokenCount>& tokens, const SpendTariff& t) {
    I64 inputSide = 0;
    for (const char* c : {"input", "cache_read", "cache_write_5m", "cache_write_1h"}) {
        const auto it = tokens.find(c);
        if (it == tokens.end() || !it->second.value) return std::optional<I64>();
        if (!addOk(inputSide, *it->second.value, inputSide)) return Error{kSpendRecordOverflowCode, "the input-side count does not fit in 64 bits"};
    }
    const auto out = tokens.find("output");
    if (out == tokens.end() || !out->second.value) return std::optional<I64>();
    auto in = classAmount(inputSide, spendRate(t, "input"));
    auto o = classAmount(*out->second.value, spendRate(t, "output"));
    if (!in) return in.error();
    if (!o) return o.error();
    if (!in.value() || !o.value()) return std::optional<I64>();
    I64 sum = 0;
    if (!addOk(*in.value(), *o.value(), sum)) return Error{kSpendRecordOverflowCode, "the uncached-equivalent does not fit in 64-bit micro-USD"};
    return std::optional<I64>(sum);
}

std::map<std::string, TokenCount> reportedTokens(const TokenUsage& u) {
    std::map<std::string, TokenCount> t;
    t["input"] = reported(u.inputTokens);
    t["cache_read"] = reported(u.cacheReadInputTokens);
    t["cache_write_5m"] = reported(u.cacheCreationInputTokens - u.cacheCreation1hInputTokens);
    t["cache_write_1h"] = reported(u.cacheCreation1hInputTokens);
    t["output"] = reported(u.outputTokens);
    t["reasoning"] = u.reasoningReported ? reported(u.reasoningTokens) : TokenCount{};
    return t;
}

Status writeFailed(const Status& s) {
    return Status::fail(kSpendRecordsWriteFailedCode, "the cost record file could not be written (" + s.error().code + ")");
}

}  // namespace

// ---------------- names ----------------
std::string tokenOriginName(TokenOrigin o) {
    switch (o) {
        case TokenOrigin::Reported: return "reported";
        case TokenOrigin::Estimated: return "estimated";
        case TokenOrigin::Missing: return "missing";
    }
    return "missing";
}
std::optional<TokenOrigin> tokenOriginFromName(std::string_view n) {
    for (const TokenOrigin o : {TokenOrigin::Reported, TokenOrigin::Estimated, TokenOrigin::Missing})
        if (tokenOriginName(o) == n) return o;
    return std::nullopt;
}

const std::vector<std::string>& spendTokenClasses() {
    static const std::vector<std::string> c = {"input", "cache_read", "cache_write_5m", "cache_write_1h", "output", "reasoning"};
    return c;
}

std::string spendOutcomeName(SpendOutcome o) {
    switch (o) {
        case SpendOutcome::ChargedReported: return "charged_reported";
        case SpendOutcome::ChargedWorst: return "charged_worst";
        case SpendOutcome::HeldUnresolved: return "held_unresolved";
        case SpendOutcome::Released: return "released";
        case SpendOutcome::Unpriced: return "unpriced";
        case SpendOutcome::RefusedUnsent: return "refused_unsent";
    }
    return "refused_unsent";
}
std::optional<SpendOutcome> spendOutcomeFromName(std::string_view n) {
    for (const SpendOutcome o : {SpendOutcome::ChargedReported, SpendOutcome::ChargedWorst, SpendOutcome::HeldUnresolved, SpendOutcome::Released,
                                 SpendOutcome::Unpriced, SpendOutcome::RefusedUnsent})
        if (spendOutcomeName(o) == n) return o;
    return std::nullopt;
}

SpendOpening spendOpeningFromLedger(const KeyRingLedger& ledger, std::string lane, std::string tariffSha256) {
    SpendOpening o;
    o.lane = std::move(lane);
    o.tariffSha256 = std::move(tariffSha256);
    for (const auto& k : ledger.keys) o.keys.push_back({k.label, k.spentMicros, k.reservedMicros});
    return o;
}

// ---------------- tariff ----------------
Result<SpendTariff> spendTariffFromPrices(const PriceTable& prices, const std::string& model) {
    const auto p = prices.find(model);
    if (!p) return Result<SpendTariff>::fail("spend_tariff.no_price", "no price is configured for model " + model);
    SpendTariff t;
    t.dated = "person-prices";
    const std::pair<const char*, const std::optional<double>*> given[] = {
        {"input", &p->inputPerMTok}, {"output", &p->outputPerMTok}, {"cache_write_5m", &p->cacheWritePerMTok}, {"cache_read", &p->cacheReadPerMTok}};
    for (const auto& [c, price] : given) {
        if (!*price) continue;
        const double micros = **price * 1e6;
        const double whole = std::round(micros);
        if (!std::isfinite(micros) || micros < 0 || whole > 9.0e18 || std::fabs(micros - whole) > 1e-6)
            return Result<SpendTariff>::fail(kSpendTariffNotExactCode, std::string("the ") + c + " price of model " + model +
                                                                           " has more than six fraction digits per million tokens; it cannot be "
                                                                           "priced in whole micro-USD");
        t.rates[c] = static_cast<I64>(whole);
    }
    return t;
}

std::string spendTariffSha256(const SpendTariff& tariff) { return sha256Hex(tariffJson(tariff).dump()); }

std::optional<std::int64_t> spendRate(const SpendTariff& tariff, const std::string& usageClass) {
    const auto it = tariff.rates.find(usageClass);
    if (it == tariff.rates.end()) return std::nullopt;
    return it->second;
}

// ---------------- worst case and charge ----------------
std::optional<std::int64_t> spendWorstCaseMicros(const StructuredRequest& req, const SpendTariff& tariff) {
    const auto input = spendRate(tariff, "input");
    const auto output = spendRate(tariff, "output");
    if (!input || !output) return std::nullopt;
    I64 inRate = *input;
    if (req.cachePrefix) {
        const auto write = spendRate(tariff, "cache_write_5m");
        if (!write || !spendRate(tariff, "cache_read")) return std::nullopt;  // MG-1330: unknown, never lower
        inRate = std::max(inRate, *write);
    }
    const I64 bound = estimateInputTokensUpperBound(req);
    auto in = classMicros(bound, inRate);
    auto out = classMicros(req.maxTokens > 0 ? req.maxTokens : 0, *output);
    I64 sum = 0;
    if (!in || !out || !addOk(in.value(), out.value(), sum)) return std::nullopt;
    return sum;
}

SpendCharge spendCharge(const StructuredResponse& response, std::optional<std::int64_t> worstMicros, const SpendTariff& tariff) {
    if (response.usage.reported) {
        // Reported usage is always charged, whatever the failure; a class without a price books the worst case.
        auto billed = billedOf(reportedTokens(response.usage), tariff);
        if (billed && billed.value()) return {SpendOutcome::ChargedReported, billed.value()};
        return {SpendOutcome::Unpriced, worstMicros};
    }
    if (response.ok || response.failure.code == "response.truncated") return {SpendOutcome::ChargedWorst, worstMicros};
    switch (keyRingCostWithoutUsage(response.failure)) {
        case KeyRingCost::ChargeWorst: return {SpendOutcome::ChargedWorst, worstMicros};
        case KeyRingCost::Release: return {SpendOutcome::Released, I64{0}};
        case KeyRingCost::KeepReserved: return {SpendOutcome::HeldUnresolved, worstMicros};
    }
    return {SpendOutcome::HeldUnresolved, worstMicros};
}

// ---------------- records ----------------
Result<SpendRecord> makeSpendRecord(const SpendObservation& obs, const SpendContext& ctx) {
    static const StructuredRequest kNoRequest;
    static const StructuredResponse kNoResponse;
    const StructuredRequest& req = obs.request ? *obs.request : kNoRequest;
    const StructuredResponse& resp = obs.response ? *obs.response : kNoResponse;
    SpendRecord r;
    r.request = cleanLabel(ctx.request, kMaxLabel);
    r.task = cleanLabel(ctx.task, kMaxTask);
    if (r.task.empty()) r.task = "unlabelled";
    r.role = cleanLabel(req.role, kMaxRole);
    r.key = cleanLabel(ctx.key, kMaxLabel);
    r.lane = cleanLabel(ctx.lane, kMaxLabel);
    r.attempt = obs.retryIndex + 1;
    r.model = cleanLabel(obs.model, kMaxLabel);
    r.mock = obs.mock;
    r.truncated = resp.stopReason == StopReason::MaxTokens || (!resp.ok && resp.failure.code == "response.truncated");
    r.failure = resp.ok ? std::string() : cleanLabel(resp.failure.code, kMaxLabel);
    const SpendTariff tariff = obs.tariff && !obs.priceUnknown ? *obs.tariff : SpendTariff{};
    r.tariffSha256 = obs.tariff ? spendTariffSha256(*obs.tariff) : std::string();
    for (const auto& c : spendTokenClasses()) r.tokens[c] = TokenCount{};
    if (!obs.sent) {  // refused before sending: every count absent, every amount 0
        r.outcome = SpendOutcome::RefusedUnsent;
        r.worstMicros = r.bookedMicros = I64{0};
        return r;
    }
    if (resp.usage.reported) {
        const TokenUsage& u = resp.usage;
        if (u.inputTokens < 0 || u.outputTokens < 0 || u.cacheReadInputTokens < 0 || u.cacheCreationInputTokens < 0 || u.cacheCreation1hInputTokens < 0 ||
            u.cacheCreation1hInputTokens > u.cacheCreationInputTokens || (u.reasoningReported && u.reasoningTokens < 0))
            return Result<SpendRecord>::fail(kSpendRecordNegativeCountCode, "a reported token count is below 0; the record is refused");
        r.tokens = reportedTokens(u);
    } else {
        const PreflightEstimate worst = worstCaseWith(preflightEstimate(req, {}, r.model), resp.usage, {}, r.model);  // MG-5240: tokens only
        r.tokens["input"] = estimated(worst.inputTokens);
        r.tokens["output"] = estimated(worst.outputTokens);
    }
    const SpendCharge charge = spendCharge(resp, obs.worstMicros, tariff);
    r.outcome = charge.kind;
    r.worstMicros = obs.worstMicros;
    r.bookedMicros = charge.micros;
    auto billed = billedOf(r.tokens, tariff);
    if (!billed) return billed.error();
    r.billedMicros = billed.value();
    auto uncached = uncachedOf(r.tokens, tariff);
    if (!uncached) return uncached.error();
    r.uncachedEquivalentMicros = uncached.value();
    if (r.mock) r.worstMicros = r.bookedMicros = r.billedMicros = r.uncachedEquivalentMicros = I64{0};  // a mock cannot spend
    return r;
}

Json spendRecordJson(const SpendRecord& r) {
    Json j = Json::object();
    j["schema"] = std::string(kSpendRecordSchema);
    j["kind"] = std::string("request");
    j["request"] = r.request;
    j["task"] = r.task;
    j["role"] = r.role;
    j["key"] = r.key;
    j["lane"] = r.lane;
    j["attempt"] = r.attempt;
    j["model"] = r.model;
    j["mock"] = r.mock;
    j["outcome"] = spendOutcomeName(r.outcome);
    j["truncated"] = r.truncated;
    Json tokens = Json::object();
    for (const auto& c : spendTokenClasses()) {
        const auto it = r.tokens.find(c);
        const TokenCount t = it == r.tokens.end() ? TokenCount{} : it->second;
        Json o = Json::object();
        o["origin"] = tokenOriginName(t.value ? t.origin : TokenOrigin::Missing);
        if (t.value && t.origin != TokenOrigin::Missing) o["value"] = *t.value;
        tokens[c] = o;
    }
    j["tokens"] = tokens;
    if (r.worstMicros) j["worst_micros"] = *r.worstMicros;
    if (r.bookedMicros) j["booked_micros"] = *r.bookedMicros;
    if (r.billedMicros) j["billed_micros"] = *r.billedMicros;
    if (r.uncachedEquivalentMicros) j["uncached_equivalent_micros"] = *r.uncachedEquivalentMicros;
    j["tariff_sha256"] = r.tariffSha256;
    j["failure"] = r.failure;
    return j;
}

Json spendOpeningJson(const SpendOpening& o) {
    Json j = Json::object();
    j["schema"] = std::string(kSpendRecordSchema);
    j["kind"] = std::string("opening");
    j["lane"] = o.lane;
    j["tariff_sha256"] = o.tariffSha256;
    Json keys = Json::array();
    for (const auto& k : o.keys) {
        Json e = Json::object();
        e["label"] = k.label;
        e["spent_micros"] = k.spentMicros;
        e["reserved_micros"] = k.reservedMicros;
        keys.push(e);
    }
    j["keys"] = keys;
    return j;
}

Result<SpendRecord> spendRecordFromJson(const Json& j) {
    std::string bad;
    if (!closedObject(j, {"schema", "kind", "request", "task", "role", "key", "lane", "attempt", "model", "mock", "outcome", "truncated", "tokens", "tariff_sha256", "failure"},
                      {"worst_micros", "booked_micros", "billed_micros", "uncached_equivalent_micros"}, bad))
        return parseError(bad);
    if (j["schema"].asString() != kSpendRecordSchema) return parseError("unknown schema");
    if (j["kind"].asString() != "request") return parseError("kind must be request");
    for (const char* s : {"request", "task", "role", "key", "lane", "model", "tariff_sha256", "failure"})
        if (!j[s].isString()) return parseError(std::string(s) + " must be a string");
    if (!j["mock"].isBool() || !j["truncated"].isBool()) return parseError("mock and truncated must be true or false");
    SpendRecord r;
    r.request = j["request"].asString();
    r.task = j["task"].asString();
    r.role = j["role"].asString();
    r.key = j["key"].asString();
    r.lane = j["lane"].asString();
    r.model = j["model"].asString();
    r.tariffSha256 = j["tariff_sha256"].asString();
    r.failure = j["failure"].asString();
    if (r.request.empty()) return parseError("request must not be empty");
    if (!printableUpTo(r.task, 1, kMaxTask)) return parseError("task must be 1..96 printable characters");
    if (!printableUpTo(r.role, 0, kMaxRole)) return parseError("role must be 0..32 printable characters");
    auto attempt = intField(j, "attempt", 1);
    if (!attempt) return attempt.error();
    if (attempt.value() > std::numeric_limits<int>::max()) return parseError("attempt is out of range");
    r.attempt = static_cast<int>(attempt.value());
    r.mock = j["mock"].asBool();
    r.truncated = j["truncated"].asBool();
    const auto outcome = spendOutcomeFromName(j["outcome"].asString());
    if (!outcome) return parseError("unknown outcome");
    r.outcome = *outcome;
    const Json& tokens = j["tokens"];
    if (!closedObject(tokens, {spendTokenClasses().begin(), spendTokenClasses().end()}, {}, bad)) return parseError("tokens: " + bad);
    for (const auto& c : spendTokenClasses()) {
        const Json& t = tokens[c];
        if (!closedObject(t, {"origin"}, {"value"}, bad)) return parseError("tokens." + c + ": " + bad);
        const auto origin = tokenOriginFromName(t["origin"].asString());
        if (!origin) return parseError("tokens." + c + ": unknown origin");
        TokenCount count;
        count.origin = *origin;
        if (*origin == TokenOrigin::Missing) {
            if (t.contains("value")) return parseError("tokens." + c + ": a missing count has no value");
        } else {
            if (!t.contains("value")) return parseError("tokens." + c + ": a " + tokenOriginName(*origin) + " count needs a value");
            auto v = intField(t, "value", 0);
            if (!v) return parseError("tokens." + c + ": " + v.error().message);
            count.value = v.value();
        }
        r.tokens[c] = count;
    }
    const std::pair<const char*, std::optional<I64>*> amounts[] = {
        {"worst_micros", &r.worstMicros}, {"booked_micros", &r.bookedMicros}, {"billed_micros", &r.billedMicros}, {"uncached_equivalent_micros", &r.uncachedEquivalentMicros}};
    for (const auto& [name, field] : amounts) {
        auto v = optionalMicros(j, name);
        if (!v) return v.error();
        *field = v.value();
    }
    return r;
}

Result<SpendOpening> spendOpeningFromJson(const Json& j) {
    std::string bad;
    if (!closedObject(j, {"schema", "kind", "lane", "tariff_sha256", "keys"}, {}, bad)) return parseError(bad);
    if (j["schema"].asString() != kSpendRecordSchema) return parseError("unknown schema");
    if (j["kind"].asString() != "opening") return parseError("kind must be opening");
    if (!j["lane"].isString() || !j["tariff_sha256"].isString() || !j["keys"].isArray()) return parseError("field types");
    SpendOpening o;
    o.lane = j["lane"].asString();
    o.tariffSha256 = j["tariff_sha256"].asString();
    for (const auto& k : j["keys"].asArray()) {
        if (!closedObject(k, {"label", "spent_micros", "reserved_micros"}, {}, bad)) return parseError("keys: " + bad);
        if (!k["label"].isString()) return parseError("keys: label must be a string");
        auto spent = intField(k, "spent_micros", 0);
        auto reserved = intField(k, "reserved_micros", 0);
        if (!spent) return spent.error();
        if (!reserved) return reserved.error();
        o.keys.push_back({k["label"].asString(), spent.value(), reserved.value()});
    }
    return o;
}

Result<SpendRecordSet> parseSpendRecords(std::string_view text) {
    auto fail = [](std::size_t line, const std::string& what) {
        return Result<SpendRecordSet>::fail(kSpendRecordParseCode, "line " + std::to_string(line) + ": " + what);
    };
    SpendRecordSet set;
    std::set<std::string> seen;
    std::size_t lineNo = 0, start = 0;
    while (start < text.size()) {
        const std::size_t end = text.find('\n', start);
        const std::string_view line = text.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start);
        start = end == std::string_view::npos ? text.size() : end + 1;
        ++lineNo;
        auto j = Json::parseStrict(line);
        if (!j) return fail(lineNo, "not JSON");
        if (lineNo == 1) {
            auto o = spendOpeningFromJson(j.value());
            if (!o) return fail(lineNo, "the opening line is missing or invalid (" + o.error().message + ")");
            set.opening = o.value();
            continue;
        }
        auto r = spendRecordFromJson(j.value());
        if (!r) return fail(lineNo, r.error().message);
        if (!seen.insert(r.value().request).second) return fail(lineNo, "duplicate request " + r.value().request);
        set.records.push_back(r.value());
    }
    if (lineNo == 0) return fail(1, "the opening line is missing");
    return set;
}

Result<SpendRecordSet> readSpendRecords(const std::filesystem::path& path) {
    auto text = platform::readLimited(path, kMaxFileBytes);
    if (!text) return Result<SpendRecordSet>::fail(kSpendRecordParseCode, "the record file could not be read (" + text.error().code + ")");
    return parseSpendRecords(text.value());
}

// ---------------- file ----------------
Result<std::shared_ptr<SpendRecordFile>> SpendRecordFile::open(const std::filesystem::path& path, const SpendOpening& opening) {
    using R = Result<std::shared_ptr<SpendRecordFile>>;
    std::error_code ec;
    if (std::filesystem::exists(path, ec) || ec)
        return R::fail(kSpendRecordsExistsCode, "the cost record file already exists; records are never appended to an earlier run's file");
    const Status s = platform::appendDurable(path, spendOpeningJson(opening).dump() + "\n");
    if (!s.ok()) return R::fail(kSpendRecordsWriteFailedCode, "the cost record file could not be written (" + s.error().code + ")");
    return std::shared_ptr<SpendRecordFile>(new SpendRecordFile(path));
}

Status SpendRecordFile::append(const SpendRecord& r) {
    std::lock_guard<std::mutex> g(m_);
    const Status s = platform::appendDurable(path_, spendRecordJson(r).dump() + "\n");
    if (!s.ok()) return writeFailed(s);
    records_.push_back(r);
    return okStatus();
}

std::vector<SpendRecord> SpendRecordFile::records() const {
    std::lock_guard<std::mutex> g(m_);
    return records_;
}

Status SpendRecordFile::writeSummary() const {
    std::lock_guard<std::mutex> g(m_);
    auto bytes = platform::readLimited(path_, kMaxFileBytes);
    if (!bytes) return Status::fail("spend_records.summary_failed", "the cost record file could not be read (" + bytes.error().code + ")");
    auto summary = spendByTask(records_);
    if (!summary) return Status::fail("spend_records.summary_failed", summary.error().message);
    std::filesystem::path target = path_;
    target += ".summary.json";
    const Status s = platform::saveAtomic(target, spendSummaryJson(summary.value(), sha256Hex(bytes.value())).dump(2) + "\n");
    if (!s.ok()) return Status::fail("spend_records.summary_failed", "the summary could not be written (" + s.error().code + ")");
    return okStatus();
}

SpendRecorder fileSpendRecorder(std::shared_ptr<SpendRecordFile> file, std::string run, std::function<SpendContext(const SpendObservation&)> context) {
    return [file = std::move(file), run = std::move(run), context = std::move(context)](const SpendObservation& obs) -> Status {
        SpendContext ctx = context ? context(obs) : SpendContext{};
        ctx.request = run + "-" + std::to_string(file->nextRequestNumber());
        auto record = makeSpendRecord(obs, ctx);
        if (!record) return Status::fail(record.error().code, record.error().message);
        return file->append(record.value());
    };
}

// ---------------- summary ----------------
Result<SpendTaskSummary> spendByTask(const std::vector<SpendRecord>& records) {
    using R = Result<SpendTaskSummary>;
    const auto overflow = [] { return R::fail(kSpendRecordOverflowCode, "a summary total does not fit in 64 bits"); };
    SpendTaskSummary s;
    std::map<std::string, std::size_t> index;
    I64 booked = 0, billed = 0, uncached = 0, input = 0, output = 0;
    bool billedAll = true, uncachedAll = true;
    for (const auto& r : records) {
        auto [it, fresh] = index.try_emplace(r.task, s.tasks.size());
        if (fresh) {
            SpendTaskLine line;
            line.task = r.task;
            line.billedMicros = I64{0};
            s.tasks.push_back(line);
        }
        SpendTaskLine& t = s.tasks[it->second];
        ++t.calls;
        if (r.outcome == SpendOutcome::RefusedUnsent || r.outcome == SpendOutcome::Released) ++t.refusedCalls;
        for (const auto& c : spendTokenClasses()) {
            const auto tc = r.tokens.find(c);
            if (tc == r.tokens.end() || !tc->second.value) {
                ++t.missing[c];
                continue;
            }
            I64& sum = t.tokens[c];
            if (!addOk(sum, *tc->second.value, sum)) return overflow();
            if (c == "input" && !addOk(input, *tc->second.value, input)) return overflow();
            if (c == "output" && !addOk(output, *tc->second.value, output)) return overflow();
        }
        if (r.bookedMicros) {
            if (!addOk(t.bookedMicros, *r.bookedMicros, t.bookedMicros) || !addOk(booked, *r.bookedMicros, booked)) return overflow();
        } else {
            ++t.bookedMissing;
        }
        if (r.billedMicros) {
            if (t.billedMicros && !addOk(*t.billedMicros, *r.billedMicros, *t.billedMicros)) return overflow();
            if (!addOk(billed, *r.billedMicros, billed)) return overflow();
        } else {
            ++t.billedMissing;
            t.billedMicros.reset();
            billedAll = false;
        }
        if (r.uncachedEquivalentMicros) {
            if (!addOk(uncached, *r.uncachedEquivalentMicros, uncached)) return overflow();
        } else {
            uncachedAll = false;
        }
    }
    s.attemptedTasks = static_cast<I64>(s.tasks.size());
    const auto per = [&](I64 total) {
        SpendPerTask p;
        p.total = total;
        p.denominator = s.attemptedTasks;
        p.quotientHalfUp = p.denominator > 0 ? total / p.denominator + ((total % p.denominator) * 2 >= p.denominator ? 1 : 0) : 0;
        return p;
    };
    s.perTask["booked_micros"] = per(booked);
    if (billedAll) s.perTask["billed_micros"] = per(billed);
    if (uncachedAll) s.perTask["uncached_equivalent_micros"] = per(uncached);
    s.perTask["input_tokens"] = per(input);
    s.perTask["output_tokens"] = per(output);
    return s;
}

Json spendTaskSummaryJson(const SpendTaskSummary& s) {
    Json j = Json::object();
    j["attempted_tasks"] = s.attemptedTasks;
    Json tasks = Json::array();
    for (const auto& t : s.tasks) {
        Json o = Json::object();
        o["task"] = t.task;
        o["calls"] = t.calls;
        o["refused_calls"] = t.refusedCalls;
        Json tokens = Json::object();
        for (const auto& c : spendTokenClasses()) {
            Json e = Json::object();
            const auto v = t.tokens.find(c);
            const auto m = t.missing.find(c);
            e["total"] = v == t.tokens.end() ? I64{0} : v->second;
            e["missing"] = m == t.missing.end() ? 0 : m->second;
            tokens[c] = e;
        }
        o["tokens"] = tokens;
        o["booked_micros"] = t.bookedMicros;
        o["booked_missing"] = t.bookedMissing;
        if (t.billedMicros) o["billed_micros"] = *t.billedMicros;
        o["billed_missing"] = t.billedMissing;
        tasks.push(o);
    }
    j["tasks"] = tasks;
    Json per = Json::object();
    for (const auto& [name, p] : s.perTask) {
        Json e = Json::object();
        e["total"] = p.total;
        e["denominator"] = p.denominator;
        e["quotient_half_up"] = p.quotientHalfUp;
        per[name] = e;
    }
    j["per_task"] = per;
    return j;
}

Json spendSummaryJson(const SpendTaskSummary& s, const std::string& recordsSha256) {
    Json j = Json::object();
    j["schema"] = std::string(kSpendSummarySchema);
    j["records_sha256"] = recordsSha256;
    j["tasks"] = spendTaskSummaryJson(s);
    j["keys"] = Json(nullptr);
    return j;
}

}  // namespace mg::ai
