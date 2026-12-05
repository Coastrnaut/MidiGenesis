// interaction-latency (CTest perf.interaction_latency_checker, perf.interaction_latency_record,
// perf.interaction_latency_fix_record; perf.interaction_latency_smoke calls it with --smoke): MG-545 interaction-latency
// reports (schema mg.interaction.latency.v1, and v2 of the MG-547 drag-release fix), ported from
// scripts/interaction_latency_check.py with the same rules, order and messages (MG-852, R6-276).
//   mg_repo_check interaction-latency REPORT [--record | --smoke]
//   mg_repo_check interaction-latency --selftest FIXTURE_DIR
//     --record  3 cases x 5 interactions (v2: 6), 3 runs, Release build
//     --smoke   any subset of cases (default)
// v2 adds store_ui_block (the longest UI-thread stretch between the release and the durable commit; the 100 ms target
// applies) and metadata autosave_debounce_ms / store_off_ui_thread.
// Exit 0 valid ("interaction_latency_check: OK rows=<n>"), 1 violations (one "ERROR ..." line each), 2 unreadable.
#include <set>

#include "perf_report.h"

namespace mg::repo_check {
namespace {

using namespace perf;

constexpr const char* kSchema = "mg.interaction.latency.v1";
constexpr const char* kSchemaV2 = "mg.interaction.latency.v2";
const std::vector<std::string> kCases = {"song160", "notes100k", "notes1m"};
const std::vector<std::string> kInteractions = {"hit_test_core", "click_select", "drag_preview", "commit", "durable_flush"};
const std::vector<std::string> kInteractionsV2 = {"hit_test_core", "click_select", "drag_preview",
                                                  "commit",        "durable_flush", "store_ui_block"};
const std::vector<std::string> kTargeted = {"click_select", "drag_preview", "commit", "store_ui_block"};
constexpr double kTargetMs = 100.0;
const std::vector<std::string> kMetaStr = {"cpu", "os", "compiler", "qt", "build_config", "platform", "timestamp_utc"};

std::vector<std::string> checkReport(const Value& data, bool record) {
    std::vector<std::string> errs;
    if (!data.isObj() || !inStrs(get(data, "schema"), {kSchema, kSchemaV2}))
        return {std::string("schema must be ") + kSchema + " or " + kSchemaV2};
    const bool v2 = data["schema"].str() == kSchemaV2;
    const auto& interactions = v2 ? kInteractionsV2 : kInteractions;
    const Value& meta = dictOrEmpty(get(data, "metadata"));
    if (v2) {
        const Value& d = get(meta, "autosave_debounce_ms");
        if (!d.isInt() || !(0 <= d.integer() && d.integer() <= 2000)) errs.push_back("metadata.autosave_debounce_ms must be 0..2000");
        if (!get(meta, "store_off_ui_thread").isBool()) errs.push_back("metadata.store_off_ui_thread must be a boolean");
    }
    for (const auto& k : kMetaStr)
        if (!nonEmptyStr(get(meta, k))) errs.push_back("metadata." + k + " missing");
    const Value& runsV = get(meta, "runs");
    std::optional<Value> runs = runsV;
    if (!isPyInt(runsV) || runsV.real() < 1) {
        errs.push_back("metadata.runs must be >= 1");
        runs.reset();
    }
    if (!get(meta, "loaded_host").isBool()) errs.push_back("metadata.loaded_host must be a boolean");
    if (!py::eq(get(data, "target_ms"), F(kTargetMs))) errs.push_back("target_ms must be 100");
    if (record) {
        if (!runs || !py::eq(*runs, I(3))) errs.push_back("a recorded report needs 3 runs");
        if (!py::eq(get(meta, "build_config"), S("Release"))) errs.push_back("a recorded report must come from a Release build");
    }
    const Value& rows = listOrEmpty(get(data, "rows"));
    std::vector<std::pair<Value, Value>> keys;
    for (const auto& r : rows.items())
        if (r.isObj()) keys.emplace_back(get(r, "case"), get(r, "interaction"));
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
        for (const auto& i : interactions) {
            const auto n = std::count_if(keys.begin(), keys.end(),
                                         [&](const auto& k) { return py::eq(k.first, S(c)) && py::eq(k.second, S(i)); });
            if (n != 1) errs.push_back("row " + c + "/" + i + " must appear exactly once (found " + std::to_string(n) + ")");
        }
    for (const auto& r : rows.items()) {
        if (!r.isObj()) {
            errs.push_back("row is not an object");
            continue;
        }
        const std::string name = py::str(get(r, "case")) + "/" + py::str(get(r, "interaction"));
        if (!inStrs(get(r, "case"), kCases) || !inStrs(get(r, "interaction"), interactions)) {
            errs.push_back("unknown row " + name);
            continue;
        }
        const Value& samples = get(r, "samples");
        if (!isPyInt(samples) || samples.real() < 1) errs.push_back(name + ": samples must be >= 1");
        const Value& rr = get(r, "runs");
        if (!rr.isArr() || (runs && !py::eq(I(static_cast<long long>(rr.size())), *runs))) {
            errs.push_back(name + ": needs exactly " + (runs ? py::str(*runs) : std::string("None")) + " runs");
            continue;
        }
        std::vector<Value> p95s;
        for (std::size_t k = 0; k < rr.items().size(); ++k) {
            const Value& run = rr.items()[k];
            bool ok = false;
            if (run.isObj()) {
                const Value &a = get(run, "p50_ms"), &b = get(run, "p95_ms"), &m = get(run, "max_ms");
                ok = isNum(a) && isNum(b) && isNum(m) && 0 <= a.real() && a.real() <= b.real() && b.real() <= m.real();
                if (ok) p95s.push_back(b);
            }
            if (!ok) errs.push_back(name + ": run " + std::to_string(k + 1) + " needs 0 <= p50 <= p95 <= max");
        }
        const bool applies = inStrs(get(r, "interaction"), kTargeted);
        if (!isBoolValue(get(r, "target_applies"), applies))
            errs.push_back(name + ": target_applies must be " + pyBool(applies));
        if (!p95s.empty() && p95s.size() == rr.items().size()) {
            std::vector<Value> sorted = p95s;
            std::stable_sort(sorted.begin(), sorted.end(), [](const Value& x, const Value& y) { return x.real() < y.real(); });
            const Value med = sorted[(sorted.size() - 1) / 2];
            const double mx = sorted.back().real(), mn = sorted.front().real();
            const Value& pm = get(r, "p95_median_ms");
            if (!isNum(pm) || std::fabs(pm.real() - med.real()) > 1e-6)
                errs.push_back(name + ": p95_median_ms must be the median of the run p95 values (" + py::str(med) + ")");
            const Value& ps = get(r, "p95_spread_ms");
            if (!isNum(ps) || std::fabs(ps.real() - (mx - mn)) > 1e-6)
                errs.push_back(name + ": p95_spread_ms must be max - min of the run p95 values");
            if (applies) {
                if (!isBoolValue(get(r, "meets_100"), med.real() <= kTargetMs))
                    errs.push_back(name + ": meets_100 disagrees with p95 " + py::str(med));
            } else if (r.contains("meets_100")) {
                errs.push_back(name + ": the 100 ms input target does not apply to this row");
            }
        }
        if (isPyInt(samples) && runs) {
            const long long want = samples.integer() * runs->integer();
            if (!py::eq(get(r, "effects_verified"), I(want)))
                errs.push_back(name + ": effects_verified must equal samples x runs (" + std::to_string(want) + ")");
        }
    }
    if (anyPersonal(data)) errs.push_back("report contains a personal path or e-mail address");
    return errs;
}

const ReportSpec& spec() {
    static const ReportSpec s{
        "interaction_latency_check", "--record", "record", false, &checkReport,
        {{"interaction_latency_valid.json", true, true},
         {"interaction_latency_missing_row.json", false, false},
         {"interaction_latency_bad_label.json", false, false},
         {"interaction_latency_label_on_core.json", false, false},
         {"interaction_latency_unverified.json", false, false},
         // MG-547 (schema v2, from the recorded drag-release fix report)
         {"interaction_latency_v2_valid.json", true, true},
         {"interaction_latency_v2_missing_store_row.json", false, false},
         {"interaction_latency_v2_bad_store_label.json", false, false},
         {"interaction_latency_v2_no_store_mode.json", false, false}},
        [](const std::vector<Value>& r) { return "interaction_latency_check: OK rows=" + lenOf(r.front(), "rows"); },
        nullptr, 0};
    return s;
}

int run(const Context& ctx) { return runReport(spec(), ctx); }

Value& row(Value& v, const char* c, const char* i) {
    for (auto& r : v["rows"].items())
        if (py::eq(get(r, "case"), S(c)) && py::eq(get(r, "interaction"), S(i))) return r;
    py::raise(py::ErrorKind::Key, std::string(c) + "/" + i);
}

void overBudget(Value& r, double ms) {
    for (auto& run : r["runs"].items()) {
        run.set("p95_ms", F(ms));
        run.set("max_ms", F(ms + 5.0));
    }
    r.set("p95_median_ms", F(ms));
    r.set("p95_spread_ms", F(0.0));
}

void selfTest(Cases& c, const Context& ctx) {
    reportSelfTest(c, ctx, spec(), "interaction_latency_valid.json",
                   {{"click-over-100-labelled-met",
                     [](Value& v) {
                         Value& r = row(v, "song160", "click_select");
                         overBudget(r, 150.0);
                         r.set("meets_100", B(true));
                     },
                     false, "meets_100 disagrees with p95 150.0"},
                    {"commit-over-100-labelled-met",
                     [](Value& v) {
                         Value& r = row(v, "notes1m", "commit");
                         overBudget(r, 250.0);
                         r.set("meets_100", B(true));
                     },
                     true, "meets_100 disagrees with p95 250.0"},
                    {"target-relaxed", [](Value& v) { v.set("target_ms", F(200.0)); }, false, "target_ms must be 100"},
                    {"target-dropped-on-drag", [](Value& v) { row(v, "song160", "drag_preview").set("target_applies", B(false)); },
                     false, "target_applies must be True"},
                    {"record-debug", [](Value& v) { v["metadata"].set("build_config", S("Debug")); }, true,
                     "must come from a Release build"}});
}

}  // namespace

MG_REPO_CHECK(interaction_latency, "interaction-latency",
              "MG-545/547 interaction-latency reports (schemas mg.interaction.latency.v1 and v2)", run, selfTest);

}  // namespace mg::repo_check
