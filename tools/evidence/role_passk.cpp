// mg_evidence role-passk (MG-1274): per-role proposal rejection rate and pass^k from run records, offline.
//
// Input: JSON lines, one record per line (schema mg.role_passk.record/1): role, brief, seed, repeat, proposals,
// rejected, success. A task is (brief, seed) within one role; roles are never pooled. For a task with n >= k repeats
// and c successes, pass^k = C(c,k)/C(n,k) (all k repeats succeed) and, for contrast only, pass@k = 1 - C(n-c,k)/C(n,k)
// (at least one of k succeeds). Tasks with n < k are counted as excluded. The rejection rate is the sum of rejected
// over the sum of proposals over all the role's records (null when no proposals). Contract:
// specs/1274-mg-1274-per-role-rejection-rate-and-pass-k-report/contracts/role-passk.md.
#include "canonjson.h"
#include "cli.h"
#include "commands.h"

#include "midigenesis/core/json.h"

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <utility>

namespace mgevidence {
namespace {

namespace fs = std::filesystem;

constexpr const char* kRecordSchema = "mg.role_passk.record/1";
constexpr const char* kReportSchema = "mg.role_passk.report/1";
constexpr const char* kEstimator =
    "pass_k: mean over tasks with n >= k of C(c,k)/C(n,k) (all k repeats succeed); pass_at_k: mean over the same "
    "tasks of 1 - C(n-c,k)/C(n,k) (any of k, contrast only)";

struct Task {
    std::int64_t n = 0;
    std::int64_t c = 0;
};

struct Role {
    std::int64_t records = 0;
    std::int64_t proposals = 0;
    std::int64_t rejected = 0;
    std::map<std::pair<std::string, std::int64_t>, Task> tasks;  // (brief, seed)
};

// C(a,k)/C(n,k) for 0 <= a <= n, k <= n, as a product of ratios; 0 when a < k.
double binomRatio(std::int64_t a, std::int64_t n, std::int64_t k) {
    if (a < k) return 0.0;
    double r = 1.0;
    for (std::int64_t i = 0; i < k; ++i) r *= static_cast<double>(a - i) / static_cast<double>(n - i);
    return r;
}

// Six decimals, halves away from zero.
double sixDecimals(double x) { return std::trunc(x * 1e6 + (x < 0 ? -0.5 : 0.5)) / 1e6; }

[[noreturn]] void refuse(const std::string& code, std::size_t line, const std::string& why) {
    throw EvidenceError(kExitRefused, code, "line " + std::to_string(line) + ": " + why);
}

std::int64_t parseK(const std::string& text) {
    std::size_t used = 0;
    long long k = 0;
    try {
        k = std::stoll(text, &used);
    } catch (...) {
        used = 0;
    }
    if (used == 0 || used != text.size() || k < 1)
        throw EvidenceError(kExitUsage, "evidence.usage.argument", "role-passk --k needs an integer >= 1, got '" + text + "'");
    return k;
}

Outcome run(const Args& a) {
    const auto records = a.value("records");
    if (!records || records->empty())
        throw EvidenceError(kExitUsage, "evidence.usage.argument", "role-passk needs --records FILE");
    const auto kText = a.value("k");
    if (!kText) throw EvidenceError(kExitUsage, "evidence.usage.argument", "role-passk needs --k K");
    const std::int64_t k = parseK(*kText);

    std::ifstream in(fs::path{*records}, std::ios::binary);
    if (!in) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + *records);
    const std::string text{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};

    static const std::set<std::string> kKeys{"schema", "role", "brief", "seed", "repeat", "proposals", "rejected", "success"};
    std::map<std::string, Role> roles;
    std::set<std::tuple<std::string, std::string, std::int64_t, std::int64_t>> seen;
    std::int64_t total = 0;
    std::size_t lineNo = 0;
    std::size_t pos = 0;
    while (pos <= text.size()) {
        const std::size_t nl = text.find('\n', pos);
        std::string line = text.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos);
        pos = nl == std::string::npos ? text.size() + 1 : nl + 1;
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.find_first_not_of(" \t") == std::string::npos) continue;

        std::string err;
        const auto v = parseJson(line, &err);
        if (!v || !v->isObject()) refuse("role_passk.record_invalid", lineNo, v ? "not a JSON object" : "not JSON (" + err + ")");
        const mg::Json& r = *v;
        for (const auto& [key, val] : r.asObject()) {
            (void)val;
            if (!kKeys.count(key)) refuse("role_passk.record_invalid", lineNo, "unknown key " + key);
        }
        for (const auto& key : kKeys)
            if (!r.asObject().count(key)) refuse("role_passk.record_invalid", lineNo, "missing key " + key);
        if (!r["schema"].isString() || r["schema"].asString() != kRecordSchema)
            refuse("role_passk.record_invalid", lineNo, std::string("schema is not ") + kRecordSchema);
        for (const char* key : {"role", "brief"})
            if (!r[key].isString() || r[key].asString().empty())
                refuse("role_passk.record_invalid", lineNo, std::string(key) + " must be non-empty text");
        for (const char* key : {"seed", "repeat", "proposals", "rejected"})
            if (!r[key].isInt()) refuse("role_passk.record_invalid", lineNo, std::string(key) + " must be an integer");
        if (!r["success"].isBool()) refuse("role_passk.record_invalid", lineNo, "success must be true or false");

        const std::string role = r["role"].asString();
        const std::string brief = r["brief"].asString();
        const std::int64_t seed = r["seed"].asInt();
        const std::int64_t repeat = r["repeat"].asInt();
        const std::int64_t proposals = r["proposals"].asInt();
        const std::int64_t rejected = r["rejected"].asInt();
        if (proposals < 0 || rejected < 0) refuse("role_passk.count_invalid", lineNo, "negative count");
        if (rejected > proposals) refuse("role_passk.count_invalid", lineNo, "rejected exceeds proposals");
        if (!seen.emplace(role, brief, seed, repeat).second)
            refuse("role_passk.duplicate", lineNo, "duplicate (role, brief, seed, repeat) for role " + role);

        Role& ro = roles[role];
        ++ro.records;
        ro.proposals += proposals;
        ro.rejected += rejected;
        Task& t = ro.tasks[{brief, seed}];
        ++t.n;
        if (r["success"].asBool()) ++t.c;
        ++total;
    }

    mg::JsonArray rows;
    for (const auto& [name, ro] : roles) {
        std::int64_t included = 0;
        std::int64_t excluded = 0;
        double sumAll = 0.0;
        double sumAny = 0.0;
        for (const auto& [key, t] : ro.tasks) {
            (void)key;
            if (t.n < k) {
                ++excluded;
                continue;
            }
            ++included;
            sumAll += binomRatio(t.c, t.n, k);
            sumAny += 1.0 - binomRatio(t.n - t.c, t.n, k);
        }
        mg::Json row = mg::Json::object();
        row["role"] = name;
        row["records"] = ro.records;
        row["tasks"] = included;
        row["tasks_excluded"] = excluded;
        row["proposals"] = ro.proposals;
        row["rejected"] = ro.rejected;
        row["rejection_rate"] = ro.proposals > 0 ? mg::Json(sixDecimals(static_cast<double>(ro.rejected) / static_cast<double>(ro.proposals)))
                                                 : mg::Json(nullptr);
        row["pass_k"] = included > 0 ? mg::Json(sixDecimals(sumAll / static_cast<double>(included))) : mg::Json(nullptr);
        row["pass_at_k"] = included > 0 ? mg::Json(sixDecimals(sumAny / static_cast<double>(included))) : mg::Json(nullptr);
        rows.push_back(row);
    }

    mg::Json report = mg::Json::object();
    report["schema"] = kReportSchema;
    report["k"] = k;
    report["records"] = total;
    report["provider_calls"] = 0;
    report["estimator"] = kEstimator;
    report["roles"] = mg::Json(std::move(rows));

    if (const auto out = a.value("out"); out && !out->empty()) {
        std::ofstream o(fs::path{*out}, std::ios::binary | std::ios::trunc);
        o << dumps(report, Form::Pretty);
        if (!o) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + *out);
    }
    return Outcome::ok(report);
}

}  // namespace

Command rolePassKCommand() {
    Command c;
    c.name = "role-passk";
    c.summary = "per-role proposal rejection rate and pass^k (pass@k beside it) from run records (MG-1274; offline)";
    c.schema = kReportSchema;
    c.usage = "--records RECORDS.jsonl --k K [--out REPORT.json] [--json]";
    c.valueOptions = {"records", "k", "out"};
    c.run = run;
    return c;
}

}  // namespace mgevidence
