// memory-budget (CTest perf.memory_budget_checker, perf.memory_budget_record; perf.memory_budget_smoke calls it with
// --smoke): MG-548 memory budget reports (schema mg.memory.budget.v1), ported from scripts/memory_budget_check.py with
// the same rules, order and messages (MG-852, R6-276).
//   mg_repo_check memory-budget REPORT [--record | --smoke]
//   mg_repo_check memory-budget --selftest FIXTURE_DIR
//     --record  song160, notes100k, notes1m, Release build, >= 40 stored versions; workspace memory retained over the
//               second half (floor to floor) below a tenth of one song copy per version, and estimate factor within
//               0.5..2 for the 100k and 1M cases (SC-002, SC-004)
//     --smoke   any subset of cases (default)
// Exit 0 valid ("memory_budget_check: OK rows=<n>"), 1 violations (one "ERROR ..." line each), 2 unreadable.
#include <map>
#include <set>

#include "perf_report.h"

namespace mg::repo_check {
namespace {

using namespace perf;

constexpr const char* kSchema = "mg.memory.budget.v1";
const std::vector<std::string> kCases = {"song160", "notes100k", "notes1m"};
const std::vector<std::string> kKinds = {"song_copy", "scene", "workspace_versions", "legacy_history_uncapped",
                                         "legacy_history_capped"};
const std::vector<std::string> kMetaStr = {"cpu", "os", "compiler", "qt", "build_config", "timestamp_utc"};

// _slope(ys): least-squares slope over x = 0..n-1 with exact integer sums, one true division (Python int / int).
double slope(const std::vector<long long>& ys) {
    const long long n = static_cast<long long>(ys.size());
    if (n < 2) return 0.0;
    long long sx = 0, sy = 0, sxx = 0, sxy = 0;
    for (long long i = 0; i < n; ++i) {
        sx += i;
        sy += ys[static_cast<std::size_t>(i)];
        sxx += i * i;
        sxy += i * ys[static_cast<std::size_t>(i)];
    }
    return static_cast<double>(n * sxy - sx * sy) / static_cast<double>(n * sxx - sx * sx);
}

bool allStrictInts(const Value& list) {
    return std::all_of(list.items().begin(), list.items().end(), [](const Value& x) { return isStrictInt(x); });
}

std::vector<long long> ints(const Value& list) {
    std::vector<long long> out;
    for (const auto& x : list.items()) out.push_back(x.integer());
    return out;
}

std::vector<std::string> checkReport(const Value& data, bool record) {
    std::vector<std::string> errs;
    if (!data.isObj() || !py::eq(get(data, "schema"), S(kSchema))) return {std::string("schema must be ") + kSchema};
    const Value& meta = dictOrEmpty(get(data, "metadata"));
    for (const auto& k : kMetaStr)
        if (!nonEmptyStr(get(meta, k))) errs.push_back("metadata." + k + " missing");
    if (!get(meta, "loaded_host").isBool()) errs.push_back("metadata.loaded_host must be a boolean");
    if (record && !py::eq(get(meta, "build_config"), S("Release"))) errs.push_back("a recorded report must come from a Release build");
    std::vector<Value> rows;
    if (get(data, "rows").isArr())
        for (const auto& r : data["rows"].items())
            if (r.isObj()) rows.push_back(r);
    std::vector<std::pair<Value, Value>> keys;
    for (const auto& r : rows) keys.emplace_back(get(r, "case"), get(r, "kind"));
    const auto count = [&](const std::string& c, const std::string& k) {
        return std::count_if(keys.begin(), keys.end(), [&](const auto& x) { return py::eq(x.first, S(c)) && py::eq(x.second, S(k)); });
    };
    std::vector<std::string> cases;
    if (record) {
        cases = kCases;
    } else {
        std::set<std::string> seen;
        for (const auto& k : keys)
            if (inStrs(k.first, kCases)) seen.insert(k.first.str());
        cases.assign(seen.begin(), seen.end());
    }
    if (cases.empty()) errs.push_back("no rows");
    for (const auto& c : cases)
        for (const auto& k : kKinds)
            if (count(c, k) != 1) errs.push_back("row " + c + "/" + k + " must appear exactly once");
    if (std::find(cases.begin(), cases.end(), "song160") != cases.end() && count("song160", "render_audio") != 1)
        errs.push_back("row song160/render_audio must appear exactly once");
    // {r.get("case"): r for r in rows if r.get("kind") == "song_copy"}: keys compared with Python ==, last one wins.
    std::vector<std::pair<Value, const Value*>> copy;
    for (const auto& r : rows)
        if (py::eq(get(r, "kind"), S("song_copy"))) {
            const Value cs = get(r, "case");
            auto it = std::find_if(copy.begin(), copy.end(), [&](const auto& e) { return py::eq(e.first, cs); });
            if (it != copy.end()) it->second = &r;
            else copy.emplace_back(cs, &r);
        }
    const auto copyOf = [&](const Value& cs) -> const Value* {
        auto it = std::find_if(copy.begin(), copy.end(), [&](const auto& e) { return py::eq(e.first, cs); });
        return it == copy.end() ? nullptr : it->second;
    };
    std::vector<std::string> kindsAll = kKinds;
    kindsAll.push_back("render_audio");
    for (const auto& r : rows) {
        const std::string name = py::str(get(r, "case")) + "/" + py::str(get(r, "kind"));
        const Value& kind = get(r, "kind");
        if (!inStrs(get(r, "case"), kCases) || !inStrs(kind, kindsAll)) {
            errs.push_back("unknown row " + name);
            continue;
        }
        const std::string k = kind.str();
        if (k == "song_copy") {
            static const char* const kPositive[] = {"notes", "estimate_bytes", "measured_bytes"};
            const bool pos = std::all_of(std::begin(kPositive), std::end(kPositive), [&](const char* x) {
                return isStrictInt(get(r, x)) && get(r, x).integer() > 0;
            });
            if (!pos) {
                errs.push_back(name + ": notes, estimate_bytes and measured_bytes must be positive integers");
            } else {
                const double ratio = py::round(static_cast<double>(r["measured_bytes"].integer()) /
                                                   static_cast<double>(r["estimate_bytes"].integer()),
                                               4);
                if (!isNum(get(r, "factor")) || std::fabs(r["factor"].real() - ratio) > 1e-3) {
                    errs.push_back(name + ": factor must be measured / estimate");
                } else if (record && !py::eq(r["case"], S("song160")) &&
                           !(0.5 <= r["factor"].real() && r["factor"].real() <= 2.0)) {
                    errs.push_back(name + ": estimate not within a factor of 2 of the measured copy (" + py::str(r["factor"]) + ")");
                }
            }
        } else if (k == "scene") {
            if (!isStrictInt(get(r, "measured_bytes"))) errs.push_back(name + ": measured_bytes must be an integer");
        } else if (k == "workspace_versions") {
            const Value& pbV = get(r, "private_bytes");
            const Value& v = get(r, "versions");
            if (!isStrictInt(v) || v.integer() < 12 || !pbV.isArr() || !py::eq(I(static_cast<long long>(pbV.size())), v) ||
                !allStrictInts(pbV)) {
                errs.push_back(name + ": versions >= 12 and one private_bytes value per version");
                continue;
            }
            if (record && v.integer() < 40) errs.push_back(name + ": a recorded report needs at least 40 stored versions");
            const std::vector<long long> pb = ints(pbV);
            const std::size_t half = pb.size() / 2;
            const double sl = slope(std::vector<long long>(pb.begin() + static_cast<std::ptrdiff_t>(half), pb.end()));
            const Value& slv = get(r, "slope_bytes_per_version");
            if (!isNum(slv) || std::fabs(slv.real() - sl) > std::max(1.0, std::fabs(sl) * 1e-6))
                errs.push_back(name + ": slope_bytes_per_version must be the least-squares slope of the second half (" +
                               py::fixed(sl, 1) + ")");
            const Value& cb = get(r, "copy_bytes");
            const long long retained = *std::min_element(pb.begin() + static_cast<std::ptrdiff_t>(half), pb.end()) -
                                       *std::min_element(pb.begin(), pb.begin() + static_cast<std::ptrdiff_t>(half));
            const double limit = static_cast<double>(static_cast<long long>(pb.size() - half) *
                                                     (isStrictInt(cb) ? cb.integer() : 0)) /
                                 10.0;
            const Value* cp = copyOf(get(r, "case"));
            if (!isStrictInt(cb) || (cp && !py::eq(cb, get(*cp, "measured_bytes")))) {
                errs.push_back(name + ": copy_bytes must equal the song_copy measured_bytes");
            } else if (!py::eq(get(r, "retained_growth_bytes"), I(retained))) {
                errs.push_back(name + ": retained_growth_bytes must be min(second half) - min(first half) (" +
                               std::to_string(retained) + ")");
            } else if (!py::eq(get(r, "peak_growth_bytes"), I(*std::max_element(pb.begin(), pb.end()) - pb.front()))) {
                errs.push_back(name + ": peak_growth_bytes must be max - first private_bytes");
            } else if (!isBoolValue(get(r, "retained_ok"), static_cast<double>(retained) < limit)) {
                errs.push_back(name + ": retained_ok disagrees with retained growth and the limit");
            } else if (record && !r["retained_ok"].boolean()) {
                errs.push_back(name + ": memory is retained per version (" + std::to_string(retained) + " B over the second half)");
            }
        } else if (k == "legacy_history_uncapped" || k == "legacy_history_capped") {
            const Value& pbV = get(r, "private_bytes");
            const Value& e = get(r, "edits");
            if (!isStrictInt(e) || e.integer() < 5 || !pbV.isArr() || !py::eq(I(static_cast<long long>(pbV.size())), e) ||
                !allStrictInts(pbV)) {
                errs.push_back(name + ": edits >= 5 and one private_bytes value per edit");
                continue;
            }
            const std::vector<long long> pb = ints(pbV);
            if (!isStrictInt(get(r, "history_bytes")) || !py::eq(get(r, "growth_bytes"), I(pb.back() - pb.front())))
                errs.push_back(name + ": history_bytes integer and growth_bytes = last - first private_bytes");
            if (k == "legacy_history_capped") {
                if (!(isStrictInt(get(r, "cap_bytes")) && isStrictInt(get(r, "history_bytes_max")) &&
                      isStrictInt(get(r, "cap_violations")))) {
                    errs.push_back(name + ": cap_bytes, history_bytes_max and cap_violations required");
                } else if (r["cap_violations"].integer() != 0 || r["history_bytes_max"].integer() > r["cap_bytes"].integer()) {
                    errs.push_back(name + ": the history exceeded its cap");
                }
            }
        } else {  // render_audio
            if (!(isNum(get(r, "seconds")) && isNum(get(r, "bytes_per_minute"))) ||
                !(isStrictInt(get(r, "buffer_bytes")) && isStrictInt(get(r, "cache_cap_bytes")) &&
                  isStrictInt(get(r, "cache_refused")))) {
                errs.push_back(name + ": seconds, buffer_bytes, bytes_per_minute, cache_cap_bytes, cache_refused required");
            } else if (r["buffer_bytes"].integer() > r["cache_cap_bytes"].integer() && r["cache_refused"].integer() < 1) {
                errs.push_back(name + ": a render larger than the cache cap must be refused");
            }
        }
    }
    if (anyPersonal(data)) errs.push_back("report contains a personal path or e-mail address");
    return errs;
}

const ReportSpec& spec() {
    static const ReportSpec s{"memory_budget_check", "--record", "record", false, &checkReport,
                              {{"memory_budget_valid.json", true, true},
                               {"memory_budget_cap_violated.json", false, false},
                               {"memory_budget_bad_slope.json", false, false},
                               {"memory_budget_missing_row.json", false, false}},
                              [](const std::vector<Value>& r) { return "memory_budget_check: OK rows=" + lenOf(r.front(), "rows"); },
                              nullptr, 0};
    return s;
}

int run(const Context& ctx) { return runReport(spec(), ctx); }

Value& row(Value& v, const char* c, const char* k) {
    for (auto& r : v["rows"].items())
        if (py::eq(get(r, "case"), S(c)) && py::eq(get(r, "kind"), S(k))) return r;
    py::raise(py::ErrorKind::Key, std::string(c) + "/" + k);
}

// A full song copy retained per stored version, every derived field consistent, so only the budget rule refuses it.
void retainEveryVersion(Value& r) {
    const long long cb = r["copy_bytes"].integer();
    const long long n = r["versions"].integer();
    const long long base = r["private_bytes"].at(0).integer();
    std::vector<Value> pb;
    std::vector<long long> raw;
    for (long long i = 0; i < n; ++i) {
        pb.push_back(I(base + i * cb));
        raw.push_back(base + i * cb);
    }
    const std::size_t half = raw.size() / 2;
    r.set("private_bytes", Value::array(pb));
    r.set("slope_bytes_per_version", F(slope(std::vector<long long>(raw.begin() + static_cast<std::ptrdiff_t>(half), raw.end()))));
    r.set("retained_growth_bytes", I(raw[half] - raw[0]));
    r.set("peak_growth_bytes", I(raw.back() - raw.front()));
    r.set("retained_ok", B(false));
}

void selfTest(Cases& c, const Context& ctx) {
    reportSelfTest(c, ctx, spec(), "memory_budget_valid.json",
                   {{"retained-per-version-record", [](Value& v) { retainEveryVersion(row(v, "notes100k", "workspace_versions")); },
                     true, "memory is retained per version"},
                    {"retained-labelled-ok",
                     [](Value& v) {
                         Value& r = row(v, "song160", "workspace_versions");
                         retainEveryVersion(r);
                         r.set("retained_ok", B(true));
                     },
                     false, "retained_ok disagrees"},
                    {"history-over-cap",
                     [](Value& v) {
                         Value& r = row(v, "song160", "legacy_history_capped");
                         r.set("history_bytes_max", I(r["cap_bytes"].integer() + 1));
                     },
                     false, "the history exceeded its cap"},
                    {"estimate-off-by-3x",
                     [](Value& v) {
                         Value& r = row(v, "notes1m", "song_copy");
                         const long long m = r["estimate_bytes"].integer() * 3;
                         r.set("measured_bytes", I(m));
                         r.set("factor", F(3.0));
                         for (auto& w : v["rows"].items())
                             if (py::eq(get(w, "case"), S("notes1m")) && py::eq(get(w, "kind"), S("workspace_versions")))
                                 w.set("copy_bytes", I(m));
                     },
                     true, "estimate not within a factor of 2"},
                    {"audio-cache-not-refused",
                     [](Value& v) {
                         Value& r = row(v, "song160", "render_audio");
                         r.set("buffer_bytes", I(r["cache_cap_bytes"].integer() + 1));
                         r.set("cache_refused", I(0));
                     },
                     false, "must be refused"}});
}

}  // namespace

MG_REPO_CHECK(memory_budget, "memory-budget", "MG-548 memory budget reports (schema mg.memory.budget.v1)", run, selfTest);

}  // namespace mg::repo_check
