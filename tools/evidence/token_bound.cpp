// MG-1153: `mg_evidence token-bound --check` (specs/1153-mg-1153-tokenizer-bound-report-e-billed/contracts/token-bound.md).
// Read-only except --out. Reads a usage file of the 14 pre-fixed cost columns (never an outcome column), a dated price
// table and the ended-lanes list; computes B_ue per row in integer micro-USD with checked arithmetic; checks (i) every
// non-zero usage class, tier value and fee is priced and (ii) E >= B_ue; writes one canonical report labelled "scale
// reference, not tuning". Exit codes (MG-1023 table): 0 pass, 5 fail (report written), 7 input refused (no report),
// 2 usage, 3 io, 1 internal error only. No network, no provider call, no option that writes a bound or price.
#include "canonjson.h"
#include "cli.h"
#include "commands.h"

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <sstream>

namespace fs = std::filesystem;

namespace mgevidence {

namespace {

const std::vector<std::string> kColumns = {"request_id",     "lane",           "bound_version", "e_micro_usd",
                                           "input",          "cache_read",     "cache_write_5m", "cache_write_1h",
                                           "output",         "size_tier",      "service_tier",  "priority_tier",
                                           "batch_tier",     "fees"};
const std::vector<std::string> kInputRateClasses = {"input", "cache_read", "cache_write_5m", "cache_write_1h"};
const std::vector<std::string> kTiers = {"size_tier", "service_tier", "priority_tier", "batch_tier"};
constexpr const char* kLabel = "scale reference, not tuning";

[[noreturn]] void refuse(const std::string& code, const std::string& message) {
    throw EvidenceError(kExitRefused, code, message);
}

std::string readInput(const std::string& path) {
    std::ifstream in(fs::path(path), std::ios::binary);
    if (!in) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + path);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

std::vector<std::string> splitLines(const std::string& text) {
    std::vector<std::string> lines;
    std::string cur;
    for (char c : text) {
        if (c == '\n') {
            if (!cur.empty() && cur.back() == '\r') cur.pop_back();
            lines.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) {
        if (cur.back() == '\r') cur.pop_back();
        lines.push_back(cur);
    }
    return lines;
}

std::vector<std::string> splitTabs(const std::string& line) {
    std::vector<std::string> f;
    std::string cur;
    for (char c : line) {
        if (c == '\t') {
            f.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    f.push_back(cur);
    return f;
}

// Decimal digits only, at most 20 digits and at most UINT64_MAX.
std::optional<std::uint64_t> parseU64(const std::string& s) {
    if (s.empty() || s.size() > 20) return std::nullopt;
    std::uint64_t v = 0;
    for (char c : s) {
        if (c < '0' || c > '9') return std::nullopt;
        const std::uint64_t d = static_cast<std::uint64_t>(c - '0');
        if (v > (std::numeric_limits<std::uint64_t>::max() - d) / 10) return std::nullopt;
        v = v * 10 + d;
    }
    return v;
}

struct Prices {
    std::string dated;
    std::uint64_t inputRate = 0, outputRate = 0;
    std::set<std::string> classes;
    std::map<std::string, std::set<std::string>> tiers;
    std::map<std::string, std::uint64_t> fees;
};

Prices parsePrices(const std::string& text) {
    auto doc = mg::Json::parseStrict(text);
    if (!doc.ok() || !doc.value().isObject()) refuse("token_bound.prices_invalid", "price table is not a JSON object");
    const mg::Json& j = doc.value();
    const std::set<std::string> keys = {"schema", "dated", "input_micro_usd_per_mtok", "output_micro_usd_per_mtok",
                                        "allowed_usage_classes", "allowed_tiers", "fees"};
    for (const auto& [k, v] : j.asObject()) {
        (void)v;
        if (!keys.count(k)) refuse("token_bound.prices_invalid", "unknown price table key " + k);
    }
    for (const auto& k : keys)
        if (!j.contains(k)) refuse("token_bound.prices_invalid", "missing price table key " + k);
    if (j["schema"].asString() != "mg.token_bound.prices/1")
        refuse("token_bound.prices_invalid", "schema must be mg.token_bound.prices/1");
    Prices p;
    if (!j["dated"].isString() || j["dated"].asString().empty()) refuse("token_bound.prices_invalid", "dated must be a date string");
    p.dated = j["dated"].asString();
    auto rate = [&](const char* k) {
        auto v = j[k].asIntExact();
        if (!v.ok() || v.value() < 0) refuse("token_bound.prices_invalid", std::string(k) + " must be an integer >= 0");
        return static_cast<std::uint64_t>(v.value());
    };
    p.inputRate = rate("input_micro_usd_per_mtok");
    p.outputRate = rate("output_micro_usd_per_mtok");
    if (!j["allowed_usage_classes"].isArray()) refuse("token_bound.prices_invalid", "allowed_usage_classes must be a list");
    for (const auto& c : j["allowed_usage_classes"].asArray()) {
        const std::string name = c.asString();
        if (!c.isString() || (std::find(kInputRateClasses.begin(), kInputRateClasses.end(), name) == kInputRateClasses.end() &&
                              name != "output"))
            refuse("token_bound.prices_invalid", "allowed_usage_classes holds an unknown class");
        p.classes.insert(name);
    }
    if (!j["allowed_tiers"].isObject()) refuse("token_bound.prices_invalid", "allowed_tiers must be an object");
    for (const auto& [k, v] : j["allowed_tiers"].asObject()) {
        if (std::find(kTiers.begin(), kTiers.end(), k) == kTiers.end() || !v.isArray())
            refuse("token_bound.prices_invalid", "allowed_tiers key " + k + " is not a tier column with a list");
        for (const auto& t : v.asArray()) {
            if (!t.isString()) refuse("token_bound.prices_invalid", "allowed_tiers values must be strings");
            p.tiers[k].insert(t.asString());
        }
    }
    if (!j["fees"].isObject()) refuse("token_bound.prices_invalid", "fees must be an object");
    for (const auto& [k, v] : j["fees"].asObject()) {
        auto f = v.asIntExact();
        if (!f.ok() || f.value() < 0) refuse("token_bound.prices_invalid", "fee " + k + " must be an integer >= 0");
        p.fees[k] = static_cast<std::uint64_t>(f.value());
    }
    return p;
}

std::set<std::string> parseLanes(const std::string& text) {
    const auto lines = splitLines(text);
    if (lines.empty() || lines[0] != "lane\tend_record_sha256")
        refuse("token_bound.lanes_invalid", "header must be 'lane<TAB>end_record_sha256'");
    std::set<std::string> lanes;
    for (std::size_t i = 1; i < lines.size(); ++i) {
        if (lines[i].empty()) continue;
        const auto f = splitTabs(lines[i]);
        bool hex = f.size() == 2 && f[1].size() == 64;
        if (hex)
            for (char c : f[1]) hex = hex && ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'));
        if (!hex || f[0].empty()) refuse("token_bound.lanes_invalid", "line " + std::to_string(i + 1) + " is not '<lane>\\t<sha256>'");
        if (!lanes.insert(f[0]).second) refuse("token_bound.lanes_invalid", "duplicate lane " + f[0]);
    }
    return lanes;
}

std::uint64_t addChecked(std::uint64_t a, std::uint64_t b, const std::string& row) {
    if (a > std::numeric_limits<std::uint64_t>::max() - b) refuse("token_bound.overflow", "row " + row + ": B_ue overflows");
    return a + b;
}

// ceil(count * rate / 1e6) without overflow of the product (128-bit split by the divisor).
std::uint64_t ceilCost(std::uint64_t count, std::uint64_t rate, const std::string& row) {
    if (count == 0 || rate == 0) return 0;
    const std::uint64_t q = count / 1000000, r = count % 1000000;
    // count * rate / 1e6 = q * rate + r * rate / 1e6
    if (q != 0 && rate > std::numeric_limits<std::uint64_t>::max() / q) refuse("token_bound.overflow", "row " + row + ": B_ue overflows");
    const std::uint64_t whole = q * rate;
    // r < 1e6, so r * rate overflows only when rate > ~1.8e13; split rate the same way.
    const std::uint64_t rq = rate / 1000000, rr = rate % 1000000;
    if (rq != 0 && r > std::numeric_limits<std::uint64_t>::max() / rq) refuse("token_bound.overflow", "row " + row + ": B_ue overflows");
    const std::uint64_t part = r * rq + (r * rr + 999999) / 1000000;  // r * rr < 1e12, no overflow
    return addChecked(whole, part, row);
}

struct Row {
    std::string id, lane, boundVersion;
    std::uint64_t e = 0;
    bool excluded = false;
    std::uint64_t b = 0;
    std::int64_t margin = 0;
    std::vector<std::string> reasons;
    bool boundFail = false, classFail = false;
};

Outcome runCheck(const Args& a) {
    if (!a.flag("check")) throw EvidenceError(kExitUsage, "evidence.usage.argument", "token-bound needs --check");
    std::map<std::string, std::string> paths;
    for (const char* k : {"in", "prices", "ended-lanes", "out"}) {
        const auto v = a.value(k);
        if (!v || v->empty()) throw EvidenceError(kExitUsage, "evidence.usage.argument", std::string("token-bound needs --") + k);
        paths[k] = *v;
    }
    for (const auto& [k, p] : paths) {
        std::string low = p;
        std::transform(low.begin(), low.end(), low.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        for (const char* bad : {"holdout", "bin-root", "freeze", "reserve-build"})
            if (low.find(bad) != std::string::npos)
                refuse("token_bound.forbidden_path", "--" + k + " path contains '" + bad + "'; nothing was opened");
    }
    const std::string usageText = readInput(paths["in"]);
    const std::string pricesText = readInput(paths["prices"]);
    const std::string lanesText = readInput(paths["ended-lanes"]);
    const Prices prices = parsePrices(pricesText);
    const std::set<std::string> lanes = parseLanes(lanesText);

    const auto lines = splitLines(usageText);
    if (lines.empty()) refuse("token_bound.missing_column", "the usage file has no header; missing column request_id");
    const auto header = splitTabs(lines[0]);
    for (const auto& h : header)
        if (std::find(kColumns.begin(), kColumns.end(), h) == kColumns.end())
            refuse("token_bound.extra_column", "column " + h + " is not on the pre-fixed list");
    for (const auto& c : kColumns)
        if (std::find(header.begin(), header.end(), c) == header.end())
            refuse("token_bound.missing_column", "column " + c + " is missing");
    if (header != kColumns) refuse("token_bound.missing_column", "the columns must be in the pre-fixed order");

    std::vector<Row> rows;
    std::set<std::string> ids, versions;
    for (std::size_t i = 1; i < lines.size(); ++i) {
        if (lines[i].empty()) continue;
        const std::string ln = "line " + std::to_string(i + 1);
        const auto f = splitTabs(lines[i]);
        if (f.size() != kColumns.size())
            refuse("token_bound.bad_value", ln + ": " + std::to_string(f.size()) + " fields, expected 14");
        std::map<std::string, std::string> v;
        for (std::size_t c = 0; c < kColumns.size(); ++c) v[kColumns[c]] = f[c];
        Row r;
        r.id = v["request_id"];
        if (r.id.empty() || !ids.insert(r.id).second) refuse("token_bound.bad_value", ln + ": request_id empty or duplicate");
        r.lane = v["lane"];
        r.boundVersion = v["bound_version"];
        if (r.boundVersion.empty()) refuse("token_bound.bad_value", "row " + r.id + ": bound_version empty");
        const auto e = parseU64(v["e_micro_usd"]);
        if (!e) refuse("token_bound.bad_value", "row " + r.id + " column e_micro_usd: not a decimal integer");
        r.e = *e;
        if (!lanes.count(r.lane)) refuse("token_bound.lane_not_ended", "row " + r.id + ": lane " + r.lane + " has no end record");
        int dashes = 0;
        const std::vector<std::string> usageCols = {"input", "cache_read", "cache_write_5m", "cache_write_1h", "output",
                                                    "size_tier", "service_tier", "priority_tier", "batch_tier", "fees"};
        for (const auto& c : usageCols) dashes += v[c] == "-" ? 1 : 0;
        if (dashes == static_cast<int>(usageCols.size())) {
            r.excluded = true;
            versions.insert(r.boundVersion);
            rows.push_back(r);
            continue;
        }
        if (dashes != 0) refuse("token_bound.partial_usage", "row " + r.id + ": some usage fields are '-'");
        std::map<std::string, std::uint64_t> counts;
        for (const auto& c : {"input", "cache_read", "cache_write_5m", "cache_write_1h", "output"}) {
            const auto n = parseU64(v[c]);
            if (!n) refuse("token_bound.bad_value", "row " + r.id + " column " + c + ": not a decimal integer");
            counts[c] = *n;
        }
        std::vector<std::pair<std::string, std::uint64_t>> feeItems;
        if (v["fees"] != "none") {
            std::string item;
            std::istringstream fs_(v["fees"]);
            while (std::getline(fs_, item, ';')) {
                const auto colon = item.find(':');
                const auto n = colon == std::string::npos ? std::nullopt : parseU64(item.substr(colon + 1));
                if (!n || colon == 0) refuse("token_bound.bad_value", "row " + r.id + " column fees: '" + item + "'");
                feeItems.emplace_back(item.substr(0, colon), *n);
            }
        }
        // Check (i): every non-zero class, tier value and fee is priced.
        for (const auto& [c, n] : counts)
            if (n != 0 && !prices.classes.count(c)) r.reasons.push_back("class: " + c), r.classFail = true;
        for (const auto& t : kTiers) {
            const auto it = prices.tiers.find(t);
            if (it == prices.tiers.end() || !it->second.count(v[t]))
                r.reasons.push_back("class: " + t + "=" + v[t]), r.classFail = true;
        }
        for (const auto& [name, n] : feeItems)
            if (!prices.fees.count(name)) r.reasons.push_back("class: fee " + name), r.classFail = true;
        // B_ue with checked arithmetic.
        std::uint64_t b = 0;
        for (const auto& c : kInputRateClasses) b = addChecked(b, ceilCost(counts[c], prices.inputRate, r.id), r.id);
        b = addChecked(b, ceilCost(counts["output"], prices.outputRate, r.id), r.id);
        for (const auto& [name, n] : feeItems) {
            const auto it = prices.fees.find(name);
            if (it == prices.fees.end()) continue;
            if (n != 0 && it->second > std::numeric_limits<std::uint64_t>::max() / n)
                refuse("token_bound.overflow", "row " + r.id + ": B_ue overflows");
            b = addChecked(b, n * it->second, r.id);
        }
        constexpr std::uint64_t kMax = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        if (b > kMax || r.e > kMax) refuse("token_bound.overflow", "row " + r.id + ": margin overflows int64");
        r.b = b;
        r.margin = static_cast<std::int64_t>(r.e) - static_cast<std::int64_t>(b);
        if (r.margin < 0) {
            r.boundFail = true;
            r.reasons.insert(r.reasons.begin(), "bound: E=" + std::to_string(r.e) + " B_ue=" + std::to_string(b) +
                                                     " margin=" + std::to_string(r.margin));
        }
        versions.insert(r.boundVersion);
        rows.push_back(r);
    }
    if (rows.empty()) refuse("token_bound.no_rows", "the usage file has no rows");

    // Report.
    mg::Json report = mg::Json::object();
    report["schema"] = "mg.token_bound.report/1";
    report["label"] = kLabel;
    mg::Json fieldList = mg::Json::array();
    for (const auto& c : kColumns) fieldList.push(c);
    report["field_list"] = fieldList;
    mg::Json inputs = mg::Json::object();
    auto entry = [](const std::string& path, const std::string& bytes) {
        mg::Json o = mg::Json::object();
        o["name"] = fs::path(path).filename().string();  // base name only, never the folder
        o["sha256"] = mg::sha256Hex(bytes);
        return o;
    };
    inputs["usage"] = entry(paths["in"], usageText);
    inputs["prices"] = entry(paths["prices"], pricesText);
    inputs["ended_lanes"] = entry(paths["ended-lanes"], lanesText);
    report["inputs"] = inputs;
    report["prices_dated"] = prices.dated;
    mg::Json bv = mg::Json::array();
    for (const auto& v : versions) bv.push(v);
    report["bound_versions"] = bv;
    mg::Json rowsJson = mg::Json::array();
    std::int64_t compared = 0, passed = 0, failed = 0, excluded = 0;
    std::optional<std::pair<std::int64_t, std::string>> minMargin;
    bool anyBound = false, anyClass = false;
    std::string failMessage;
    for (const auto& r : rows) {
        mg::Json o = mg::Json::object();
        o["request_id"] = r.id;
        o["lane"] = r.lane;
        mg::Json reasons = mg::Json::array();
        for (const auto& s : r.reasons) reasons.push(s);
        o["reasons"] = reasons;
        if (r.excluded) {
            ++excluded;
            o["status"] = "no_reported_usage";
        } else {
            ++compared;
            o["e_micro_usd"] = static_cast<std::int64_t>(r.e);
            o["b_ue_micro_usd"] = static_cast<std::int64_t>(r.b);
            o["margin_micro_usd"] = r.margin;
            const bool fail = r.boundFail || r.classFail;
            o["status"] = fail ? "fail" : "pass";
            (fail ? failed : passed) += 1;
            anyBound = anyBound || r.boundFail;
            anyClass = anyClass || r.classFail;
            if (fail) {
                failMessage += (failMessage.empty() ? "" : "; ") + r.id + ":";
                for (const auto& s : r.reasons) failMessage += " " + s;
            }
            if (!minMargin || r.margin < minMargin->first) minMargin = std::make_pair(r.margin, r.id);
        }
        rowsJson.push(o);
    }
    report["rows"] = rowsJson;
    if (minMargin) {
        mg::Json m = mg::Json::object();
        m["margin_micro_usd"] = minMargin->first;
        m["request_id"] = minMargin->second;
        report["min_margin"] = m;
    } else {
        report["min_margin"] = mg::Json();
    }
    mg::Json counts = mg::Json::object();
    counts["rows"] = static_cast<std::int64_t>(rows.size());
    counts["compared"] = compared;
    counts["passed"] = passed;
    counts["failed"] = failed;
    counts["excluded_no_usage"] = excluded;
    report["counts"] = counts;
    const bool pass = compared > 0 && failed == 0;
    report["result"] = pass ? "pass" : "fail";
    const std::string text = dumps(report, Form::Pretty);
    {
        std::ofstream out(fs::path{paths["out"]}, std::ios::binary | std::ios::trunc);
        out << text;
        if (!out) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + paths["out"]);
    }
    if (compared == 0)
        throw EvidenceError(kExitValidation, "token_bound.none_compared", "no row has reported usage; an all-excluded file is never a pass");
    if (anyBound) throw EvidenceError(kExitValidation, "token_bound.row_fail", failMessage);
    if (anyClass) throw EvidenceError(kExitValidation, "token_bound.class_unpriced", failMessage);
    mg::Json result = mg::Json::object();
    result["result"] = "pass";
    result["counts"] = counts;
    result["min_margin"] = report["min_margin"];
    result["report_sha256"] = mg::sha256Hex(text);
    Outcome o = Outcome::ok(result);
    o.text = "token-bound: pass, " + std::to_string(compared) + " compared, min margin " +
             std::to_string(minMargin->first) + " micro-USD (" + minMargin->second + "); report " + paths["out"] + "\n";
    return o;
}

}  // namespace

Command tokenBoundCommand() {
    Command c;
    c.name = "token-bound";
    c.summary = "check that the billed E covers B_ue per request on ended lanes (MG-1153; scale reference, not tuning)";
    c.schema = "mg.token_bound.report/1";
    c.usage = "--check --in USAGE.tsv --prices PRICES.json --ended-lanes LANES.tsv --out REPORT.json [--json]";
    c.valueOptions = {"in", "prices", "ended-lanes", "out"};
    c.flagOptions = {"check"};
    c.run = runCheck;
    return c;
}

}  // namespace mgevidence
