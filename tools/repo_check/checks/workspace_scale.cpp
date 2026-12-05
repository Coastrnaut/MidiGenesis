// workspace-scale (CTest perf.workspace_scale_checker, perf.workspace_scale_record; perf.workspace_scale_smoke calls it
// with --smoke): MG-546 workspace-scale reports (schema mg.workspace.scale.v1), ported from
// scripts/workspace_scale_check.py with the same rules, order and messages (MG-852, R6-276).
//   mg_repo_check workspace-scale REPORT [--record | --smoke]
//   mg_repo_check workspace-scale --selftest FIXTURE_DIR
//     --record  sizes 1000 and 5000, Release build
//     --smoke   any sizes (default)
// Checks: every plan indexed; per size counts follow the build formula, pruning identical, every version verified, WAL
// 0 bytes after the TRUNCATE fold (unless the fold reported busy), memory_ratio_ok consistent with memory_ratio <= 1.25.
// A size, lookup or plan entry that is not an object ends the check as the script's uncaught exception did (exit 1).
// Exit 0 valid ("workspace_scale_check: OK sizes=<n> plans=<m>"), 1 violations ("ERROR ..."), 2 unreadable.
#include "perf_report.h"

namespace mg::repo_check {
namespace {

using namespace perf;

constexpr const char* kSchema = "mg.workspace.scale.v1";
const std::vector<std::string> kMetaStr = {"cpu", "os", "compiler", "qt", "sqlite", "build_config", "timestamp_utc"};

// Python floor division for the count formulas.
long long floorDiv(long long a, long long b) {
    long long q = a / b;
    if ((a % b != 0) && ((a < 0) != (b < 0))) --q;
    return q;
}

std::vector<std::pair<std::string, long long>> expectedCounts(long long n) {
    return {{"revisions", n + 1},           {"sessions", floorDiv(n + 49, 50)}, {"tasks", n},
            {"candidates", n},              {"proposals", floorDiv(n, 10)},     {"decisions", floorDiv(n, 10)}};
}

std::vector<std::string> checkReport(const Value& data, bool record) {
    std::vector<std::string> errs;
    if (!data.isObj() || !py::eq(get(data, "schema"), S(kSchema))) return {std::string("schema must be ") + kSchema};
    const Value& meta = dictOrEmpty(get(data, "metadata"));
    for (const auto& k : kMetaStr)
        if (!nonEmptyStr(get(meta, k))) errs.push_back("metadata." + k + " missing");
    if (record && !py::eq(get(meta, "build_config"), S("Release"))) errs.push_back("a recorded report must come from a Release build");
    const Value& sizes = listOrEmpty(get(data, "sizes"));
    std::vector<Value> versions;
    for (const auto& s : sizes.items())
        if (s.isObj()) versions.push_back(get(s, "versions"));
    if (record && !py::eq(Value::array(versions), Value::array({I(1000), I(5000)})))
        errs.push_back("a recorded report needs sizes 1000 and 5000");
    if (sizes.items().empty()) errs.push_back("no sizes");
    for (const auto& s : sizes.items()) {
        const Value& nv = get(s, "versions");  // AttributeError on a non-object size, as in Python
        if (!isPyInt(nv) || nv.real() < 1) {
            errs.push_back("size without versions");
            continue;
        }
        const long long n = nv.integer();
        const std::string ns = py::str(nv);
        const Value& counts = dictOrEmpty(get(s, "counts"));
        for (const auto& [table, want] : expectedCounts(n))
            if (!py::eq(get(counts, table), I(want)))
                errs.push_back("size " + ns + ": " + table + " count " + py::str(get(counts, table)) + " != " + std::to_string(want));
        const Value& pr = dictOrEmpty(get(s, "pruning"));
        if (!isBoolValue(get(pr, "identical"), true)) errs.push_back("size " + ns + ": history changed across reopen, fold and maintenance");
        if (!py::eq(get(pr, "versions_verified"), I(n + 1)))
            errs.push_back("size " + ns + ": versions_verified " + py::str(get(pr, "versions_verified")) + " != " + std::to_string(n + 1));
        if (!isBoolValue(get(s, "fold_busy"), true) && !py::eq(get(s, "wal_after_truncate_bytes"), I(0)))
            errs.push_back("size " + ns + ": write-ahead log not empty after the TRUNCATE fold");
        if (!isPyInt(get(s, "peak_working_set_bytes")) || get(s, "peak_working_set_bytes").real() <= 0)
            errs.push_back("size " + ns + ": peak_working_set_bytes missing");
        for (const auto& lk : iterItems(getOr(s, "lookups", Value::array()))) {
            const Value &a = get(lk, "p50_ms"), &b = get(lk, "p95_ms"), &m = get(lk, "max_ms");
            if (!(isPyIntOrFloat(a) && isPyIntOrFloat(b) && isPyIntOrFloat(m)) ||
                !(0 <= a.real() && a.real() <= b.real() && b.real() <= m.real()))
                errs.push_back("size " + ns + ": lookup " + py::str(get(lk, "name")) + " needs 0 <= p50 <= p95 <= max");
        }
        if (!get(s, "wal_samples").truthy()) errs.push_back("size " + ns + ": no write-ahead log samples");
    }
    const Value& plans = listOrEmpty(get(data, "plans"));
    if (plans.items().empty()) errs.push_back("no query plans");
    for (const auto& p : plans.items()) {
        if (!isBoolValue(get(p, "indexed"), true))
            errs.push_back("plan " + py::str(get(p, "name")) + " is not indexed: " + py::str(get(p, "lines")));
        for (const auto& line : iterItems(getOr(p, "lines", Value::array())))
            if (py::str(line).find("TEMP B-TREE") != std::string::npos && !py::eq(get(p, "kind"), S("bounded")))
                errs.push_back("plan " + py::str(get(p, "name")) + " sorts through a temporary B-tree");
    }
    const Value& ratio = get(data, "memory_ratio");
    if (!isPyIntOrFloat(ratio)) {
        errs.push_back("memory_ratio missing");
    } else if (!isBoolValue(get(data, "memory_ratio_ok"), ratio.real() <= 1.25)) {
        errs.push_back("memory_ratio_ok disagrees with memory_ratio");
    }
    if (anyPersonal(data)) errs.push_back("report contains a personal path or e-mail address");
    return errs;
}

const ReportSpec& spec() {
    static const ReportSpec s{"workspace_scale_check", "--record", "record", false, &checkReport,
                              {{"workspace_scale_valid.json", true, true},
                               {"workspace_scale_scan.json", false, false},
                               {"workspace_scale_pruned.json", false, false},
                               {"workspace_scale_wal.json", false, false},
                               {"workspace_scale_ratio.json", false, false}},
                              [](const std::vector<Value>& r) {
                                  return "workspace_scale_check: OK sizes=" + lenOf(r.front(), "sizes") +
                                         " plans=" + lenOf(r.front(), "plans");
                              },
                              nullptr, 0};
    return s;
}

int run(const Context& ctx) { return runReport(spec(), ctx); }

void selfTest(Cases& c, const Context& ctx) {
    reportSelfTest(c, ctx, spec(), "workspace_scale_valid.json",
                   {{"memory-ratio-over-1.25-labelled-ok",
                     [](Value& v) {
                         v.set("memory_ratio", F(1.6));
                         v.set("memory_ratio_ok", B(true));
                     },
                     false, "memory_ratio_ok disagrees with memory_ratio"},
                    {"wal-not-folded", [](Value& v) { v["sizes"].at(0).set("wal_after_truncate_bytes", I(4096)); }, false,
                     "write-ahead log not empty"},
                    {"lookup-p95-above-max",
                     [](Value& v) {
                         Value& lk = v["sizes"].at(0)["lookups"].at(0);
                         lk.set("p95_ms", F(lk["max_ms"].real() + 1.0));
                     },
                     false, "needs 0 <= p50 <= p95 <= max"},
                    {"record-one-size", [](Value& v) { v["sizes"].items().resize(1); }, true,
                     "a recorded report needs sizes 1000 and 5000"},
                    {"temp-btree-sort",
                     [](Value& v) {
                         Value& p = v["plans"].at(0);
                         p.set("kind", S("unbounded"));
                         p["lines"].push(S("USE TEMP B-TREE FOR ORDER BY"));
                     },
                     false, "sorts through a temporary B-tree"}});
}

}  // namespace

MG_REPO_CHECK(workspace_scale, "workspace-scale", "MG-546 workspace-scale reports (schema mg.workspace.scale.v1)", run,
              selfTest);

}  // namespace mg::repo_check
