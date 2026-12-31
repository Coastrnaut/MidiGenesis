// MG-1336: `mg_evidence spend-reconcile`. See spend_reconcile.h and
// specs/1336-mg-1336-privacy-provider-spend-ledger-operator-interact/contracts/spend-reconcile.md.
//
// States per request (data-model.md): billed (settled charged), unanswered (dispatched, no settlement or last settled
// uncertain), refused (rate_limited or spend_refused: booked 0), released (reserved and never dispatched, or not_sent),
// replayed (listed as replayed in the manifest, never in the ledger) and not_dispatched (usage without a dispatch).
// Only billed requests count in the billed total; held amounts only in the held total; an absent bill is null, never 0.
#include "spend_reconcile.h"

#include "canonjson.h"
#include "files.h"

#include "midigenesis/core/project.h"

#include <algorithm>
#include <cctype>
#include <limits>
#include <optional>
#include <sstream>
#include <tuple>

namespace mgevidence {

namespace {

using I64 = std::int64_t;
using OptI64 = std::optional<I64>;

const std::vector<std::string> kUsageColumns = {"request_id", "lane",           "bound_version",  "e_micro_usd", "input",
                                                "cache_read", "cache_write_5m", "cache_write_1h", "output",      "size_tier",
                                                "service_tier", "priority_tier", "batch_tier",    "fees"};

[[noreturn]] void refuse(const std::string& code, const std::string& message) { throw EvidenceError(kExitRefused, code, message); }

std::vector<std::string> splitOn(std::string_view text, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : text) {
        if (c == sep) {
            out.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    out.push_back(cur);
    return out;
}

// Lines without their LF (and a CR before it); a missing final LF is allowed, an empty last piece is dropped.
std::vector<std::string> splitLines(std::string_view text) {
    auto lines = splitOn(text, '\n');
    if (!lines.empty() && lines.back().empty()) lines.pop_back();
    for (auto& l : lines)
        if (!l.empty() && l.back() == '\r') l.pop_back();
    return lines;
}

// Decimal digits only, at most int64.
std::optional<I64> parseI64(const std::string& s) {
    if (s.empty() || s.size() > 19) return std::nullopt;
    I64 v = 0;
    for (char c : s) {
        if (c < '0' || c > '9') return std::nullopt;
        const I64 d = c - '0';
        if (v > (std::numeric_limits<I64>::max() - d) / 10) return std::nullopt;
        v = v * 10 + d;
    }
    return v;
}

mg::Json strictObject(std::string_view text, const std::string& code, const std::string& what) {
    auto doc = mg::Json::parseStrict(text);
    if (!doc.ok() || !doc.value().isObject()) refuse(code, what + " is not a JSON object");
    return doc.value();
}

void exactKeys(const mg::Json& j, const std::set<std::string>& keys, const std::string& code, const std::string& where) {
    for (const auto& [k, v] : j.asObject()) {
        (void)v;
        if (!keys.count(k)) refuse(code, where + " has an unknown key " + k);
    }
    for (const auto& k : keys)
        if (!j.contains(k)) refuse(code, where + " has no " + k);
}

void addTo(I64& sum, I64 part, const std::string& who) {
    if ((part > 0 && sum > std::numeric_limits<I64>::max() - part) || (part < 0 && sum < std::numeric_limits<I64>::min() - part))
        refuse("spend_reconcile.overflow", who + ": an amount does not fit in 64-bit micro-USD");
    sum += part;
}

I64 checked(const mg::Result<I64>& r, const std::string& who) {
    if (!r.ok()) refuse("spend_reconcile.overflow", who + ": " + r.error().message);
    return r.value();
}

mg::Json opt(const OptI64& v) { return v ? mg::Json(*v) : mg::Json(nullptr); }

mg::Json idList(const std::set<std::string>& ids) {
    mg::Json a = mg::Json::array();
    for (const auto& id : ids) a.push(id);
    return a;
}

struct Row {
    std::string request, lane, state;
    OptI64 billed, booked, expected, uncached, difference;
    I64 held = 0;
    std::set<std::string> findings;
};

struct LaneSum {
    bool inLedger = false;
    I64 billed = 0, booked = 0, held = 0, remainder = 0;
    std::int64_t unnamed = 0;
    std::set<std::string> dispatched, refused, replayed, manifestMissing, ledgerMissing;
    std::set<std::string> findings;  // lane findings
};

}  // namespace

SpendPolicy parseSpendPolicy(std::string_view text) {
    const std::string code = "spend_reconcile.policy_invalid";
    const mg::Json j = strictObject(text, code, "the accounting policy");
    exactKeys(j, {"schema", "name", "cached", "batch", "unanswered"}, code, "the accounting policy");
    if (j["schema"].asString() != "mg.spend_accounting_policy/1") refuse(code, "schema must be mg.spend_accounting_policy/1");
    SpendPolicy p;
    p.name = j["name"].asString();
    p.cached = j["cached"].asString();
    p.batch = j["batch"].asString();
    if (!j["name"].isString() || p.name.empty()) refuse(code, "name must be a non-empty string");
    if (p.cached != "billed_rates" && p.cached != "uncached") refuse(code, "cached must be billed_rates or uncached");
    if (p.batch != "discounted" && p.batch != "undiscounted") refuse(code, "batch must be discounted or undiscounted");
    if (j["unanswered"].asString() != "worst_case_held") refuse(code, "unanswered must be worst_case_held");
    return p;
}

ProviderTotals parseProviderTotals(std::string_view text) {
    const std::string code = "spend_reconcile.provider_total_invalid";
    const mg::Json j = strictObject(text, code, "the provider-total file");
    exactKeys(j, {"schema", "read_utc", "unit_micros", "lanes"}, code, "the provider-total file");
    if (j["schema"].asString() != "mg.spend_provider_total/1") refuse(code, "schema must be mg.spend_provider_total/1");
    ProviderTotals t;
    if (!j["read_utc"].isString() || j["read_utc"].asString().empty()) refuse(code, "read_utc must be a time string");
    t.readUtc = j["read_utc"].asString();
    if (!j["unit_micros"].isInt() || (j["unit_micros"].asInt() != 1 && j["unit_micros"].asInt() != 10000))
        refuse(code, "unit_micros must be 1 or 10000");
    t.unitMicros = j["unit_micros"].asInt();
    if (!j["lanes"].isObject()) refuse(code, "lanes must be an object of lane: micros");
    for (const auto& [lane, v] : j["lanes"].asObject()) {
        if (lane.empty() || !v.isInt() || v.asInt() < 0) refuse(code, "lanes." + lane + " must be an integer >= 0");
        t.lanes[lane] = v.asInt();
    }
    return t;
}

std::map<std::string, LaneManifest> parseLaneManifest(std::string_view text) {
    const std::string code = "spend_reconcile.manifest_invalid";
    const mg::Json j = strictObject(text, code, "the lane manifest");
    exactKeys(j, {"schema", "lanes"}, code, "the lane manifest");
    if (j["schema"].asString() != "mg.spend_lane_manifest/1") refuse(code, "schema must be mg.spend_lane_manifest/1");
    if (!j["lanes"].isObject()) refuse(code, "lanes must be an object");
    std::map<std::string, LaneManifest> out;
    for (const auto& [lane, sets] : j["lanes"].asObject()) {
        const std::string where = "lanes." + lane;
        if (lane.empty() || !sets.isObject()) refuse(code, where + " must be an object");
        exactKeys(sets, {"dispatched", "refused", "replayed"}, code, where);
        LaneManifest m;
        std::set<std::string> seen;
        const std::pair<const char*, std::set<std::string>*> lists[] = {
            {"dispatched", &m.dispatched}, {"refused", &m.refused}, {"replayed", &m.replayed}};
        for (const auto& [name, target] : lists) {
            if (!sets[name].isArray()) refuse(code, where + "." + name + " must be a list of request ids");
            for (const auto& id : sets[name].asArray()) {
                if (!id.isString() || id.asString().empty()) refuse(code, where + "." + name + " holds an empty or non-text id");
                if (!seen.insert(id.asString()).second) refuse(code, where + " lists request " + id.asString() + " twice");
                target->insert(id.asString());
            }
        }
        out[lane] = m;
    }
    return out;
}

std::map<std::string, SpendUsageRow> parseSpendUsage(std::string_view text) {
    const std::string code = "spend_reconcile.usage_invalid";
    const auto lines = splitLines(text);
    if (lines.empty()) refuse(code, "the usage file has no header");
    const auto header = splitOn(lines[0], '\t');
    for (const auto& h : header)
        if (std::find(kUsageColumns.begin(), kUsageColumns.end(), h) == kUsageColumns.end())
            refuse(code, "column " + h + " is not on the pre-fixed list");
    for (const auto& c : kUsageColumns)
        if (std::find(header.begin(), header.end(), c) == header.end()) refuse(code, "column " + c + " is missing");
    if (header != kUsageColumns) refuse(code, "the columns must be in the pre-fixed order");
    std::map<std::string, SpendUsageRow> rows;
    for (std::size_t i = 1; i < lines.size(); ++i) {
        if (lines[i].empty()) continue;
        const std::string ln = "line " + std::to_string(i + 1);
        const auto f = splitOn(lines[i], '\t');
        if (f.size() != kUsageColumns.size()) refuse(code, ln + ": " + std::to_string(f.size()) + " fields, expected 14");
        std::map<std::string, std::string> v;
        for (std::size_t c = 0; c < kUsageColumns.size(); ++c) v[kUsageColumns[c]] = f[c];
        SpendUsageRow r;
        r.id = v["request_id"];
        r.lane = v["lane"];
        if (r.id.empty() || rows.count(r.id)) refuse(code, ln + " column request_id: empty or duplicate");
        if (r.lane.empty()) refuse(code, "row " + r.id + " column lane: empty");
        if (v["bound_version"].empty()) refuse(code, "row " + r.id + " column bound_version: empty");
        if (!parseI64(v["e_micro_usd"])) refuse(code, "row " + r.id + " column e_micro_usd: not a decimal integer");
        std::vector<std::string> usageCols = mg::ai::spendUsageClasses();
        for (const auto& t : mg::ai::spendTierColumns()) usageCols.push_back(t);
        usageCols.push_back("fees");
        int dashes = 0;
        for (const auto& c : usageCols) dashes += v[c] == "-" ? 1 : 0;
        if (dashes == static_cast<int>(usageCols.size())) {
            rows[r.id] = r;  // not reported
            continue;
        }
        if (dashes != 0) refuse(code, "row " + r.id + ": some usage fields are '-' (partial usage is damaged input)");
        r.reported = true;
        for (const auto& c : mg::ai::spendUsageClasses()) {
            const auto n = parseI64(v[c]);
            if (!n) refuse(code, "row " + r.id + " column " + c + ": not a decimal integer");
            r.usage.counts[c] = *n;
        }
        for (const auto& t : mg::ai::spendTierColumns()) r.usage.tiers[t] = v[t];
        if (v["fees"] != "none") {
            for (const auto& item : splitOn(v["fees"], ';')) {
                const auto colon = item.find(':');
                const auto n = colon == std::string::npos ? std::nullopt : parseI64(item.substr(colon + 1));
                if (!n || colon == 0) refuse(code, "row " + r.id + " column fees: '" + item + "'");
                r.usage.fees.emplace_back(item.substr(0, colon), *n);
            }
        }
        rows[r.id] = r;
    }
    return rows;
}

SpendReport reconcileSpend(const SpendInputs& in) {
    std::vector<Row> rows;
    std::map<std::string, LaneSum> lanes;
    std::set<std::tuple<std::string, std::string, std::string>> findings;  // lane, request, code
    std::set<std::string> usageUsed;

    std::map<std::string, int> nameCount;
    for (const auto& d : in.journal.requests)
        if (d.kind == "request" && !d.request.empty()) ++nameCount[d.request];

    for (const auto& d : in.journal.requests) {
        LaneSum& lane = lanes[d.pot];
        lane.inLedger = true;
        const std::string who = d.request.empty() ? "lane " + d.pot : "request " + d.request;
        using S = mg::ai::JournalRequestState;
        if (d.kind == "block") {  // never a request: its unspent remainder is listed per lane
            addTo(lane.remainder, d.reservedMicros, "lane " + d.pot);
            continue;
        }
        std::string state;
        switch (d.state) {
            case S::Charged: state = "billed"; break;
            case S::Dispatched:
            case S::Uncertain: state = "unanswered"; break;
            case S::RateLimited:
            case S::SpendRefused: state = "refused"; break;
            default: state = "released"; break;
        }
        if (state == "released") addTo(lane.remainder, d.reservedMicros, who);
        if (d.request.empty()) {  // unnamed: only in the lane sums
            ++lane.unnamed;
            if (state == "billed") addTo(lane.booked, d.costMicros, who);
            if (state == "unanswered") {
                addTo(lane.booked, d.heldMicros, who);
                addTo(lane.held, d.heldMicros, who);
            }
            lane.findings.insert("spend.unnamed");
            continue;
        }
        Row r;
        r.request = d.request;
        r.lane = d.pot;
        r.state = state;
        if (nameCount[d.request] > 1) r.findings.insert("spend.duplicate_request");
        const auto u = in.usage.find(d.request);
        const bool reported = u != in.usage.end() && u->second.reported;
        if (u != in.usage.end()) {
            usageUsed.insert(d.request);
            if (u->second.lane != d.pot)
                refuse("spend_reconcile.usage_invalid", "row " + d.request + " column lane: " + u->second.lane +
                                                            " differs from the ledger's lane " + d.pot);
        }
        std::optional<mg::ai::SpendPricing> pricing;
        if (reported) {
            auto p = mg::ai::priceUsage(in.tariff, u->second.usage);
            if (!p.ok()) refuse("spend_reconcile.overflow", who + ": " + p.error().message);
            pricing = p.value();
            if (!pricing->unpriced.empty()) r.findings.insert("spend.unpriced");
            auto ue = mg::ai::uncachedEquivalentMicros(*pricing);
            if (ue.ok()) r.uncached = ue.value();
            else if (ue.error().code != "spend.unpriced") checked(ue, who);
        }
        I64 bookedMore = d.bookedMoreMicros;
        if (state == "billed") {
            I64 booked = d.costMicros;
            addTo(booked, bookedMore, who);
            r.booked = booked;
            if (!reported) {
                r.findings.insert("spend.usage_missing");
            } else if (pricing->unpriced.empty()) {
                r.billed = checked(mg::ai::billedMicros(*pricing), who);
                // FR-004: the cached choice picks the base, the batch choice applies or omits the batch factor.
                const I64 base = in.policy.cached == "billed_rates" ? pricing->classesMicros : pricing->uncachedClassesMicros;
                I64 expected = pricing->batchDiscounted && in.policy.batch == "discounted"
                                   ? checked(mg::ai::ceilCostMicros(base, pricing->batchFactor), who)
                                   : base;
                addTo(expected, pricing->feesMicros, who);
                r.expected = expected;
            }
        } else if (state == "unanswered") {
            I64 booked = d.heldMicros;
            addTo(booked, bookedMore, who);
            r.booked = booked;
            r.held = d.heldMicros;
            r.expected = d.worstMicros;
            if (reported) r.findings.insert("spend.usage_unsettled");
        } else if (state == "refused") {
            r.booked = bookedMore;
            r.expected = I64{0};
            if (reported) r.findings.insert("spend.usage_unsettled");
        } else {  // released
            r.booked = bookedMore;
            if (reported) r.findings.insert("spend.not_dispatched");
        }
        if (r.booked && r.expected) {
            I64 diff = *r.booked;
            if (*r.expected > 0 && diff < std::numeric_limits<I64>::min() + *r.expected) refuse("spend_reconcile.overflow", who + ": the difference overflows");
            diff -= *r.expected;
            r.difference = diff;
            if (diff != 0) r.findings.insert("spend.policy_mismatch");
        }
        if (state == "billed" || state == "unanswered") lane.dispatched.insert(r.request);
        if (state == "refused") lane.refused.insert(r.request);
        rows.push_back(r);
    }

    // Replayed requests: never dispatched, so they add nothing; one with a dispatch in the ledger is named.
    for (const auto& [laneName, m] : in.manifest) {
        LaneSum& lane = lanes[laneName];
        for (const auto& id : m.replayed) {
            lane.replayed.insert(id);
            bool inLedger = false;
            for (auto& r : rows)
                if (r.request == id && r.lane == laneName && (r.state == "billed" || r.state == "unanswered" || r.state == "refused")) {
                    r.findings.insert("spend.replay_dispatched");
                    inLedger = true;
                }
            if (inLedger) continue;
            Row r;
            r.request = id;
            r.lane = laneName;
            r.state = "replayed";
            const auto u = in.usage.find(id);
            if (u != in.usage.end()) {
                usageUsed.insert(id);
                if (u->second.reported) r.findings.insert("spend.not_dispatched");
            }
            rows.push_back(r);
        }
    }
    // Usage rows with no request in the ledger: counted in no total.
    for (const auto& [id, u] : in.usage) {
        if (usageUsed.count(id)) continue;
        Row r;
        r.request = id;
        r.lane = u.lane;
        r.state = "not_dispatched";
        r.findings.insert("spend.not_dispatched");
        if (u.reported) {
            auto p = mg::ai::priceUsage(in.tariff, u.usage);
            if (!p.ok()) refuse("spend_reconcile.overflow", "request " + id + ": " + p.error().message);
            auto ue = mg::ai::uncachedEquivalentMicros(p.value());
            if (ue.ok()) r.uncached = ue.value();
        }
        lanes[u.lane];
        rows.push_back(r);
    }

    // Lane sums and set comparison.
    for (const auto& r : rows) {
        LaneSum& lane = lanes[r.lane];
        const std::string who = "request " + r.request;
        if (r.state == "billed" && r.billed) addTo(lane.billed, *r.billed, who);
        if ((r.state == "billed" || r.state == "unanswered" || r.state == "refused") && r.booked) addTo(lane.booked, *r.booked, who);
        if (r.state == "unanswered") addTo(lane.held, r.held, who);
        for (const auto& f : r.findings) findings.insert({r.lane, r.request, f});
    }
    for (const auto& entry : in.provider.lanes) lanes[entry.first];
    for (auto& [name, lane] : lanes) {
        const auto m = in.manifest.find(name);
        const bool inManifest = m != in.manifest.end();
        const bool inProvider = in.provider.lanes.count(name) > 0;
        if (!lane.inLedger && !inManifest && inProvider) lane.findings.insert("spend.unknown_lane");
        if (lane.inLedger && !inManifest) lane.findings.insert("spend.manifest_missing");
        if (!lane.inLedger && inManifest) lane.findings.insert("spend.ledger_missing");
        if ((lane.inLedger || inManifest) && !inProvider) lane.findings.insert("spend.provider_total_missing");
        const LaneManifest empty;
        const LaneManifest& mm = inManifest ? m->second : empty;
        const std::pair<const std::set<std::string>*, const std::set<std::string>*> pairs[] = {
            {&lane.dispatched, &mm.dispatched}, {&lane.refused, &mm.refused}};
        for (const auto& [ledgerSet, manifestSet] : pairs) {
            for (const auto& id : *ledgerSet)
                if (!manifestSet->count(id)) {
                    lane.manifestMissing.insert(id);
                    findings.insert({name, id, "spend.manifest_missing"});
                }
            for (const auto& id : *manifestSet)
                if (!ledgerSet->count(id)) {
                    lane.ledgerMissing.insert(id);
                    findings.insert({name, id, "spend.ledger_missing"});
                }
        }
        for (const auto& f : lane.findings) findings.insert({name, "", f});
    }
    if (in.journal.damaged) findings.insert({"", "", "spend.ledger_damaged"});

    // Provider difference (after the lane findings above, so it can be added to the same set).
    std::map<std::string, std::pair<I64, OptI64>> rounded;  // lane -> billed rounded, difference
    for (auto& [name, lane] : lanes) {
        const I64 unit = in.provider.unitMicros;
        I64 half = lane.billed;
        addTo(half, unit / 2, "lane " + name);
        const I64 billedRounded = half / unit * unit;
        OptI64 diff;
        const auto p = in.provider.lanes.find(name);
        if (p != in.provider.lanes.end()) {
            diff = p->second - billedRounded;  // both >= 0
            if (*diff != 0) findings.insert({name, "", "spend.provider_difference"});
        }
        rounded[name] = {billedRounded, diff};
    }

    // Report.
    std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) {
        return std::tie(a.lane, a.request) < std::tie(b.lane, b.request);
    });
    SpendReport out;
    mg::Json requests = mg::Json::array();
    for (const auto& r : rows) {
        mg::Json o = mg::Json::object();
        o["request"] = r.request;
        o["lane"] = r.lane;
        o["state"] = r.state;
        o["billed_micros"] = opt(r.billed);
        o["booked_micros"] = opt(r.booked);
        o["expected_booking_micros"] = opt(r.expected);
        o["uncached_equivalent_micros"] = opt(r.uncached);
        o["held_micros"] = r.held;
        o["difference_micros"] = opt(r.difference);
        o["findings"] = idList(r.findings);
        requests.push(o);
    }
    mg::Json laneList = mg::Json::array();
    I64 billed = 0, booked = 0, held = 0;
    for (const auto& [name, lane] : lanes) {
        bool laneOk = true;
        for (const auto& f : findings)
            if (std::get<0>(f) == name) laneOk = false;
        mg::Json o = mg::Json::object();
        o["lane"] = name;
        const auto p = in.provider.lanes.find(name);
        o["provider_total_micros"] = p == in.provider.lanes.end() ? mg::Json(nullptr) : mg::Json(p->second);
        o["billed_micros"] = lane.billed;
        o["billed_rounded_micros"] = rounded[name].first;
        o["difference_micros"] = opt(rounded[name].second);
        o["booked_micros"] = lane.booked;
        o["held_micros"] = lane.held;
        o["reserved_remainder_micros"] = lane.remainder;
        o["dispatched"] = static_cast<I64>(lane.dispatched.size());
        o["refused"] = static_cast<I64>(lane.refused.size());
        o["replayed"] = static_cast<I64>(lane.replayed.size());
        o["unnamed"] = lane.unnamed;
        o["manifest_missing"] = idList(lane.manifestMissing);
        o["ledger_missing"] = idList(lane.ledgerMissing);
        o["reconciled"] = laneOk;
        laneList.push(o);
        addTo(billed, lane.billed, "the run");
        addTo(booked, lane.booked, "the run");
        addTo(held, lane.held, "the run");
    }
    mg::Json findingList = mg::Json::array();
    for (const auto& [lane, request, code] : findings) {
        mg::Json f = mg::Json::object();
        f["code"] = code;
        f["lane"] = lane.empty() ? mg::Json(nullptr) : mg::Json(lane);
        f["request"] = request.empty() ? mg::Json(nullptr) : mg::Json(request);
        findingList.push(f);
        out.findings.push_back(SpendFinding{code, lane, request});
    }
    mg::Json inputs = mg::Json::object();
    for (const auto& [name, sha] : in.inputSha256) {
        mg::Json e = mg::Json::object();
        e["sha256"] = sha;
        inputs[name] = e;
    }
    mg::Json policy = mg::Json::object();
    policy["name"] = in.policy.name;
    policy["cached"] = in.policy.cached;
    policy["batch"] = in.policy.batch;
    policy["unanswered"] = "worst_case_held";
    mg::Json totals = mg::Json::object();
    totals["billed_micros"] = billed;
    totals["booked_micros"] = booked;
    totals["held_micros"] = held;
    out.reconciled = findings.empty();
    mg::Json& rep = out.report;
    rep = mg::Json::object();
    rep["schema"] = "mg.spend_reconcile/1";
    rep["inputs"] = inputs;
    rep["tariff_dated"] = in.tariff.dated;
    rep["policy_sha256"] = in.policySha256;
    rep["policy"] = policy;
    rep["provider_read_utc"] = in.provider.readUtc;
    rep["unit_micros"] = in.provider.unitMicros;
    rep["requests"] = requests;
    rep["lanes"] = laneList;
    rep["totals"] = totals;
    rep["quarantined"] = static_cast<I64>(in.journal.quarantined);
    rep["reconciled"] = out.reconciled;
    rep["findings"] = findingList;
    return out;
}

namespace {

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// FR-001: true when writing to `out` could change the existing file `input`, whatever name, letter case or link leads to it, and
// also when the system can't tell. Through a network share the system can call one file two; so a file with the same bytes counts as
// the input too, and a copy of an input is refused on purpose. A file that isn't there or can't be read is left to the reading and
// the writing below, which end with 3: a folder or a locked file under --out is no input.
bool mayBeSameFile(const fs::path& out, const fs::path& input) {
    std::error_code ec;
    const auto there = [&ec](const fs::path& p) { return fs::status(p, ec).type() != fs::file_type::not_found; };
    if (!there(out) || !there(input)) return false;
    const bool same = fs::equivalent(out, input, ec);
    if (ec || same) return true;
    const auto old = readBytes(out), given = readBytes(input);
    return old && given && *old == *given;
}

Outcome runReconcile(const Args& a) {
    const std::vector<std::string> fileOptions = {"journal", "usage", "tariff", "policy", "provider-total", "manifest", "out"};
    std::map<std::string, std::string> paths;
    for (const auto& k : fileOptions) {
        const auto v = a.value(k);
        if (!v || v->empty()) throw EvidenceError(kExitUsage, "evidence.usage.argument", "spend-reconcile needs --" + k);
        paths[k] = *v;
    }
    const auto policySha = a.value("policy-sha256");
    if (!policySha || policySha->size() != 64 ||
        !std::all_of(policySha->begin(), policySha->end(), [](unsigned char c) { return std::isxdigit(c) != 0; }))
        throw EvidenceError(kExitUsage, "evidence.usage.argument", "spend-reconcile needs --policy-sha256 with 64 hex digits");
    // Sealed paths: refused before any file is opened.
    for (const auto& k : fileOptions) {
        const std::string low = lower(paths[k]);
        for (const char* bad : {"holdout", "bin-root", "freeze", "reserve-build"})
            if (low.find(bad) != std::string::npos)
                refuse("spend_reconcile.forbidden_path", "--" + k + " path contains '" + bad + "'; nothing was opened");
    }
    // --out is never one of the inputs: refused before anything is written. atomicWrite goes through a hidden file beside it.
    const fs::path out = pathFromUtf8(paths["out"]);
    const fs::path hidden = atomicTemp(out);
    for (const auto& k : fileOptions)
        if (const fs::path input = pathFromUtf8(paths[k]); k != "out" && (mayBeSameFile(out, input) || mayBeSameFile(hidden, input)))
            refuse("spend_reconcile.out_is_input",
                   "--out would write over the --" + k + " file or a copy of it, or the system can't tell the two apart; nothing was written. Give --out another name");
    std::map<std::string, std::string> bytes;
    for (const auto& k : fileOptions) {
        if (k == "out") continue;
        const auto b = readBytes(pathFromUtf8(paths[k]));
        if (!b) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read the --" + k + " file");
        bytes[k] = *b;
    }
    SpendInputs in;
    in.policySha256 = mg::sha256Hex(bytes["policy"]);
    if (in.policySha256 != lower(*policySha))
        refuse("spend.policy_unregistered", "the accounting policy's SHA-256 differs from --policy-sha256");
    in.policy = parseSpendPolicy(bytes["policy"]);
    auto tariff = mg::ai::parseSpendTariff(bytes["tariff"]);
    if (!tariff.ok()) refuse("spend_reconcile.tariff_invalid", tariff.error().message);
    in.tariff = tariff.value();
    in.provider = parseProviderTotals(bytes["provider-total"]);
    in.manifest = parseLaneManifest(bytes["manifest"]);
    auto journal = mg::ai::journalRequestDetails(bytes["journal"]);
    if (!journal.ok())
        refuse(journal.error().code == "journal.header_invalid" ? "journal.header_invalid" : "spend_reconcile.journal_invalid",
               journal.error().message);
    in.journal = journal.value();
    in.usage = parseSpendUsage(bytes["usage"]);
    const std::map<std::string, std::string> names = {{"journal", "journal"}, {"usage", "usage"}, {"tariff", "tariff"},
                                                      {"policy", "policy"}, {"provider-total", "provider_total"},
                                                      {"manifest", "manifest"}};
    for (const auto& [option, name] : names) in.inputSha256[name] = mg::sha256Hex(bytes[option]);

    const SpendReport rep = reconcileSpend(in);
    const std::string text = dumps(rep.report, Form::Pretty);
    if (!atomicWrite(out, text)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write the --out report");
    const mg::Json& t = rep.report["totals"];
    const std::string sums = "billed " + std::to_string(t["billed_micros"].asInt()) + ", booked " +
                             std::to_string(t["booked_micros"].asInt()) + ", held " + std::to_string(t["held_micros"].asInt()) +
                             " micro-USD";
    if (!rep.reconciled) {
        std::string message = "spend-reconcile: mismatch (" + sums + "):";
        for (const auto& f : rep.findings) {
            message += " " + f.code;
            if (!f.lane.empty()) message += " lane " + f.lane;
            if (!f.request.empty()) message += " request " + f.request;
            message += ";";
        }
        throw EvidenceError(kExitValidation, "spend_reconcile.mismatch", message);
    }
    mg::Json result = mg::Json::object();
    result["reconciled"] = true;
    result["requests"] = static_cast<I64>(rep.report["requests"].size());
    result["lanes"] = static_cast<I64>(rep.report["lanes"].size());
    result["totals"] = t;
    result["report_sha256"] = mg::sha256Hex(text);
    Outcome o = Outcome::ok(result);
    o.text = "spend-reconcile: reconciled, " + std::to_string(rep.report["requests"].size()) + " requests in " +
             std::to_string(rep.report["lanes"].size()) + " lanes; " + sums + "\n";
    return o;
}

}  // namespace

Command spendReconcileCommand() {
    Command c;
    c.name = "spend-reconcile";
    c.summary = "MG-1336: reconcile a paid run's spend ledger with the provider's usage, the tariff, the registered policy, "
                "the provider totals and the lane manifest (offline, read-only)";
    c.schema = "mg.spend_reconcile/1";
    c.usage = "--journal JOURNAL.jsonl --usage USAGE.tsv --tariff TARIFF.json --policy POLICY.json --policy-sha256 HEX "
              "--provider-total TOTALS.json --manifest MANIFEST.json --out REPORT.json [--json]";
    c.valueOptions = {"journal", "usage", "tariff", "policy", "policy-sha256", "provider-total", "manifest", "out"};
    c.run = runReconcile;
    return c;
}

}  // namespace mgevidence
