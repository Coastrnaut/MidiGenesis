// frame-budget (CTest perf.frame_budget_checker, perf.frame_budget_record; perf.frame_budget_smoke calls it with
// --smoke): MG-544 frame-budget reports (schema mg.frame.budget.v1), ported from scripts/frame_budget_check.py with the
// same rules, order and messages (MG-852, R6-276).
//   mg_repo_check frame-budget REPORT [--record | --smoke]
//   mg_repo_check frame-budget --selftest FIXTURE_DIR
//     --record  all 3 cases x 3 gestures x 2 paths, 3 runs, >= 120 frames per run (notes1m >= 24), Release build
//     --smoke   any subset of cases (default)
// Exit 0 valid ("frame_budget_check: OK rows=<n>"), 1 violations (one "ERROR ..." line each), 2 unreadable.
#include <set>

#include "perf_report.h"

namespace mg::repo_check {
namespace {

using namespace perf;

const std::vector<std::string> kCases = {"song160", "notes100k", "notes1m"};
const std::vector<std::string> kGestures = {"scroll", "zoom", "overlay"};
const std::vector<std::string> kPaths = {"raster", "accelerated"};
const std::vector<std::string> kMetaStr = {"cpu", "os", "compiler", "qt", "build_config", "platform", "timestamp_utc"};
constexpr const char* kSchema = "mg.frame.budget.v1";

std::vector<std::string> checkReport(const Value& data, bool record) {
    std::vector<std::string> errs;
    if (!data.isObj() || !py::eq(get(data, "schema"), S(kSchema))) return {std::string("schema must be ") + kSchema};
    const Value& meta = dictOrEmpty(get(data, "metadata"));
    for (const auto& k : kMetaStr)
        if (!nonEmptyStr(get(meta, k))) errs.push_back("metadata." + k + " missing");
    const Value& runsV = get(meta, "runs");
    const Value& framesV = get(meta, "frames");
    std::optional<Value> runs = runsV;  // None after a refusal
    if (!isPyInt(runsV) || runsV.real() < 1) {
        errs.push_back("metadata.runs must be >= 1");
        runs.reset();
    }
    if (!isPyInt(framesV) || framesV.real() < 1) errs.push_back("metadata.frames must be >= 1");
    for (const char* k : {"software_gl", "remote_session", "loaded_host"})
        if (!get(meta, k).isBool()) errs.push_back(std::string("metadata.") + k + " must be a boolean");
    if (!py::eq(get(data, "targets_ms"), Value::array({F(16.7), F(33.0)}))) errs.push_back("targets_ms must be [16.7, 33.0]");
    if (record) {
        if (!runs || !py::eq(*runs, I(3))) errs.push_back("a recorded report needs 3 runs");
        if (!py::eq(get(meta, "build_config"), S("Release"))) errs.push_back("a recorded report must come from a Release build");
    }
    const Value& rows = listOrEmpty(get(data, "rows"));
    struct Key {
        Value c, g, p;
    };
    std::vector<Key> keys;
    for (const auto& r : rows.items())
        if (r.isObj()) keys.push_back({get(r, "case"), get(r, "gesture"), get(r, "path")});
    std::vector<std::string> cases;
    if (record) {
        cases = kCases;
    } else {
        std::set<std::string> seen;
        for (const auto& k : keys)
            if (inStrs(k.c, kCases)) seen.insert(k.c.str());
        cases.assign(seen.begin(), seen.end());  // sorted
    }
    if (cases.empty()) errs.push_back("no rows");
    for (const auto& c : cases)
        for (const auto& g : kGestures)
            for (const auto& p : kPaths) {
                const auto n = std::count_if(keys.begin(), keys.end(), [&](const Key& k) {
                    return py::eq(k.c, S(c)) && py::eq(k.g, S(g)) && py::eq(k.p, S(p));
                });
                if (n != 1)
                    errs.push_back("row " + c + "/" + g + "/" + p + " must appear exactly once (found " + std::to_string(n) + ")");
            }
    for (const auto& r : rows.items()) {
        if (!r.isObj()) {
            errs.push_back("row is not an object");
            continue;
        }
        const std::string name = py::str(get(r, "case")) + "/" + py::str(get(r, "gesture")) + "/" + py::str(get(r, "path"));
        if (!inStrs(get(r, "case"), kCases) || !inStrs(get(r, "gesture"), kGestures) || !inStrs(get(r, "path"), kPaths)) {
            errs.push_back("unknown row " + name);
            continue;
        }
        const bool notes1m = py::eq(get(r, "case"), S("notes1m"));
        const Value& rf = get(r, "frames");
        if (!isPyInt(rf) || rf.real() < 1) {
            errs.push_back(name + ": frames must be >= 1");
        } else if (record && rf.real() < (notes1m ? 24 : 120)) {
            errs.push_back(name + ": a recorded report needs >= " + (notes1m ? "24" : "120") + " frames per run");
        }
        const Value& status = get(r, "status");
        if (py::eq(status, S("not_available"))) {
            if (!py::eq(get(r, "path"), S("accelerated"))) errs.push_back(name + ": only the accelerated path may be not_available");
            if (get(r, "runs").truthy() || r.contains("meets_16_7") || r.contains("meets_33"))
                errs.push_back(name + ": a not_available row carries no runs or labels");
            continue;
        }
        if (!py::eq(status, S("measured"))) {
            errs.push_back(name + ": status must be measured or not_available");
            continue;
        }
        if (py::eq(get(r, "path"), S("accelerated")) && py::strip(py::str(getOr(meta, "gl_renderer", S("")))).empty())
            errs.push_back(name + ": measured accelerated row without gl_renderer");
        const Value& rr = get(r, "runs");
        if (!rr.isArr() || (runs && !py::eq(I(static_cast<long long>(rr.size())), *runs))) {
            errs.push_back(name + ": needs exactly " + (runs ? py::str(*runs) : std::string("None")) + " runs");
            continue;
        }
        std::vector<Value> p95s;
        for (std::size_t i = 0; i < rr.items().size(); ++i) {
            const Value& run = rr.items()[i];
            bool ok = false;
            if (run.isObj()) {
                const Value &a = get(run, "p50_ms"), &b = get(run, "p95_ms"), &m = get(run, "max_ms");
                ok = isNum(a) && isNum(b) && isNum(m) && 0 <= a.real() && a.real() <= b.real() && b.real() <= m.real();
                if (ok) p95s.push_back(b);
            }
            if (!ok) errs.push_back(name + ": run " + std::to_string(i + 1) + " needs 0 <= p50 <= p95 <= max");
        }
        if (p95s.size() == rr.items().size() && !p95s.empty()) {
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
            if (!isBoolValue(get(r, "meets_16_7"), med.real() <= 16.7))
                errs.push_back(name + ": meets_16_7 disagrees with p95 " + py::str(med));
            if (!isBoolValue(get(r, "meets_33"), med.real() <= 33.0))
                errs.push_back(name + ": meets_33 disagrees with p95 " + py::str(med));
        }
        if (py::eq(get(r, "gesture"), S("overlay")) &&
            !(isPyInt(get(r, "overlay_batches")) && get(r, "overlay_batches").real() > 0))
            errs.push_back(name + ": overlay frames must contain overlay drawing commands");
    }
    if (anyPersonal(data)) errs.push_back("report contains a personal path or e-mail address");
    return errs;
}

const ReportSpec& spec() {
    static const ReportSpec s{"frame_budget_check", "--record", "record", false, &checkReport,
                              {{"frame_budget_valid.json", true, true},
                               {"frame_budget_missing_row.json", false, false},
                               {"frame_budget_bad_label.json", false, false},
                               {"frame_budget_bad_runs.json", false, false},
                               {"frame_budget_no_overlay.json", false, false}},
                              [](const std::vector<Value>& r) { return "frame_budget_check: OK rows=" + lenOf(r.front(), "rows"); },
                              nullptr, 0};
    return s;
}

int run(const Context& ctx) { return runReport(spec(), ctx); }

// The first measured raster row of a case and gesture.
Value& row(Value& v, const char* c, const char* g) {
    for (auto& r : v["rows"].items())
        if (py::eq(get(r, "case"), S(c)) && py::eq(get(r, "gesture"), S(g)) && py::eq(get(r, "path"), S("raster"))) return r;
    py::raise(py::ErrorKind::Key, std::string(c) + "/" + g);
}

// Over budget: every run p95 at ms, statistics consistent, the label still claiming the target.
void overBudget(Value& r, double ms) {
    for (auto& run : r["runs"].items()) {
        run.set("p95_ms", F(ms));
        run.set("max_ms", F(ms + 1.0));
    }
    r.set("p95_median_ms", F(ms));
    r.set("p95_spread_ms", F(0.0));
}

void selfTest(Cases& c, const Context& ctx) {
    reportSelfTest(c, ctx, spec(), "frame_budget_valid.json",
                   {{"over-16.7-labelled-met", [](Value& v) { overBudget(row(v, "song160", "scroll"), 20.0); }, false,
                     "meets_16_7 disagrees with p95 20.0"},
                    {"over-33-labelled-met", [](Value& v) { overBudget(row(v, "notes100k", "zoom"), 40.0); }, true,
                     "meets_33 disagrees with p95 40.0"},
                    {"record-two-runs", [](Value& v) { v["metadata"].set("runs", I(2)); }, true, "a recorded report needs 3 runs"},
                    {"record-debug", [](Value& v) { v["metadata"].set("build_config", S("Debug")); }, true,
                     "must come from a Release build"},
                    {"record-few-frames", [](Value& v) { row(v, "song160", "zoom").set("frames", I(60)); }, true,
                     "needs >= 120 frames per run"},
                    {"targets-relaxed", [](Value& v) { v.set("targets_ms", Value::array({F(20.0), F(33.0)})); }, false,
                     "targets_ms must be [16.7, 33.0]"}});
}

}  // namespace

MG_REPO_CHECK(frame_budget, "frame-budget", "MG-544 frame-budget reports (schema mg.frame.budget.v1)", run, selfTest);

}  // namespace mg::repo_check
