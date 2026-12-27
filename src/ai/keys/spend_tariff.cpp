// MG-1336: the dated spend tariff and its fixed-point pricing. See include/midigenesis/ai/spend_tariff.h.
#include "midigenesis/ai/spend_tariff.h"

#include <algorithm>
#include <limits>
#include <set>

#include "midigenesis/core/json.h"

namespace mg::ai {

namespace {

using I64 = std::int64_t;
constexpr I64 kMillion = 1000000;

bool addOk(I64 a, I64 b, I64& out) {
    if (a < 0 || b < 0 || a > std::numeric_limits<I64>::max() - b) return false;
    out = a + b;
    return true;
}

Result<SpendTariff> bad(const std::string& message) { return Result<SpendTariff>::fail("spend_tariff.invalid", message); }

bool onlyKeys(const Json& j, const std::set<std::string>& keys, std::string& unknown) {
    for (const auto& [k, v] : j.asObject()) {
        (void)v;
        if (!keys.count(k)) {
            unknown = k;
            return false;
        }
    }
    return true;
}

Result<I64> overflow(const std::string& what) { return Result<I64>::fail("spend.overflow", what + " does not fit in 64-bit micro-USD"); }

}  // namespace

const std::vector<std::string>& spendUsageClasses() {
    static const std::vector<std::string> c = {"input", "cache_read", "cache_write_5m", "cache_write_1h", "output"};
    return c;
}

const std::vector<std::string>& spendTierColumns() {
    static const std::vector<std::string> t = {"size_tier", "service_tier", "priority_tier", "batch_tier"};
    return t;
}

Result<SpendTariff> parseSpendTariff(std::string_view text) {
    auto doc = Json::parseStrict(text);
    if (!doc || !doc.value().isObject()) return bad("the tariff is not a JSON object");
    const Json& j = doc.value();
    std::string unknown;
    if (!onlyKeys(j, {"schema", "dated", "rates", "tiers", "fees"}, unknown)) return bad("unknown tariff key " + unknown);
    if (j["schema"].asString() != "mg.spend_tariff/1") return bad("schema must be mg.spend_tariff/1");
    if (!j["dated"].isString() || j["dated"].asString().empty()) return bad("dated must be a date string");
    SpendTariff t;
    t.dated = j["dated"].asString();
    if (!j["rates"].isObject()) return bad("rates must be an object");
    if (!onlyKeys(j["rates"], {spendUsageClasses().begin(), spendUsageClasses().end()}, unknown)) return bad("rates holds an unknown class " + unknown);
    for (const auto& c : spendUsageClasses()) {
        const Json& r = j["rates"][c];
        if (!r.isInt() || r.asInt() < 0) return bad("rates." + c + " must be an integer >= 0");
        t.rates[c] = r.asInt();
    }
    if (!j["tiers"].isObject()) return bad("tiers must be an object");
    if (!onlyKeys(j["tiers"], {spendTierColumns().begin(), spendTierColumns().end()}, unknown)) return bad("tiers holds an unknown column " + unknown);
    for (const auto& [column, values] : j["tiers"].asObject()) {
        if (!values.isObject()) return bad("tiers." + column + " must be an object of value: \"n/d\"");
        for (const auto& [value, factor] : values.asObject()) {
            auto f = factor.isString() ? parseRational(factor.asString()) : Result<Rational>::fail("journal.invalid", "");
            if (!f || value.empty()) return bad("tiers." + column + "." + value + " must be a rational \"n/d\"");
            if (column != "batch_tier" && f.value().num != f.value().den)
                return bad("tiers." + column + "." + value + ": only batch_tier may carry a factor other than 1/1");
            t.tiers[column][value] = f.value();
        }
    }
    if (!j["fees"].isObject()) return bad("fees must be an object");
    for (const auto& [name, price] : j["fees"].asObject()) {
        if (!price.isInt() || price.asInt() < 0 || name.empty()) return bad("fees." + name + " must be an integer >= 0");
        t.fees[name] = price.asInt();
    }
    return t;
}

Result<I64> classMicros(I64 count, I64 rate) {
    if (count < 0 || rate < 0) return Result<I64>::fail("spend.invalid", "a usage count and a rate must be >= 0");
    if (count == 0 || rate == 0) return I64{0};
    // count * rate / 1e6 = q * rate + r * rate / 1e6 with count = q * 1e6 + r; rate = rq * 1e6 + rr.
    const I64 q = count / kMillion, r = count % kMillion;
    if (q != 0 && rate > std::numeric_limits<I64>::max() / q) return overflow("a usage class");
    const I64 whole = q * rate;
    const I64 rq = rate / kMillion, rr = rate % kMillion;
    if (rq != 0 && r > std::numeric_limits<I64>::max() / rq) return overflow("a usage class");
    I64 part = 0;
    if (!addOk(r * rq, (r * rr + kMillion - 1) / kMillion, part)) return overflow("a usage class");  // r * rr < 1e12
    I64 out = 0;
    if (!addOk(whole, part, out)) return overflow("a usage class");
    return out;
}

Result<SpendPricing> priceUsage(const SpendTariff& tariff, const SpendUsage& usage) {
    using R = Result<SpendPricing>;
    SpendPricing p;
    const auto rateOf = [&](const std::string& c) {
        const auto it = tariff.rates.find(c);
        return it == tariff.rates.end() ? I64{0} : it->second;
    };
    for (const auto& c : spendUsageClasses()) {
        const auto it = usage.counts.find(c);
        const I64 n = it == usage.counts.end() ? 0 : it->second;
        auto billed = classMicros(n, rateOf(c));
        auto plain = classMicros(n, rateOf(c == "output" ? "output" : "input"));
        if (!billed) return R::fail(billed.error().code, billed.error().message);
        if (!plain) return R::fail(plain.error().code, plain.error().message);
        if (!addOk(p.classesMicros, billed.value(), p.classesMicros) || !addOk(p.uncachedClassesMicros, plain.value(), p.uncachedClassesMicros))
            return R::fail("spend.overflow", "the classes do not fit in 64-bit micro-USD");
    }
    for (const auto& column : spendTierColumns()) {
        const auto given = usage.tiers.find(column);
        const std::string value = given == usage.tiers.end() ? std::string() : given->second;
        const auto col = tariff.tiers.find(column);
        const auto priced = col == tariff.tiers.end() ? std::map<std::string, Rational>::const_iterator() : col->second.find(value);
        if (col == tariff.tiers.end() || priced == col->second.end()) {
            p.unpriced.push_back("tier:" + column + "=" + value);
            continue;
        }
        if (column == "batch_tier") {
            p.batchFactor = priced->second;
            p.batchDiscounted = priced->second.num != priced->second.den;
        }
    }
    for (const auto& [name, n] : usage.fees) {
        const auto it = tariff.fees.find(name);
        if (it == tariff.fees.end()) {
            p.unpriced.push_back("fee:" + name);
            continue;
        }
        if (n < 0) return R::fail("spend.invalid", "a fee count must be >= 0");
        if (n != 0 && it->second > std::numeric_limits<I64>::max() / n) return R::fail("spend.overflow", "the fees do not fit in 64-bit micro-USD");
        if (!addOk(p.feesMicros, n * it->second, p.feesMicros)) return R::fail("spend.overflow", "the fees do not fit in 64-bit micro-USD");
    }
    return p;
}

Result<I64> billedMicros(const SpendPricing& p) {
    if (!p.unpriced.empty()) return Result<I64>::fail("spend.unpriced", "the tariff does not price " + p.unpriced.front());
    auto discounted = ceilCostMicros(p.classesMicros, p.batchFactor);
    if (!discounted) return overflow("the batch amount");
    I64 out = 0;
    if (!addOk(discounted.value(), p.feesMicros, out)) return overflow("the bill");
    return out;
}

Result<I64> uncachedEquivalentMicros(const SpendPricing& p) {
    for (const auto& u : p.unpriced)
        if (u.rfind("fee:", 0) == 0) return Result<I64>::fail("spend.unpriced", "the tariff does not price " + u);
    I64 out = 0;
    if (!addOk(p.uncachedClassesMicros, p.feesMicros, out)) return overflow("the uncached-equivalent");
    return out;
}

}  // namespace mg::ai
